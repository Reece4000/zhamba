#include "../zhamba/Link.hpp"
#include "Drawing.hpp"
#include "engine/Loader.hpp"
#include <osdialog.h>

namespace antioch {

// ---- What the controls say.

// Seconds from 0 to 5, the short ones with more room: Rack keeps where the control stands, and that is the cube root.
static const float kLongest = 5.f;
static float seconds(float turned) {
	turned = math::clamp(turned, 0.f, 1.f);
	return kLongest * turned * turned * turned;
}
static float turnedTo(float seconds) { return std::cbrt(math::clamp(seconds, 0.f, kLongest) / kLongest); }

struct TimeQuantity : engine::ParamQuantity {
	float getDisplayValue() override { return seconds(getValue()) * 1000.f; }
	void setDisplayValue(float ms) override { setValue(turnedTo(ms / 1000.f)); }
	std::string getDisplayValueString() override {
		const float ms = getDisplayValue();
		return string::f(ms < 10.f ? "%.1f" : "%.0f", ms);
	}
	std::string getUnit() override { return " ms"; }
};
// Three keys share it. The one under the pointer says what it does, and not what is chosen: that is what its lamp is for.
struct DirectionQuantity : engine::SwitchQuantity {
	int pointed = -1;
	std::string getString() override { return pointed < 0 ? SwitchQuantity::getString() : labels[pointed]; }
};
struct SlicesQuantity : engine::ParamQuantity {
	std::string getDisplayValueString() override { return getValue() < 1.5f ? "Auto" : ParamQuantity::getDisplayValueString(); }
	void setDisplayValueString(std::string s) override {
		if (string::lowercase(s) == "auto")
			setValue(1.f);
		else
			ParamQuantity::setDisplayValueString(s);
	}
};

// ---- The module.

// Of every control: from where to where it goes, where it stands at first, and what one volt adds. LEVEL is multiplied.
static const struct Range {
	float low, high, start, volt;
} kRanges[] = {{-48.f, 48.f, 0.f, 12.f}, {-1.f, 1.f, 0.f, .2f}, {0.f, 1.f, 0.f, .1f}, {0.f, 1.f, 0.f, .1f}, {0.f, 1.f, 1.f, .1f}, {1.f, 32.f, 1.f, 3.1f}, {-2.f, 2.f, 0.f, .4f},
	{0.f, 1.f, 0.f, .1f}, {0.f, 1.f, turnedTo(.5f), .1f}, {0.f, 1.f, 1.f, .1f}, {0.f, 1.f, turnedTo(.5f), .1f}, {-10.f, 10.f, 0.f, 2.f}, {0.f, 2.f, 1.f, 0.f}, {-1.f, 1.f, 0.f, .2f}};

struct AntiochModule : engine::Module {
	enum { TUNE, FINE, GLIDE, START, END, SLICES, SENS, ATTACK, DECAY, SUSTAIN, RELEASE, SHAPE, LEVEL, PAN, kKnobs, PLAY = kKnobs, LOOP, DIRECTION, SLICING, ONE_SHOT, LEGATO, AMOUNTS, kParams = AMOUNTS + kKnobs }; // the amounts: one for every control, of the voltage that is patched into it
	enum { V_OCT = kKnobs, GATE, VELOCITY, SLICE, ZHAMBA, kInputs }; // before them a jack for every control
	enum { PITCH_IN, GATE_IN, VEL_IN, MOD_IN, CC4_IN = MOD_IN + 4 }; // the channels of a cable from Zhamba
	enum { kMoved = kKnobs + 1, kSignals = CC4_IN - MOD_IN + 1 }; // what MOD and CC1 to CC4 can move: the controls, and SLICE as the last
	enum { ENVELOPE, LEFT, RIGHT, kOutputs };

	Player player;
	Loader loader{player, Screen::kColumns};
	enum { kC2 = -24 }; // semitones from C4, which is 0 V
	std::atomic<int> firstNote{kC2}; // the note of the first slice: C2, as in Lodo
	std::atomic<bool> polyphonic{false}; // L and R
	std::atomic<int> theme{0};
	std::atomic<int> signals[kMoved]; // which of them moves it, from 1 on, or 0. A cable in its own jack comes first
	std::atomic<int> gateSeen{0}; // where the gate has been since the display looked: View::LOW, HIGH
	std::atomic<bool> clicked{false}; // a slice or the sound is held on the display
	// What the cable from Zhamba plays: V/OCT, GATE and VEL of every note. An instrument that several tracks play has as many voices
	// at once, and the cable itself has room for one. MOD and the CCs are the whole instrument's.
	Tap tap;
	std::atomic<float> notes[zhamba::kVoices][Link::SIGNALS];
	std::atomic<int> voices{0}; // none if nothing is patched in

