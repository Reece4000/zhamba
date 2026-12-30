// The splitter: one instrument's cable in, each of its signals out. Its display names the instrument.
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
		const int k = inputs[0].isConnected() ? jack.load(std::memory_order_relaxed) : -1;
		if (k < 0) {
			for (int c = 0; c < kChannels; c++)
				outputs[c].setVoltage(inputs[0].getVoltage(c));
			return;
		}
		const int from = link.load(std::memory_order_relaxed);
		const bool isGate = k >= kResults;
		const float v = inputs[0].getVoltage();
		outputs[CH_PITCH].setVoltage(isGate ? 0.f : v);
		const float gate = isGate ? v : from < 0 ? 0.f : Link::all[from].read(args.frame, k);
		outputs[CH_GATE].setVoltage(gate);
		outputs[CH_VEL].setVoltage(gate > 0.f ? 10.f : 0.f);
		for (int c = CH_MOD; c < kChannels; c++)
			outputs[c].setVoltage(0.f);
	}

	// Which logic jack the cable comes from, if it is one. The window finds that out, and the patch keeps it: so it is also known
	// where a patch plays without its window, as in a DAW.
	void listenTo(int64_t module, int k) {
		if (module == tracker && k == jack)
			return;
		tracker = module;
		link = Link::find(module);
		jack = k;
	}
	void onPortChange(const PortChangeEvent& e) override {
		if (e.connecting) // the patch is being opened, and all its modules are there
			link = Link::find(tracker);
	}
	json_t* dataToJson() override {
		json_t* data = json_object();
		if (jack >= 0) {
			json_object_set_new(data, "tracker", json_integer(tracker));
			json_object_set_new(data, "jack", json_integer(jack));
		}
		return data;
	}
	void dataFromJson(json_t* data) override {
		const json_t *t = json_object_get(data, "tracker"), *k = json_object_get(data, "jack");
		if (json_is_integer(t) && json_is_integer(k) && json_integer_value(k) >= 0 && json_integer_value(k) < kLogicJacks)
			listenTo(json_integer_value(t), (int) json_integer_value(k));
	}

private:
	int64_t tracker = -1; // the window's thread
	std::atomic<int> jack{-1}, link{-1};
};

struct SplitWidget : app::ModuleWidget {
	enum { W = (int) layout::kSplitWindow.w - 2 * (int) layout::kInside, H = (int) layout::kSplitWindow.h - 2 * (int) layout::kInside };
	Pixels pixels{W, H};
	std::vector<Colour> words;
	SplitModule* splitter;
	std::shared_ptr<Pictures> pictures;
	app::PortWidget* in;
	std::string from; // what the display says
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
		int64_t tracker = -1;
		int logic = -1;
		const std::vector<app::CableWidget*> cables = APP->scene->rack->getCompleteCablesOnPort(in);
		const app::PortWidget* out = cables.size() == 1 ? cables[0]->outputPort : nullptr;
		const int colours = out ? zhambaTheme(out->module) : -1;
		if (colours >= 0) {
			theme = colours;
			if (out->portId >= kInstruments) {
				tracker = out->module->id;
				logic = out->portId - kInstruments;
			}
			from = logic < 0 ? string::f("INST %X", out->portId) : kLogicNames[logic];
		}
		splitter->listenTo(tracker, logic);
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
			drawSmall(&words[0], W, H, from, (int) std::floor((W - smallWidth(from)) / 2.f + .5f), (H - 7) / 2, p.ink);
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
