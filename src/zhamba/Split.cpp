// The splitter: one instrument's cable in, each of its signals out. Its display names the instrument. Where the instrument has
// several voices, V/OCT, GATE and VEL are polyphonic, with a channel for each; MOD and the CCs are the whole instrument's.
// A cable from a logic jack has one channel. A gate goes to GATE, and a pitch to V/OCT with a gate of its own; VEL is full
// while that gate is high, so that a voice whose VCA is opened by VEL alone falls silent too.
#include "Link.hpp"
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
		const bool isPatched = inputs[0].isConnected();
		const int k = isPatched ? tap.logicJack() : -1, inst = isPatched ? tap.instrument() : -1;
		const Link* link = tap.get();
		const int voices = inst < 0 ? 1 : tap.voices(args.frame);
		for (int c = 0; c < Link::SIGNALS; c++)
			outputs[c].setChannels(voices);
		if (k < 0) {
			for (int c = 0; c < kChannels; c++)
				if (c >= Link::SIGNALS || voices == 1)
					outputs[c].setVoltage(inputs[0].getVoltage(c));
				else
					for (int v = 0; v < voices; v++)
						outputs[c].setVoltage(link->note(args.frame, inst, v, c), v);
			return;
		}
		const bool isGate = k >= kResults;
		const float v = inputs[0].getVoltage();
		outputs[CH_PITCH].setVoltage(isGate ? 0.f : v);
		const float gate = isGate ? v : link ? link->gate(args.frame, k) : 0.f;
		outputs[CH_GATE].setVoltage(gate);
		outputs[CH_VEL].setVoltage(gate > 0.f ? 10.f : 0.f);
		for (int c = CH_MOD; c < kChannels; c++)
			outputs[c].setVoltage(0.f);
	}
	void onPortChange(const PortChangeEvent& e) override {
		if (e.connecting)
			tap.onConnect();
	}
	json_t* dataToJson() override {
		json_t* data = json_object();
		tap.toJson(data);
		return data;
	}
	void dataFromJson(json_t* data) override { tap.fromJson(data); }

	Tap tap;
};

struct SplitWidget : app::ModuleWidget {
	enum { W = (int) layout::kSplitWindow.w - 2 * (int) layout::kInside, H = (int) layout::kSplitWindow.h - 2 * (int) layout::kInside };
	Pixels pixels{W, H};
	std::vector<Colour> words;
	SplitModule* splitter;
	std::shared_ptr<Pictures> pictures;
	app::PortWidget* in;
	std::string from = "INST 0"; // what the display says; this where there is no module
	int theme = 0;

	explicit SplitWidget(SplitModule* m) : words(W * H), splitter(m) {
		using namespace layout;
		setModule(m);
		box.size = math::Vec(kSplitWidth, kHeight);
		addInput(in = createInputCentered<Jack>(toVec(kSplitIn), m, 0));
		for (int c = 0; c < kChannels; c++)
			addOutput(createOutputCentered<Jack>(toVec(kSplitOut[c]), m, c));
	}
	void step() override {
		ModuleWidget::step();
		if (!splitter)
			return;
		from.clear();
		theme = 0;
		splitter->tap.listenTo(in);
		if (app::PortWidget* out = splitter->tap.from()) {
			theme = zhambaTheme(out->module);
			from = splitter->tap.instrument() < 0 ? kLogicNames[splitter->tap.logicJack()] : string::f("INST %X", out->portId);
		}
	}
	void draw(const DrawArgs& args) override {
		if (!pictures)
			pictures = Pictures::get();
		const math::Rect whole(math::Vec(), box.size);
		nvgSave(args.vg);
		if (module && module->isBypassed()) // as Rack does for what ModuleWidget draws
			nvgAlpha(args.vg, .33f);
		drawPicture(args.vg, pictures->splitter, whole, whole);
		nvgRestore(args.vg);
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			const Palette p = palette(theme);
			std::fill(words.begin(), words.end(), p.bg);
			drawSmall(&words[0], W, H, from, (int) std::floor((W - smallWidth(from)) / 2.f + .5f), (H - 7) / 2, p.ink);
			drawGlass(args.vg, toRect(layout::kSplitWindow), p.bg);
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