	AntiochModule() {
		config(kParams, kInputs, kOutputs, 0);
		control(TUNE, "Transpose", " semitones")->snapEnabled = true;
		control(FINE, "Fine tune", " cents", 0.f, 100.f);
		control<TimeQuantity>(GLIDE, "Glide");
		control(START, "Start", "%", 0.f, 100.f);
		control(END, "End", "%", 0.f, 100.f);
		control<SlicesQuantity>(SLICES, "Slices")->snapEnabled = true;
		control(SENS, "Slice sensitivity", "", 2.f);
		control<TimeQuantity>(ATTACK, "Attack");
		control<TimeQuantity>(DECAY, "Decay");
		control(SUSTAIN, "Sustain", "%", 0.f, 100.f);
		control<TimeQuantity>(RELEASE, "Release");
		control(SHAPE, "Envelope shape");
		control(LEVEL, "Level", "%", 0.f, 100.f);
		control(PAN, "Pan", "%", 0.f, 100.f);
		configButton(PLAY, "Play");
		configSwitch(LOOP, 0.f, 1.f, 0.f, "Loop", {"Off", "On"});
		configSwitch<DirectionQuantity>(DIRECTION, 0.f, 2.f, 0.f, "Direction", {"Forward", "Reverse", "Ping-pong"});
		configSwitch(SLICING, 0.f, 1.f, 0.f, "Slice", {"Off", "On"});
		configSwitch(ONE_SHOT, 0.f, 1.f, 0.f, "One-shot", {"Off", "On"});
		configSwitch(LEGATO, 0.f, 1.f, 0.f, "Legato", {"Off", "On"});
		for (int k : {(int) PLAY, (int) LEVEL})
			paramQuantities[k]->randomizeEnabled = false;
		static const char* const volts[kKnobs] = {"1 V/octave", "10 V is 200 cents", "10 V is the whole range", "10 V is the whole sample or slice", "10 V is the whole sample or slice", "10 V is the whole range", "10 V is the whole range", "10 V is the whole range",
			"10 V is the whole range", "10 V is the whole range", "10 V is the whole range", "10 V is the whole range", "Multiplies the level: 10 V is all of it", "10 V is the whole range"};
		for (int i = 0; i < kKnobs; i++) {
			configInput(i, paramQuantities[i]->name)->description = volts[i];
			configParam(AMOUNTS + i, -1.f, 1.f, 1.f, paramQuantities[i]->name + " CV amount", "%", 0.f, 100.f)->randomizeEnabled = false;
		}
		configInput(V_OCT, "V/OCT")->description = "Pitch. With SLICE on it chooses the slice, a semitone for each, from C2 up, unless the SLICE input is patched";
		configInput(GATE, "Gate");
		configInput(VELOCITY, "Velocity")->description = "0 to 10 V";
		configInput(SLICE, "Slice")->description = "0 to 10 V over all slices. V/OCT is the pitch then";
		configInput(ZHAMBA, "Zhamba")->description = "An instrument's output, with all the notes of a chord: V/OCT, GATE, VEL, MOD and CC1 to CC4 in one cable. What is patched into a jack of its own comes before it";
		configOutput(ENVELOPE, "Envelope")->description = "0 to 10 V, polyphonic";
		configOutput(LEFT, "Left")->description = "Both channels if nothing is patched into R";
		configOutput(RIGHT, "Right");
		for (int i = 0; i < kMoved; i++)
			signals[i] = usual(i);
		for (auto& n : notes)
			for (std::atomic<float>& v : n)
				v = 0.f;
	}
	static int usual(int i) { return i == START ? 1 : i == ATTACK ? 2 : i == RELEASE ? 3 : i == SHAPE ? 4 : i == PAN ? 5 : 0; } // none of them does anything at 0 V

	template <class Quantity = engine::ParamQuantity>
	Quantity* control(int k, const char* name, const char* unit = "", float base = 0.f, float times = 1.f) {
		return configParam<Quantity>(k, kRanges[k].low, kRanges[k].high, kRanges[k].start, name, unit, base, times);
	}

