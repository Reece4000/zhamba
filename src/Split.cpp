// The splitter: one instrument's cable in, each of its signals out. Its display names the instrument.
#include "Drawing.hpp"
using namespace zhamba;

struct SplitModule : engine::Module {
	SplitModule() {
		config(0, 1, kChannels, 0);
		configInput(0, "Instrument");
		static const char* const names[kChannels] = {"V/OCT", "GATE", "VEL", "MOD", "CC1", "CC2", "CC3", "CC4"};
		for (int c = 0; c < kChannels; c++)
			configOutput(c, names[c]);
	}
	void process(const ProcessArgs& args) override {
		for (int c = 0; c < kChannels; c++)
			outputs[c].setVoltage(inputs[0].getVoltage(c));
	}
};

struct SplitWidget : app::ModuleWidget {
	enum { W = (int) layout::kSplitWindow.w - 2 * (int) layout::kInside, H = (int) layout::kSplitWindow.h - 2 * (int) layout::kInside };
	Pixels pixels{W, H};
	std::vector<Colour> words;
	std::shared_ptr<Pictures> pictures;
	app::PortWidget* in;
	int instrument = -1, theme = 0;

	explicit SplitWidget(SplitModule* m) : words(W * H) {
		using namespace layout;
		setModule(m);
		box.size = math::Vec(kSplitWidth, kHeight);
		addInput(in = createInputCentered<Jack>(toVec(kSplitIn), m, 0));
		for (int c = 0; c < kChannels; c++)
			addOutput(createOutputCentered<Jack>(toVec(kSplitOut[c]), m, c));
	}
	void step() override {
		ModuleWidget::step();
		if (!module)
			return;
		instrument = -1;
		theme = 0;
		const std::vector<app::CableWidget*> cables = APP->scene->rack->getCompleteCablesOnPort(in);
		if (cables.size() != 1)
			return;
		const app::PortWidget* from = cables[0]->outputPort;
		const int colours = zhambaTheme(from->module);
		if (colours >= 0) {
			instrument = from->portId;
			theme = colours;
		}
	}
	void draw(const DrawArgs& args) override {
		if (!pictures)
			pictures = Pictures::get();
		const math::Rect whole(math::Vec(), box.size);
		drawPicture(args.vg, pictures->splitter, whole, whole);
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			const Palette p = palette(theme);
			std::fill(words.begin(), words.end(), p.bg);
			if (instrument >= 0) {
				const std::string s = string::f("INST %X", instrument);
				drawSmall(&words[0], W, H, s, (int) std::floor((W - smallWidth(s)) / 2.f + .5f), (H - 7) / 2, p.ink);
			}
			drawGlass(args.vg, layout::kSplitWindow, p.bg);
			pixels.draw(args.vg, &words[0], math::Vec(layout::kSplitWindow.x + layout::kInside, layout::kSplitWindow.y + layout::kInside));
		}
		ModuleWidget::drawLayer(args, layer);
	}
	void onContextDestroy(const ContextDestroyEvent& e) override {
		pixels.forget();
		pictures.reset();
		ModuleWidget::onContextDestroy(e);
	}
};

Model* modelZhambaSplit = createModel<SplitModule, SplitWidget>("ZhambaSplit");