	void onPortChange(const PortChangeEvent& e) override {
		if (e.connecting)
			tap.onConnect();
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override { player.setRate(e.sampleRate); }

	float cv(int jack, int channel) { return inputs[jack].isConnected() ? math::clamp(inputs[jack].getPolyVoltage(channel), -12.f, 12.f) : 0.f; }
	// What moves a control, or SLICE: 0 is nothing, -1 its own jack, and from 1 on a signal from Zhamba.
	int mover(int i) {
		if (inputs[i == kKnobs ? (int) SLICE : i].isConnected())
			return -1;
		return inputs[ZHAMBA].isConnected() ? signals[i].load(std::memory_order_relaxed) : 0;
	}
	float zhamba(int channel) { return math::clamp(inputs[ZHAMBA].getVoltage(channel), -12.f, 12.f); }
	// A control with what moves it, for one channel. Also for the display.
	float value(int k, int c) {
		const float v = params[k].getValue();
		const int by = mover(k);
		if (!by)
			return v;
		const float volts = by < 0 ? cv(k, c) : zhamba(MOD_IN + by - 1);
		const float amount = params[AMOUNTS + k].getValue();
		if (k == LEVEL) {
			const float open = math::clamp(volts * .1f, 0.f, 1.f);
			return v * (amount < 0.f ? 1.f + amount * open : 1.f - amount * (1.f - open));
		}
		const float moved = v + volts * amount * kRanges[k].volt;
		return k == TUNE ? moved : math::clamp(moved, kRanges[k].low, kRanges[k].high);
	}
	void hearZhamba(int64_t frame) {
		if (!inputs[ZHAMBA].isConnected())
			return voices.store(0, std::memory_order_relaxed);
		const int n = tap.voices(frame), inst = tap.instrument();
		for (int v = 0; v < n; v++)
			for (int k = 0; k < Link::SIGNALS; k++)
				notes[v][k].store(math::clamp(n > 1 ? tap.get()->note(frame, inst, v, k) : inputs[ZHAMBA].getVoltage(k), -12.f, 12.f), std::memory_order_relaxed);
		voices.store(n, std::memory_order_relaxed);
	}
	float zhambaNote(int c, int signal) { return c < voices.load(std::memory_order_relaxed) ? notes[c][signal].load(std::memory_order_relaxed) : 0.f; }
	// The notes: each from its own jack, or else from Zhamba.
	bool hasPitch() { return inputs[V_OCT].isConnected() || inputs[ZHAMBA].isConnected(); }
	float pitch(int c) { return inputs[V_OCT].isConnected() ? cv(V_OCT, c) : zhambaNote(c, PITCH_IN); }
	float gate(int c) { return inputs[GATE].isConnected() ? inputs[GATE].getPolyVoltage(c) : zhambaNote(c, GATE_IN); }
	float velocity(int c) {
		if (!inputs[VELOCITY].isConnected() && !inputs[ZHAMBA].isConnected())
			return 1.f;
		return math::clamp((inputs[VELOCITY].isConnected() ? inputs[VELOCITY].getPolyVoltage(c) : zhambaNote(c, VEL_IN)) * .1f, 0.f, 1.f);
	}
	Knobs knobs(int c) {
		Knobs k;
		k.tune = value(TUNE, c) + value(FINE, c);
		k.note = pitch(c) * 12.f;
		k.glide = seconds(value(GLIDE, c));
		k.start = value(START, c);
		k.end = value(END, c);
		k.envelope.attack = seconds(value(ATTACK, c));
		k.envelope.decay = seconds(value(DECAY, c));
		k.envelope.sustain = value(SUSTAIN, c);
		k.envelope.release = seconds(value(RELEASE, c));
		k.shape = value(SHAPE, c);
		k.level = value(LEVEL, c);
		k.pan = value(PAN, c);
		const int by = mover(kKnobs);
		k.slice = by ? math::clamp((by < 0 ? cv(SLICE, c) : zhamba(MOD_IN + by - 1)) * .1f, 0.f, 1.f) : hasPitch() ? -1.f : 0.f; // the first if nothing chooses
		return k;
	}
	bool isOn(int key) { return params[key].getValue() > .5f; }
	int slices() { // 0 for AUTO
		const int n = (int) std::lround(value(SLICES, 0));
		return n < 2 ? 0 : n;
	}

	void process(const ProcessArgs& args) override {
		if (slow++ % 16 == 0) {
			set.loop = isOn(LOOP);
			set.direction = (Direction) math::clamp((int) std::lround(params[DIRECTION].getValue()), 0, kDirections - 1);
			set.slicing = isOn(SLICING);
			set.oneShot = isOn(ONE_SHOT);
			set.legato = isOn(LEGATO);
			set.slices = slices();
			set.mono = outputs[LEFT].isConnected() && !outputs[RIGHT].isConnected();
			loader.slicing = set.slicing && !set.slices;
			const float s = value(SENS, 0);
			if (s != sens)
				loader.sensitivity = std::exp2(sens = s);
			player.setFirstNote(firstNote);
			poly = polyphonic;
		}
		player.begin(set);
		hearZhamba(args.frame);
		const int channels = math::clamp(std::max(std::max(inputs[GATE].getChannels(), inputs[V_OCT].getChannels()), voices.load(std::memory_order_relaxed)), 1, (int) kVoices), sounding = player.channels();
		int seen = 0;
		for (int c = 0; c < std::max(channels, sounding); c++) {
			const float v = c < channels ? gate(c) : 0.f;
			gates[c] = gates[c] ? v > .1f : v >= 1.f;
			player.play(c, gates[c], velocity(c), knobs(c));
			seen |= gates[c] ? View::HIGH : 0;
		}
		const int before = gateSeen.load(std::memory_order_relaxed), now = before | (seen ? seen : (int) View::LOW);
		if (now != before)
			gateSeen.store(now, std::memory_order_relaxed);
		for (int c = std::max(channels, sounding); c < kVoices; c++)
			gates[c] = false;
		const bool byHand = isOn(PLAY);
		if (byHand && !clicked)
			player.previewSlice = -1;
		player.play(PREVIEW, clicked || byHand, 1.f, knobs(0));

		const int wide = std::max(channels, sounding);
		engine::Output& e = outputs[ENVELOPE];
		if (e.isConnected()) {
			e.setChannels(wide);
			for (int c = 0; c < wide; c++)
				e.setVoltage(10.f * (c ? player.envelopeOut(c) : std::max(player.envelopeOut(0), player.envelopeOut(PREVIEW))), c);
		}
		const Player::Out all = player.out();
		if (!poly) {
			outputs[LEFT].setChannels(1);
			outputs[RIGHT].setChannels(1);
			outputs[LEFT].setVoltage(5.f * all.left);
			outputs[RIGHT].setVoltage(5.f * all.right);
			return;
		}
		outputs[LEFT].setChannels(wide);
		outputs[RIGHT].setChannels(wide);
		for (int c = 0; c < wide; c++) {
			Player::Out o = player.out(c);
			if (!c) {
				const Player::Out p = player.out(PREVIEW);
				o.left += p.left;
				o.right += p.right;
			}
			outputs[LEFT].setVoltage(5.f * (set.mono ? .5f * (o.left + o.right) : o.left), c);
			outputs[RIGHT].setVoltage(5.f * o.right, c);
		}
	}

	// ---- The sample.
	struct LoadAction : history::ModuleAction {
		std::string from, to;
		void go(const std::string& path) {
			if (AntiochModule* m = dynamic_cast<AntiochModule*>(APP->engine->getModule(moduleId)))
				m->loader.load(path);
		}
		void undo() override { go(from); }
		void redo() override { go(to); }
	};
	void load(const std::string& path) { // as something that can be undone
		LoadAction* h = new LoadAction;
		h->name = path.empty() ? "remove sample" : "load sample";
		h->moduleId = id;
		h->from = loader.state().path;
		h->to = path;
		APP->history->push(h);
		loader.load(path);
	}

	// ---- Which signal from Zhamba moves a control.
	struct SignalAction : history::ModuleAction {
		int place, from, to;
		void go(int signal) {
			if (AntiochModule* m = dynamic_cast<AntiochModule*>(APP->engine->getModule(moduleId)))
				m->signals[place] = signal;
		}
		void undo() override { go(from); }
		void redo() override { go(to); }
	};
	void choose(int place, int signal) { // as something that can be undone
		if (signal == signals[place])
			return;
		SignalAction* h = new SignalAction;
		h->name = "choose Zhamba signal";
		h->moduleId = id;
		h->place = place;
		h->from = signals[place];
		h->to = signal;
		APP->history->push(h);
		signals[place] = signal;
	}

	json_t* dataToJson() override {
		json_t* data = json_object();
		json_object_set_new(data, "sample", json_string(loader.state().path.c_str()));
		json_object_set_new(data, "firstSlice", json_integer(firstNote));
		json_object_set_new(data, "polyphonic", json_boolean(polyphonic));
		json_object_set_new(data, "theme", json_integer(theme));
		json_t* from = json_array();
		for (const std::atomic<int>& i : signals)
			json_array_append_new(from, json_integer(i));
		json_object_set_new(data, "zhamba", from);
		tap.toJson(data);
		return data;
	}
	void dataFromJson(json_t* data) override {
		if (const json_t* j = json_object_get(data, "firstSlice"))
			firstNote = math::clamp((int) json_integer_value(j), -48, 48);
		if (const json_t* j = json_object_get(data, "polyphonic"))
			polyphonic = json_is_true(j);
		if (const json_t* j = json_object_get(data, "theme"))
			theme = math::clamp((int) json_integer_value(j), 0, kThemes - 1);
		tap.fromJson(data);
		if (const json_t* j = json_object_get(data, "zhamba"))
			for (int i = 0; i < kMoved && i < (int) json_array_size(j); i++)
				signals[i] = math::clamp((int) json_integer_value(json_array_get(j, i)), 0, (int) kSignals);
		if (const json_t* j = json_object_get(data, "sample")) {
			const std::string path = json_is_string(j) ? json_string_value(j) : "";
			if (path != loader.state().path)
				loader.load(path);
		}
	}
	void paramsFromJson(json_t* root) override {
		// What decides how the file is to be read has to be known before it is: its slices are ready then when it is heard.
		Module::paramsFromJson(root);
		params[PLAY].setValue(0.f);
		loader.slicing = isOn(SLICING) && !slices();
		loader.sensitivity = std::exp2(params[SENS].getValue());
	}
	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		firstNote = kC2;
		polyphonic = false;
		for (int i = 0; i < kMoved; i++)
			signals[i] = usual(i);
		loader.load("");
	}

private:
	Settings set;
	unsigned slow = 0;
	float sens = 99.f;
	bool poly = false, gates[kVoices] = {};
};

// ---- The panel.

struct AntiochWidget;

// The rendered panel, and on it the light of the displays.
struct Face : widget::Widget {
	AntiochWidget* widget;
	Pixels pixels{layout::SW, layout::SH};
	Halo halo;
	std::shared_ptr<Pictures> pictures;

	explicit Face(AntiochWidget* w) : widget(w) { box.size = math::Vec(layout::kWidth, layout::kHeight); }
	void draw(const DrawArgs& args) override {
		if (!pictures)
			pictures = Pictures::get();
		const math::Rect whole(math::Vec(), box.size);
		drawPicture(args.vg, pictures->panel, whole, whole);
	}
	void drawLayer(const DrawArgs& args, int layer) override;
	void onContextDestroy(const ContextDestroyEvent& e) override {
		pixels.forget();
		halo.forget();
		pictures.reset();
	}
};

static const Colour kAmber = 0xff3ab0ff, kBlue = 0xffffa658, kWarm = 0xffd8ebff; // lamps: the same in every theme

// Which signal from Zhamba moves it: a part of the menu of a control, of its jack and of its amount, and of the SLICE jack.
static void appendSignals(ui::Menu* menu, AntiochModule* m, int place) {
	if (!m)
		return;
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createIndexSubmenuItem("From Zhamba", {"Nothing", "MOD", "CC1", "CC2", "CC3", "CC4"}, [=]() -> size_t { return m->signals[place]; }, [=](size_t i) { m->choose(place, (int) i); }));
}

// A knob is part of the rendered panel, and the lamps round it show where it stands: amber, or blue to the left of a middle. If a
// voltage moves it, a white one shows where to.
struct Dial : app::Knob {
	AntiochWidget* widget = nullptr;
	int place = 0;
	Dial() {
		minAngle = -layout::kOpen * M_PI;
		maxAngle = layout::kOpen * M_PI;
		box.size = math::Vec(28.f, 28.f);
	}
	void drawLayer(const DrawArgs& args, int layer) override;
	void appendContextMenu(ui::Menu* menu) override { appendSignals(menu, dynamic_cast<AntiochModule*>(module), place); }
};
// By how much that voltage moves it. It is the whole display of the control, which can be dragged up and down and to the side as long
// as something moves the control.
struct Amount : app::SliderKnob {
	int place = 0;
	Amount() { speed = 2.f; }
	void onDragMove(const DragMoveEvent& e) override {
		DragMoveEvent both = e;
		both.mouseDelta.y -= e.mouseDelta.x;
		SliderKnob::onDragMove(both);
	}
	void appendContextMenu(ui::Menu* menu) override { appendSignals(menu, dynamic_cast<AntiochModule*>(module), place); }
};

struct Jack : app::PortWidget { // part of the rendered panel too
	int place = -1; // of what MOD and the CCs can move
	Jack() { box.size = math::Vec(2.f * layout::kJack, 2.f * layout::kJack); }
	void appendContextMenu(ui::Menu* menu) override {
		if (place >= 0)
			appendSignals(menu, dynamic_cast<AntiochModule*>(module), place);
	}
};

// What the lamps round a knob show, from 0 to 1.
struct Lit {
	float at = 0.f, moved = -1.f; // where it stands, and where a voltage takes it, if one does
	bool middle = false; // it has one
};

// A key goes down while it is held. Those with a lamp stay on or off, and of the three directions one is on.
struct Key : app::Switch {
	AntiochWidget* widget = nullptr;
	int place = 0;
	int value = -1; // what it sets, if several keys share a parameter
	bool down = false;
	void draw(const DrawArgs& args) override;
	void drawLayer(const DrawArgs& args, int layer) override;
	void point(int at) {
		if (DirectionQuantity* q = dynamic_cast<DirectionQuantity*>(getParamQuantity()))
			q->pointed = at;
	}
	void onEnter(const EnterEvent& e) override {
		point(value);
		Switch::onEnter(e);
	}
	void onLeave(const LeaveEvent& e) override {
		point(-1);
		Switch::onLeave(e);
	}
	void onDragStart(const DragStartEvent& e) override {
		down = e.button == GLFW_MOUSE_BUTTON_LEFT;
		if (value < 0)
			return Switch::onDragStart(e);
		engine::ParamQuantity* q = getParamQuantity();
		if (!down || !q || q->getValue() == value)
			return;
		history::ParamChange* h = new history::ParamChange;
		h->name = "set " + q->name;
		h->moduleId = module->id;
		h->paramId = paramId;
		h->oldValue = q->getValue();
		h->newValue = value;
		APP->history->push(h);
		q->setValue(value);
	}
	void onDragEnd(const DragEndEvent& e) override {
		down = false;
		if (value < 0)
			Switch::onDragEnd(e);
	}
};
struct LoadKey : widget::OpaqueWidget {
	AntiochWidget* widget = nullptr;
	bool down = false;
	void draw(const DrawArgs& args) override;
	void onDragStart(const DragStartEvent& e) override { down = e.button == GLFW_MOUSE_BUTTON_LEFT; }
	void onDragEnd(const DragEndEvent& e) override { down = false; }
	void onAction(const ActionEvent& e) override;
	void onDragDrop(const DragDropEvent& e) override {
		if (e.origin == this && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			ActionEvent a;
			onAction(a);
		}
	}
};

// The display: START and END can be moved on it, and what is clicked is heard.
struct Wave : widget::OpaqueWidget {
	AntiochWidget* widget = nullptr;
	int held = 0, over = 0; // START is 1, END is 2
	float from = 0.f, was = 0.f;
	bool empty = false; // it was when the button went down
	Screen::Hit at(math::Vec p);
	void hold(int param);
	void onHover(const HoverEvent& e) override;
	void onLeave(const LeaveEvent& e) override { over = 0; }
	void onButton(const ButtonEvent& e) override;
	void onDragStart(const DragStartEvent& e) override {}
	void onDragMove(const DragMoveEvent& e) override;
	void onDragEnd(const DragEndEvent& e) override;
	void onDragDrop(const DragDropEvent& e) override;
};

struct AntiochWidget : app::ModuleWidget {
	AntiochModule* sampler;
	Screen screen;
	View view;
	Face* face;
	Wave* wave;
	Lit lights[AntiochModule::kKnobs];
	app::Knob* turns[2 * AntiochModule::kKnobs]; // the knobs, and then the amounts
	app::PortWidget* jacks[AntiochModule::kInputs];
	float before[2 * AntiochModule::kKnobs]; // where they stood
	int touched = -1; // the one that was moved last, and until when that is to be seen
	double until = 0., traced = 0.;

	explicit AntiochWidget(AntiochModule* m) : sampler(m) {
		using namespace layout;
		setModule(m);
		box.size = math::Vec(kWidth, kHeight);
		addChild(face = new Face(this));
		addChild(wave = new Wave);
		wave->widget = this;
		wave->box = toRect(kWave);
		static_assert((int) layout::kControls == (int) AntiochModule::kKnobs, "the panel has another number of controls");
		static_assert((int) layout::kEntries == (int) AntiochModule::kInputs - (int) AntiochModule::kKnobs, "the panel has another number of inputs");
		for (int i = 0; i < AntiochModule::kKnobs; i++) {
			Dial* d = createParamCentered<Dial>(toVec(kDials[i]), m, i);
			Amount* a = createParam<Amount>(toRect(kControlDisplays[i]).pos, m, AntiochModule::AMOUNTS + i);
			a->box.size = toRect(kControlDisplays[i]).size;
			d->widget = this;
			d->place = a->place = i;
			a->hide();
			addParam(d);
			addParam(a);
			turns[i] = d;
			turns[kControls + i] = a;
		}
		for (int i = 0; i < 2 * kControls; i++)
			before[i] = m ? m->params[turns[i]->paramId].getValue() : 0.f;
		for (int i = 0; i < AntiochModule::kInputs; i++) {
			Jack* j = createInputCentered<Jack>(toVec(i < kControls ? kControlJacks[i] : kInputs[i - kControls]), m, i);
			j->place = i < kControls ? i : i == AntiochModule::SLICE ? (int) AntiochModule::kKnobs : -1;
			addInput(jacks[i] = j);
		}
		for (int i = 0; i < AntiochModule::kOutputs; i++)
			addOutput(createOutputCentered<Jack>(toVec(kOutputs[i]), m, i));
		auto cap = [](int i) { return math::Rect(layout::kKeys[i].x - 1.5f, layout::kKeys[i].y - 1.5f, layout::kKeys[i].w + 3.f, layout::kKeys[i].h + 3.f); };
		LoadKey* l = new LoadKey;
		l->widget = this;
		l->box = cap(0);
		addChild(l);
		typedef AntiochModule M;
		static const int params[kKeyCount] = {-1, M::PLAY, M::DIRECTION, M::DIRECTION, M::DIRECTION, M::LOOP, M::SLICING, M::ONE_SHOT, M::LEGATO};
		for (int i = 1; i < kKeyCount; i++) {
			Key* k = createParam<Key>(cap(i).pos, m, params[i]);
			k->box.size = cap(i).size;
			k->widget = this;
			k->place = i;
			k->value = params[i] == M::DIRECTION ? i - 2 : -1;
			k->momentary = i == 1;
			addParam(k);
		}
		if (!m)
			demonstrate();
	}

	// For the module browser: a beat that has never been a file.
	void demonstrate() {
		static const std::shared_ptr<const Sample> beat = [] {
			std::shared_ptr<Sample> s = std::make_shared<Sample>();
			s->rate = 44100.;
			uint32_t dice = 1;
			static const float hits[8] = {1.f, .3f, .8f, .35f, .5f, .95f, .75f, .4f}, fades[8] = {9.f, 40.f, 14.f, 30.f, 20.f, 9.f, 13.f, 30.f};
			for (int i = 0; i < 88200; i++) {
				const int k = i * 8 / 88200;
				const float t = (i - k * 11025) / 44100.f, noise = ((dice = dice * 1664525u + 1013904223u) >> 16) / 32768.f - 1.f;
				s->left.push_back(hits[k] * std::exp(-t * fades[k]) * (k % 5 ? noise : std::sin(t * 900.f) * .9f + noise * .1f));
			}
			s->right = s->left;
			s->draw(Screen::kColumns);
			return std::shared_ptr<const Sample>(s);
		}();
		view.sample = beat;
		view.name = "Break.wav";
		for (int i = 0; i <= 8; i++)
			view.cuts.push_back(i * 11025);
		view.notes.push_back({.235f, .2f, 1, 0, Envelope::RELEASE, .6f});
		view.notes.push_back({.3f, .6f, 2, 1, Envelope::SUSTAIN, .6f});
		view.notes.push_back({.78f, .8f, 6, 2, Envelope::DECAY, .3f});
		view.envelope = {.01f, .4f, .55f, .5f};
		view.shape = 4.f;
		view.note = "F#2";
		view.velocity = "80";
		view.gated = true;
		for (int i = 0; i < View::kTrace; i++)
			view.gate[i] = i % 10 < 6 ? View::HIGH : View::LOW;
		view.slice = 6;
		view.slices = 8;
		view.sounds = true;
		for (int i = 0; i < AntiochModule::kKnobs; i++)
			show(i, kRanges[i].start);
	}

	float target(int param) { return sampler->paramQuantities[param]->getValue(); } // Rack takes a moment to get the parameter there
	// What a control says at a value: on its lamps and on its display.
	void show(int k, float v) {
		typedef AntiochModule M;
		const Range& r = kRanges[k];
		lights[k].at = math::rescale(v, r.low, r.high, 0.f, 1.f);
		lights[k].moved = -1.f;
		lights[k].middle = k == M::TUNE || k == M::FINE || k == M::SHAPE || k == M::PAN;
		View::Control& c = view.controls[k] = View::Control();
		struct {
			std::string &text, &unit;
		} q = {c.value, c.unit};
		q.unit = "%";
		switch (k) {
			case M::TUNE:
				q.text = string::f("%+d", (int) std::lround(v));
				q.unit = "ST";
				break;
			case M::FINE:
				q.text = string::f("%+d", (int) std::lround(v * 100.f));
				q.unit = "CT";
				break;
			case M::GLIDE:
			case M::ATTACK:
			case M::DECAY:
			case M::RELEASE: {
				const float ms = seconds(v) * 1000.f;
				q.text = ms >= 999.5f ? string::f("%.2f", ms / 1000.f) : string::f(ms > 0.f && ms < 9.95f ? "%.1f" : "%.0f", ms);
				q.unit = ms >= 999.5f ? "S" : "MS";
				break;
			}
			case M::SLICES:
				q.text = v < 1.5f ? "AUTO" : string::f("%d", (int) std::lround(v));
				q.unit = "";
				break;
			case M::SENS:
				q.text = string::f("%.2f", std::exp2(v));
				q.unit = "";
				break;
			case M::SHAPE:
				q.text = string::f("%+.1f", v);
				q.unit = "";
				break;
			case M::PAN: {
				const int side = (int) std::lround(v * 100.f);
				q.text = side ? string::f("%c%d", side < 0 ? 'L' : 'R', std::abs(side)) : "C";
				q.unit = "";
				break;
			}
			case M::START:
			case M::END: q.text = string::f(v > 0.f && v < .9995f ? "%.1f" : "%.0f", v * 100.f); break;
			default: q.text = string::f("%.0f", v * 100.f);
		}
		if (q.text == "+0" || q.text == "-0" || q.text == "+0.0" || q.text == "-0.0")
			q.text = "0";
	}

	void step() override {
		ModuleWidget::step();
		if (!sampler)
			return;
		const double now = system::getTime();
		const widget::Widget *held = APP->event->getDraggedWidget(), *over = held ? held : APP->event->getHoveredWidget();
		for (int i = 0; i < 2 * AntiochModule::kKnobs; i++) {
			if (i >= AntiochModule::kKnobs)
				turns[i]->setVisible(sampler->mover(i - AntiochModule::kKnobs));
			const float v = target(turns[i]->paramId);
			if (held == turns[i] || (v != before[i] && over == turns[i]) || (wave->held && i == AntiochModule::START + wave->held - 1)) {
				touched = i;
				until = now + .8;
			}
			before[i] = v;
		}
		look(now < until ? touched : -1);
		lookAtInputs(now);
	}

	// What is to be seen. turned: a knob, an amount, or -1.
	void look(int turned) {
		const Loader::State s = sampler->loader.state();
		const int latest = sampler->player.latest, channel = struck(); // the voltages of the note that was struck last
		const Knobs k = sampler->knobs(channel);
		view.sample = sampler->player.samples.last();
		view.name = s.name;
		view.error = s.error;
		view.busy = s.busy;
		view.start = k.start;
		view.end = k.end;
		view.envelope = k.envelope;
		view.shape = k.shape;
		view.bending = turned == AntiochModule::SHAPE || (turned >= AntiochModule::ATTACK && turned <= AntiochModule::RELEASE);
		view.held = wave->held ? wave->held : wave->over;
		view.cuts.clear();
		if (view.sample && sampler->isOn(AntiochModule::SLICING)) {
			const int n = sampler->slices(), frames = view.sample->frames();
			const std::shared_ptr<const Cuts> found = sampler->player.cuts.last();
			if (n && n <= frames)
				for (int i = 0; i <= n; i++)
					view.cuts.push_back((int) ((int64_t) frames * i / n));
			else if (!n && found && found->of == view.sample && found->at.size() > 2)
				view.cuts = found->at;
		}
		view.notes.clear();
		for (int i = 0; i <= kAllVoices; i++) { // and the latest at the end
			const int v = i < kAllVoices ? i : latest;
			if (v < 0 || (i < kAllVoices && i == latest))
				continue;
			const Player::Shown& h = sampler->player.shown[v];
			const float place = h.place;
			if (place >= 0.f)
				view.notes.push_back({place, h.level, view.cuts.empty() ? -1 : (int) h.slice, v, (Envelope::Stage) h.stage.load(), h.done});
		}
		const widget::Widget *held = APP->event->getDraggedWidget(), *over = held ? held : APP->event->getHoveredWidget();
		for (int i = 0; i < AntiochModule::kKnobs; i++) {
			show(i, target(i));
			View::Control& q = view.controls[i];
			q.pointed = over == turns[AntiochModule::kKnobs + i];
			q.touched = turned == i || over == turns[i] || q.pointed || (!held && over == jacks[i]);
			const int by = sampler->mover(i);
			if (!by)
				continue;
			lights[i].moved = math::clamp(math::rescale(sampler->value(i, i == AntiochModule::SLICES || i == AntiochModule::SENS ? 0 : channel), kRanges[i].low, kRanges[i].high, 0.f, 1.f), 0.f, 1.f);
			q.from = by < 0 ? "CV" : std::string(1, "M1234"[by - 1]);
			q.amount = string::f("%+d", (int) std::lround(target(AntiochModule::AMOUNTS + i) * 100.f));
			if (q.amount == "+0")
				q.amount = "0";
		}
	}
	int struck() const {
		const int latest = sampler->player.latest;
		return latest < 0 || latest >= kVoices ? 0 : latest;
	}

	// What comes in, as the small displays say it.
	void lookAtInputs(double now) {
		typedef AntiochModule M;
		M* const m = sampler;
		const int channel = struck();
		view.theme = m->theme;
		view.note.clear();
		view.velocity.clear();
		if (m->hasPitch()) { // as Zhamba writes it: C-4 is 0 V
			static const char* const names[] = {"C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"};
			const int note = (int) std::lround(m->pitch(channel) * 12.f) + 48;
			view.note = note < 0 ? "LOW" : note >= 120 ? "HI" : names[note % 12] + std::to_string(note / 12);
		}
		m->tap.listenTo(jacks[M::ZHAMBA]);
		const bool cable = m->inputs[M::ZHAMBA].isConnected();
		if (m->inputs[M::VELOCITY].isConnected() || cable)
			view.velocity = std::to_string((int) std::lround(m->velocity(channel) * 100.f));
		view.gated = m->inputs[M::GATE].isConnected() || cable;
		if (now - traced > 1. / 30.) {
			traced = now - traced > .2 ? now : traced + 1. / 30.;
			std::copy(view.gate + 1, view.gate + View::kTrace, view.gate);
			if (const int seen = m->gateSeen.exchange(0))
				view.gate[View::kTrace - 1] = (uint8_t) seen; // otherwise the engine stands still, and so does the gate
		}
		view.slices = (int) view.cuts.size() > 1 ? (int) view.cuts.size() - 1 : 0;
		view.sounds = !view.notes.empty() && view.notes.back().slice >= 0;
		if (view.sounds)
			view.slice = view.notes.back().slice;
		if (view.slice >= view.slices)
			view.slice = -1;

		View::Zhamba& z = view.zhamba;
		z.number = -1;
		z.name.clear();
		if (!cable) {
			z = View::Zhamba();
			return;
		}
		z.patched = true;
		for (int i = 0; i < M::kSignals; i++) {
			z.volts[i] = m->zhamba(M::MOD_IN + i);
			z.both[i] = z.both[i] || z.volts[i] < -.01f;
			z.used[i] = false;
			for (int k = 0; k < M::kMoved; k++)
				z.used[i] = z.used[i] || m->mover(k) == i + 1;
		}
		app::PortWidget* out = m->tap.from();
		if (m->tap.instrument() < 0 || !out)
			return;
		z.number = out->portId;
		if (engine::PortInfo* info = out->getPortInfo()) { // "Instrument 4 SUB"
			const std::string name = info->getName(), before = string::f("Instrument %X ", out->portId);
			if (string::startsWith(name, before))
				z.name = name.substr(before.size());
		}
	}

	// ---- Files.
	void onPathDrop(const PathDropEvent& e) override {
		if (sampler)
			for (const std::string& path : e.paths)
				if (isSampleName(path)) {
					sampler->load(path);
					e.consume(this);
					return;
				}
		ModuleWidget::onPathDrop(e);
	}
	void browse() {
		if (!sampler)
			return;
		static std::string folder; // where the last one was found, for as long as Rack runs
		const std::string path = sampler->loader.state().path;
		if (!path.empty() && system::isDirectory(system::getDirectory(path)))
			folder = system::getDirectory(path);
		osdialog_filters* filters = osdialog_filters_parse("Audio:wav,WAV,wave,aif,AIF,aiff,AIFF,aifc,flac,FLAC,mp3,MP3,ogg,OGG,oga");
		char* chosen = osdialog_file(OSDIALOG_OPEN, folder.empty() ? NULL : folder.c_str(), NULL, filters);
		osdialog_filters_free(filters);
		if (!chosen)
			return;
		sampler->load(chosen);
		folder = system::getDirectory(chosen);
		std::free(chosen);
	}

	void appendContextMenu(ui::Menu* menu) override {
		AntiochModule* m = sampler;
		if (!m)
			return;
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createMenuItem("Load sample", "", [this] { browse(); }));
		menu->addChild(createMenuItem("Remove sample", "", [m] { m->load(""); }, m->loader.state().path.empty()));
		menu->addChild(new ui::MenuSeparator);
		static const int notes[] = {AntiochModule::kC2, AntiochModule::kC2 + 12, AntiochModule::kC2 + 24};
		menu->addChild(createIndexSubmenuItem("First slice", {"C2 (-2 V)", "C3 (-1 V)", "C4 (0 V)"},
			[m]() -> size_t { return m->firstNote == notes[2] ? 2 : m->firstNote == notes[1] ? 1 : 0; }, [m](size_t i) { m->firstNote = notes[i]; }));
		menu->addChild(createIndexSubmenuItem("Theme", std::vector<std::string>(kThemeNames, kThemeNames + kThemes), [m]() -> size_t { return m->theme; }, [m](size_t i) { m->theme = (int) i; }));
		menu->addChild(createBoolMenuItem("Polyphonic L and R", "", [m] { return m->polyphonic.load(); }, [m](bool on) { m->polyphonic = on; }));
	}
};

void Face::drawLayer(const DrawArgs& args, int layer) {
	if (layer != 1)
		return;
	const Screen& screen = widget->screen;
	widget->screen.draw(widget->view);
	halo.draw(args.vg, screen);
	drawGlass(args.vg, toRect(layout::kWave), screen.colours().bg);
	for (const layout::Rect& d : layout::kInputDisplays)
		drawGlass(args.vg, toRect(d), screen.colours().bg);
	for (const layout::Rect& d : layout::kControlDisplays)
		drawGlass(args.vg, toRect(d), screen.colours().bg);
	pixels.draw(args.vg, screen.pixels(), math::Vec(layout::SX, layout::SY));
}

// ---- Knobs.

void Dial::drawLayer(const DrawArgs& args, int layer) {
	if (layer == 1) {
		const Lit& l = widget->lights[place];
		const math::Vec m = box.size.div(2.f);
		enum { LAST = layout::kLights - 1, MIDDLE = LAST / 2 };
		const float at = l.at * LAST, moved = l.moved * LAST;
		for (int i = 0; i <= LAST; i++) {
			const float a = math::rescale((float) i, 0.f, (float) LAST, minAngle, maxAngle);
			const math::Vec p = m.plus(math::Vec(std::sin(a), -std::cos(a)).mult(layout::kRing));
			const bool left = l.middle && i < MIDDLE; // from the middle out to either side, or from the first lamp on
			const float light = i == (l.middle ? (int) MIDDLE : 0) ? 1.f : math::clamp(left ? i - at + 1.f : at - i + 1.f, 0.f, 1.f);
			const float white = l.moved < 0.f ? 0.f : std::max(0.f, 1.f - std::fabs(moved - i));
			drawLamp(args.vg, p, left ? kBlue : kAmber, light * (1.f - white), .7f, .22f);
			drawLamp(args.vg, p, kWarm, white, .7f, .22f);
		}
	}
	Knob::drawLayer(args, layer);
}

// ---- Keys.

static void drawDown(NVGcontext* vg, AntiochWidget* w, math::Rect box) {
	if (!w->face->pictures)
		return;
	const math::Rect bed = toRect(layout::kBed), whole(bed.pos.minus(box.pos), bed.size);
	drawPicture(vg, w->face->pictures->keysDown, whole, math::Rect(0.f, -.5f, box.size.x, box.size.y + 1.f));
}
void Key::draw(const DrawArgs& args) {
	if (down)
		drawDown(args.vg, widget, box);
}
void Key::drawLayer(const DrawArgs& args, int layer) {
	if (layer == 1 && place > 1) {
		const int now = module ? (int) std::lround(getParamQuantity()->getValue()) : place == 6; // the browser's picture shows slices
		if (value < 0 ? now > 0 : now == value)
			drawLamp(args.vg, toVec(layout::kLamps[place - 2]).minus(box.pos), kAmber);
	}
	Switch::drawLayer(args, layer);
}
void LoadKey::draw(const DrawArgs& args) {
	if (down)
		drawDown(args.vg, widget, box);
}
void LoadKey::onAction(const ActionEvent& e) { widget->browse(); }

// ---- The display.

Screen::Hit Wave::at(math::Vec p) { return Screen::hit(widget->view, p.x - layout::kInside, p.y - layout::kInside); }

void Wave::onHover(const HoverEvent& e) {
	const Screen::Hit h = at(e.pos);
	over = !widget->sampler ? 0 : h.kind == Screen::Hit::START ? 1 : h.kind == Screen::Hit::END ? 2 : 0;
	OpaqueWidget::onHover(e);
}
void Wave::onButton(const ButtonEvent& e) {
	AntiochModule* m = widget->sampler;
	if (!m || e.button != GLFW_MOUSE_BUTTON_LEFT || (e.mods & RACK_MOD_MASK))
		return; // the module's own menu, and taking hold of it
	e.consume(this);
	if (e.action != GLFW_PRESS)
		return;
	const Screen::Hit h = at(e.pos);
	empty = !widget->view.sample;
	if (h.kind == Screen::Hit::START || h.kind == Screen::Hit::END) {
		held = h.kind == Screen::Hit::START ? 1 : 2;
		from = was = m->paramQuantities[AntiochModule::START + held - 1]->getValue();
	}
	else if (h.kind != Screen::Hit::NOTHING) {
		m->player.previewSlice = h.slice;
		m->clicked = true;
	}
}
void Wave::onDragMove(const DragMoveEvent& e) {
	if (!held || e.button != GLFW_MOUSE_BUTTON_LEFT)
		return;
	AntiochModule* m = widget->sampler;
	const float fine = (APP->window->getMods() & RACK_MOD_MASK) == RACK_MOD_CTRL ? .1f : 1.f; // as everywhere in Rack
	was = math::clamp(was + fine * e.mouseDelta.x / getAbsoluteZoom() / layout::WAVE_W, 0.f, 1.f);
	const float other = m->paramQuantities[held == 1 ? AntiochModule::END : AntiochModule::START]->getValue();
	m->paramQuantities[AntiochModule::START + held - 1]->setValue(held == 1 ? std::min(was, other) : std::max(was, other));
}
void Wave::onDragEnd(const DragEndEvent& e) {
	AntiochModule* m = widget->sampler;
	if (e.button != GLFW_MOUSE_BUTTON_LEFT || !m)
		return;
	m->clicked = false;
	if (!held)
		return;
	const int id = AntiochModule::START + held - 1;
	held = 0;
	const float to = m->paramQuantities[id]->getValue(); // where it is going: Rack takes a moment to get the parameter there
	if (to == from)
		return;
	history::ParamChange* h = new history::ParamChange;
	h->name = "move " + m->paramQuantities[id]->name;
	h->moduleId = m->id;
	h->paramId = id;
	h->oldValue = from;
	h->newValue = to;
	APP->history->push(h);
}
void Wave::onDragDrop(const DragDropEvent& e) {
	if (e.origin == this && e.button == GLFW_MOUSE_BUTTON_LEFT && empty)
		widget->browse();
}

} // namespace antioch

Model* modelAntioch = createModel<antioch::AntiochModule, antioch::AntiochWidget>("Antioch");
