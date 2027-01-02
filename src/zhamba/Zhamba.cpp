// The tracker. The audio thread plays; everything that has to do with editing belongs to the window's thread.
#include "Drawing.hpp"
#include "Link.hpp"
#include "ui/Example.hpp"
using namespace zhamba;

const char* const kLogicNames[kLogicJacks] = {"MIN", "MAX", "DIFF", "S&H", "AND", "OR", "XOR", "X>Y"};

// ---- The module.

// What can hold a key down. A key is up when nothing holds it any more.
enum Hand { HAND_MOUSE = 1, HAND_SLIDE = 2, HAND_STAY = 4, HAND_TYPED = 8, HAND_TYPED_RIGHT = 16, HAND_GATE = 32, HAND_PARAM = 64 };

struct ZhambaModule : engine::Module {
	enum { SOURCE_X = kKeys, SOURCE_Y, PARAMS }; // the keys, and the logic centre's knobs
	enum InputId { IN_A, IN_CLOCK = 4, IN_RUN, IN_RESET, IN_KEY, IN_X = IN_KEY + kKeys, IN_Y, INPUTS };
	enum { OUT_VOLTS = kInstruments, OUT_GATES = OUT_VOLTS + kResults, OUTPUTS = OUT_GATES + kResults };

	Player player;

	// ---- The window's thread.
	Document doc;
	Editor editor;
	int hands[kKeys] = {};
	View view;

	// ---- Between the two.
	struct Gate {
		uint8_t key;
		bool on;
	};
	Queue<Gate, 256> gates;

	struct OutputInfo : engine::PortInfo { // with the instrument's own name
		std::string getName() override {
			const uint8_t* s = static_cast<ZhambaModule*>(module)->doc.song().b + Song::inst(portId, INST_NAME);
			const std::string own = string::trim(std::string((const char*) s, 8));
			return string::f("Instrument %X", portId) + (own.empty() ? "" : " " + own);
		}
	};

	ZhambaModule() : editor(doc) {
		config(PARAMS, INPUTS, OUTPUTS, 0);
		static const char* const names[kKeys] = {"LEFT", "DOWN", "UP", "RIGHT", "SHIFT", "OPTION", "EDIT", "PLAY"};
		for (int k = 0; k < kKeys; k++) {
			configButton(k, names[k]);
			configInput(IN_KEY + k, names[k]);
		}
		for (int k = 0; k < 4; k++)
			configInput(IN_A + k, std::string(1, "ABCD"[k]));
		configInput(IN_CLOCK, "Clock");
		configInput(IN_RUN, "Run");
		configInput(IN_RESET, "Reset");
		for (int i = 0; i < kInstruments; i++)
			configOutput<OutputInfo>(i)->description = "Eight signals in one cable: V/OCT, GATE, VEL, MOD, CC1 to CC4.\nThe cable has the newest note. Zhamba Split and Antioch play all the notes of a chord";
		std::vector<std::string> sources;
		for (int i = 0; i < Lamps::PLACES; i++) {
			const int k = Lamps::sourceAt(i);
			sources.push_back(isTrack(k) ? string::f("Track %d", k) : string::f("Input %c", "ABCD"[k - SOURCE_A]));
		}
		configSwitch(SOURCE_X, 0.f, Lamps::PLACES - 1.f, kFirstX, "X", sources);
		configSwitch(SOURCE_Y, 0.f, Lamps::PLACES - 1.f, kFirstY, "Y", sources);
		for (int i = 0; i < 2; i++)
			configInput(IN_X + i, i ? "Y" : "X")->description = "CV added to the knob: 1 V per number";
		static const char* const gives[kLogicJacks] = {"V/OCT: the lower of X and Y", "V/OCT: the higher of X and Y", "V/OCT: X minus Y", "V/OCT: X, held each time Y strikes",
			"Gate: X and Y both play", "Gate: X or Y plays", "Gate: only one of X and Y plays", "Gate: X is higher than Y"};
		for (int k = 0; k < kLogicJacks; k++)
			configOutput(OUT_VOLTS + k, kLogicNames[k])->description = gives[k];

		editor.send = [this](const Message& m) {
			doc.sync(player);
			player.send(m.type, m.a, m.b, m.c, m.d, m.e);
		};
		editor.seed = random::u32() | 1;
		doc.onEdit = [this](const Edit& e, bool recorded) { remember(e, recorded); };
		doc.sync(player);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override { player.setSampleRate(e.sampleRate); }

	void onAdd(const AddEvent& e) override { link = Link::take(id); }
	void onRemove(const RemoveEvent& e) override {
		if (link >= 0)
			Link::all[link].leave();
		link = -1;
	}

	// What X (0) or Y (1) is: where the knob stands, and as many places further round as there are volts at its input.
	int source(int i) {
		const float turned = params[SOURCE_X + i].getValue() + math::clamp(inputs[IN_X + i].getVoltage(), -12.f, 12.f);
		return Lamps::sourceAt(math::eucMod((int) std::round(turned), Lamps::PLACES));
	}

	void process(const ProcessArgs& args) override {
		play();
		for (int i = 0; i < kInstruments; i++) {
			engine::Output& o = outputs[i];
			if (!o.isConnected())
				continue;
			o.setChannels(kChannels);
			for (int c = 0; c < kChannels; c++)
				o.setVoltage(player.out(i, c), c);
			if (link >= 0)
				Link::all[link].write(args.frame, i, player);
		}
		for (int r = 0; r < kResults; r++) {
			outputs[OUT_VOLTS + r].setVoltage(player.resultVolts(r));
			outputs[OUT_GATES + r].setVoltage(player.resultGate(r));
			if (link >= 0)
				Link::all[link].write(args.frame, r, player.voltsGate(r));
		}
		if (link >= 0)
			Link::all[link].written(args.frame);
	}
	// Bypassed, its outputs are silent and the song goes on, so that the display and the keys stay true and it is in time afterwards.
	void processBypass(const ProcessArgs& args) override { play(); }

	void play() {
		Inputs in;
		in.x = source(0);
		in.y = source(1);
		for (int k = 0; k < 4; k++) {
			in.patched[k] = inputs[IN_A + k].isConnected();
			in.in[k] = inputs[IN_A + k].getVoltage();
		}
		in.clockPatched = inputs[IN_CLOCK].isConnected();
		in.clock = inputs[IN_CLOCK].getVoltage();
		in.run = inputs[IN_RUN].getVoltage();
		in.reset = inputs[IN_RESET].getVoltage();
		player.process(in);
		if (++gateWait >= 16) {
			gateWait = 0;
			for (int k = 0; k < kKeys; k++) {
				const bool was = gateIn[k].high;
				gateIn[k].rise(inputs[IN_KEY + k].getVoltage());
				if (gateIn[k].high != was)
					gates.push({(uint8_t) k, !was});
			}
		}
	}

	// ---- Keys.
	void hold(int key, int hand, bool on) {
		const int was = hands[key];
		hands[key] = on ? was | hand : was & ~hand;
		if (!was && hands[key]) {
			editor.keyDown((Key) key, system::getTime());
			repeat.press((Key) key, system::getTime());
		}
		else if (was && !hands[key]) {
			editor.keyUp((Key) key);
			repeat.release((Key) key, system::getTime());
		}
		settle();
	}
	// An edit lasts for as long as a key is held. A right-clicked one can stay down for hours, and Rack's undo may come at any time.
	void settle() {
		int by = 0;
		for (int h : hands)
			by |= h;
		if (!(by & ~HAND_STAY))
			doc.finish();
	}
	void letGo(int which) { // of every key that these hands hold
		for (int k = 0; k < kKeys; k++)
			if (hands[k] & which)
				hold(k, which, false);
	}

	// Once for every picture on the window.
	void frame(Screen& screen) {
		const double now = system::getTime();
		Gate g;
		if (now - lastFrame > .5) { // the window was closed: what was pressed meanwhile is over, and nobody says that a typed key came up
			while (gates.pop(g)) {}
			letGo(HAND_GATE | HAND_TYPED | HAND_TYPED_RIGHT);
			traceAt = now;
		}
		lastFrame = now;
		while (gates.pop(g))
			hold(g.key, HAND_GATE, g.on);
		for (int k = 0; k < kKeys; k++) { // other modules can turn the keys' parameters
			const bool on = params[k].getValue() > .5f;
			if (on != !!(hands[k] & HAND_PARAM))
				hold(k, HAND_PARAM, on);
		}
		const int again = repeat.due(now);
		if (again >= 0)
			editor.keyRepeat((Key) again);
		Recorded r;
		while (player.nextRecorded(r))
			editor.write(r);
		StepShown s;
		while (player.nextStep(s))
			screen.step(s);
		LaneRow l;
		while (player.nextLane(l))
			screen.lane(l);
		view = player.view();
		if (!view.playing && !inputs[IN_CLOCK].isConnected())
			view.tempo = doc.song().tempo(); // also before the engine has run
		editor.setPlaying(view.playing, view.mode);
		editor.sourceX = source(0);
		editor.sourceY = source(1);
		for (int n = 0; traceAt <= now && n < 12; n++, traceAt += 1. / 75.)
			screen.trace(view);
		settle();
		if (editor.armed < 0)
			recording = nullptr;
		doc.sync(player);
	}

	// ---- Rack's undo.
	struct SongEdit : history::ModuleAction {
		Edit edit;
		void apply(bool forward) {
			ZhambaModule* m = dynamic_cast<ZhambaModule*>(APP->engine->getModule(moduleId));
			if (!m)
				return;
			m->doc.apply(edit, forward);
			m->editor.songReplaced();
			m->doc.sync(m->player);
		}
		void undo() override { apply(false); }
		void redo() override { apply(true); }
	};
	const history::Action* recording = nullptr; // the step that a recording grows in, for as long as it is Rack's last one
	void remember(const Edit& e, bool recorded) {
		const auto& done = APP->history->actions;
		if (recorded && recording && !done.empty() && done.back() == recording && APP->history->actionIndex == (int) done.size()) {
			SongEdit* last = dynamic_cast<SongEdit*>(done.back()); // `recording` itself may be gone, and another action in its place
			if (last && last->moduleId == id) {
				last->edit.insert(last->edit.end(), e.begin(), e.end());
				return;
			}
		}
		SongEdit* h = new SongEdit;
		h->name = "edit song";
		h->moduleId = id;
		h->edit = e;
		APP->history->push(h);
		recording = recorded ? h : nullptr;
	}

	// ---- Saving and opening. A song is text, and where the screen was is kept beside it.
	json_t* dataToJson() override {
		json_t *data = json_object(), *lines = json_array(), *place = json_object(), *cursors = json_array();
		for (const std::string& l : doc.song().save())
			json_array_append_new(lines, json_stringn(l.c_str(), l.size()));
		json_object_set_new(data, "song", lines);
		for (const Place& p : places())
			json_object_set_new(place, p.name, json_integer(*p.value));
		for (const Editor::Cursor& c : editor.cursors)
			json_array_append_new(cursors, json_pack("[i, i]", c.row, c.col));
		json_object_set_new(place, "screen", json_integer(editor.screen));
		json_object_set_new(place, "cursors", cursors);
		json_object_set_new(data, "place", place);
		json_object_set_new(data, "muted", json_integer(editor.muted));
		json_object_set_new(data, "live", json_boolean(editor.live));
		return data;
	}
	void dataFromJson(json_t* data) override {
		std::vector<std::string> lines;
		size_t k;
		json_t* line;
		json_array_foreach(json_object_get(data, "song"), k, line) if (json_is_string(line))
			lines.push_back(json_string_value(line));
		Song song;
		if (!song.load(lines)) {
			WARN("Zhamba: this patch holds no song that can be read");
			return;
		}
		doc.load(song);
		const json_t *place = json_object_get(data, "place"), *cursors = json_object_get(place, "cursors");
		for (const Place& p : places())
			*p.value = math::clamp((int) json_integer_value(json_object_get(place, p.name)), 0, p.max);
		editor.screen = (ScreenId) math::clamp((int) json_integer_value(json_object_get(place, "screen")), 0, kScreens - 1);
		for (int s = 0; s < kScreens; s++) {
			const json_t* c = json_array_get(cursors, s);
			editor.putCursor((ScreenId) s, (int) json_integer_value(json_array_get(c, 0)), (int) json_integer_value(json_array_get(c, 1)));
		}
		editor.muted = (int) json_integer_value(json_object_get(data, "muted")) & 255;
		editor.live = json_is_true(json_object_get(data, "live"));
		replaced();
	}
	void onReset(const ResetEvent& e) override {
		Song blank;
		doc.load(blank);
		editor.reset();
		for (int k = SOURCE_X; k <= SOURCE_Y; k++)
			paramQuantities[k]->reset();
		editor.send({Message::STOP, 0, 0, 0, 0, 0});
		editor.send({Message::ARM, -1, 0, 0, 0, 0});
		replaced();
	}
	void onRandomize(const RandomizeEvent& e) override {} // nobody wants that of a song
	void paramsFromJson(json_t* rootJ) override {
		Module::paramsFromJson(rootJ);
		for (int k = 0; k < kKeys; k++) // keys come up again
			params[k].setValue(0.f);
	}

private:
	Schmitt gateIn[kKeys];
	int gateWait = 0, link = -1;
	Repeat repeat{repeatTimes};
	double lastFrame = -1e9, traceAt = 0.;

	struct Place {
		const char* name;
		int* value;
		int max;
	};
	std::vector<Place> places() {
		return {{"songTop", &editor.songTop, kSongRows - 16}, {"track", &editor.track, kTracks - 1}, {"chain", &editor.chain, kChains - 1}, {"phrase", &editor.phrase, kPhrases - 1},
			{"inst", &editor.inst, kInstruments - 1}, {"table", &editor.table, kTables - 1}, {"groove", &editor.groove, kGrooves - 1}};
	}
	void replaced() {
		editor.songReplaced();
		editor.send({Message::MUTE, (int16_t) editor.muted, 0, 0, 0, 0});
		editor.send({Message::LIVE, editor.live, 0, 0, 0, 0});
	}
};

int zhambaTheme(engine::Module* module) {
	const ZhambaModule* m = dynamic_cast<ZhambaModule*>(module);
	return m ? m->doc.song().b[Song::proj(PROJ_THEME)] : -1;
}

// ---- The panel.

struct ZhambaWidget;

// The rendered panel, and on it what the displays show.
struct Displays : widget::Widget {
	ZhambaWidget* face;
	Screen screen;
	Lamps lamps;
	Pixels pixels{layout::SW, layout::SH};
	enum { DOT = 12, GW = (layout::SW + DOT - 1) / DOT, GH = (layout::SH + DOT - 1) / DOT, PAD = 7, GLOW_W = GW + 2 * PAD, GLOW_H = GH + 2 * PAD };
	Pixels halo{GLOW_W, GLOW_H};
	std::vector<Colour> haloPixels;
	std::vector<float> soft[2];
	std::shared_ptr<Pictures> pictures;

	explicit Displays(ZhambaWidget* f) : face(f), haloPixels(GLOW_W * GLOW_H) { box.size = math::Vec(layout::kWidth, layout::kHeight); }
	void draw(const DrawArgs& args) override;
	void drawLayer(const DrawArgs& args, int layer) override;
	void drawHalo(NVGcontext* vg);
	void drawLamps(NVGcontext* vg);
	void onButton(const ButtonEvent& e) override;
	void onSelectKey(const SelectKeyEvent& e) override;
	void onContextDestroy(const ContextDestroyEvent& e) override {
		pixels.forget();
		halo.forget();
		pictures.reset();
	}
};

// One of the eight keys. The left button holds it, and sliding on to another key holds both. The right button keeps it held.
struct KeyCap : app::ParamWidget {
	ZhambaWidget* face = nullptr;
	int key() const { return paramId; }
	void hold(int hand, bool on);
	bool isMine(Widget* origin) const {
		KeyCap* k = dynamic_cast<KeyCap*>(origin);
		return k && k != this && k->face == face;
	}
	void draw(const DrawArgs& args) override;
	void onButton(const ButtonEvent& e) override;
	void onDoubleClick(const DoubleClickEvent& e) override {}
	void onDragStart(const DragStartEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			hold(HAND_MOUSE, true);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			hold(HAND_MOUSE, false);
	}
	void onDragHover(const DragHoverEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && (e.origin == this || isMine(e.origin)))
			e.consume(this);
		ParamWidget::onDragHover(e);
	}
	void onDragEnter(const DragEnterEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && isMine(e.origin))
			hold(HAND_SLIDE, true);
	}
	void onDragLeave(const DragLeaveEvent& e) override { hold(HAND_SLIDE, false); }
	void onSelectKey(const SelectKeyEvent& e) override;
};

// A knob of the logic centre, with the numbers around it. It turns without an end, and a click on a number goes there.
struct Dial : app::ParamWidget {
	ZhambaWidget* face = nullptr;
	Dial() { box.size = math::Vec(2.f * layout::kDial, 2.f * layout::kDial); }
	void turnTo(int place) {
		if (engine::ParamQuantity* q = getParamQuantity())
			q->setValue((float) math::eucMod(place, Lamps::PLACES));
	}
	int place() { return getParamQuantity() ? (int) std::round(getParamQuantity()->getValue()) : 0; }
	void remember(int from) { // one undo step
		if (!module || place() == from)
			return;
		history::ParamChange* h = new history::ParamChange;
		h->name = "turn " + getParamQuantity()->name;
		h->moduleId = module->id;
		h->paramId = paramId;
		h->oldValue = (float) from;
		h->newValue = (float) place();
		APP->history->push(h);
	}
	void onHover(const HoverEvent& e) override {
		if (e.pos.minus(box.size.div(2.f)).norm() <= layout::kDial)
			ParamWidget::onHover(e);
	}
	void onButton(const ButtonEvent& e) override {
		const math::Vec d = e.pos.minus(box.size.div(2.f));
		if (d.norm() > layout::kDial)
			return;
		ParamWidget::onButton(e);
		if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT || (e.mods & RACK_MOD_MASK))
			return;
		onKnob = d.norm() <= layout::kKnob + .8f;
		if (!onKnob) {
			const int from = place();
			turnTo((int) std::round(std::atan2(d.x, -d.y) * Lamps::PLACES / (2. * M_PI)));
			remember(from);
		}
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		if (!onKnob)
			return;
		ParamWidget::onDoubleClick(e);
		start = place(); // the button is still down: a drag goes on from there
	}
	void onDragStart(const DragStartEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || !onKnob)
			return;
		turning = true;
		start = place();
		moved = 0.f;
		APP->window->cursorLock();
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!turning)
			return;
		moved += e.mouseDelta.x - e.mouseDelta.y;
		turnTo(start + (int) std::round(moved / 12.f));
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (!turning)
			return;
		turning = false;
		APP->window->cursorUnlock();
		remember(start);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (!settings::knobScroll)
			return ParamWidget::onHoverScroll(e);
		scrolled += e.scrollDelta.y;
		const int by = (int) (scrolled / 24.f), from = place();
		if (by) {
			scrolled = 0.f;
			turnTo(from + math::clamp(by, -1, 1));
			remember(from);
		}
		e.consume(this);
	}
	void onSelectKey(const SelectKeyEvent& e) override;

private:
	bool onKnob = false, turning = false;
	int start = 0;
	float moved = 0.f, scrolled = 0.f;
};

struct TrackerJack : Jack {
	ZhambaWidget* face = nullptr;
	void onSelectKey(const SelectKeyEvent& e) override;
};

// A slider in the module's menu, in milliseconds.
struct TimeSlider : ui::Slider {
	struct Time : Quantity {
		std::string label;
		float (*get)(const RepeatTimes&);
		void (RepeatTimes::*set)(float);
		float least, most;
		void setValue(float v) override { (repeatTimes.*set)(v / 1000.f); }
		float getValue() override { return get(repeatTimes) * 1000.f; }
		float getMinValue() override { return least * 1000.f; }
		float getMaxValue() override { return most * 1000.f; }
		float getDefaultValue() override { return get(RepeatTimes()) * 1000.f; }
		float getDisplayValue() override { return std::round(getValue()); }
		std::string getLabel() override { return label; }
		std::string getUnit() override { return " ms"; }
	} time;
	TimeSlider(const std::string& label, float (*get)(const RepeatTimes&), void (RepeatTimes::*set)(float), float least, float most) {
		time.label = label;
		time.get = get;
		time.set = set;
		time.least = least;
		time.most = most;
		quantity = &time;
		box.size.x = 220.f;
	}
};

struct ZhambaWidget : app::ModuleWidget {
	ZhambaModule* tracker = nullptr;
	std::unique_ptr<Example> example; // where there is no module

	Displays* displays;
	const Editor& editor() const { return tracker ? tracker->editor : example->editor; }
	const View& view() const { return tracker ? tracker->view : example->view; }

	explicit ZhambaWidget(ZhambaModule* m) : tracker(m) {
		using namespace layout;
		setModule(m);
		box.size = math::Vec(kWidth, kHeight);
		addChild(displays = new Displays(this));
		if (!m)
			example.reset(new Example(displays->screen));
		for (int i = 0; i < kKeys; i++) {
			KeyCap* k = createParam<KeyCap>(math::Vec(kKeyCaps[i].x - 1.5f, kKeyCaps[i].y - 1.5f), m, kKeyOrder[i]);
			k->box.size = math::Vec(kKeyCaps[i].w + 3.f, kKeyCaps[i].h + 3.f);
			k->face = this;
			addParam(k);
			input(kKeyJacks[i], ZhambaModule::IN_KEY + kKeyOrder[i]);
		}
		for (int k = 0; k < 4; k++)
			input(kInputs[k], ZhambaModule::IN_A + k);
		for (int i = 0; i < 2; i++)
			input(kSourceJacks[i], ZhambaModule::IN_X + i);
		for (int k = 0; k < 3; k++)
			input(kTransport[k], ZhambaModule::IN_CLOCK + k);
		for (int i = 0; i < kInstruments; i++)
			output(kOutputs[i], i);
		for (int i = 0; i < 2 * kResults; i++)
			output(kResultJacks[i], ZhambaModule::OUT_VOLTS + i);
		for (int i = 0; i < 2; i++) {
			Dial* d = createParamCentered<Dial>(toVec(kKnobs[i]), m, ZhambaModule::SOURCE_X + i);
			d->face = this;
			addParam(d);
		}
	}
	void output(const layout::Point& p, int id) {
		TrackerJack* j = createOutputCentered<TrackerJack>(toVec(p), module, id);
		j->face = this;
		addOutput(j);
	}
	void input(const layout::Point& p, int id) {
		TrackerJack* j = createInputCentered<TrackerJack>(toVec(p), module, id);
		j->face = this;
		addInput(j);
	}

	bool hasFocus() const {
		for (Widget* w = APP->event->getSelectedWidget(); w; w = w->parent)
			if (w == this)
				return true;
		return false;
	}
	void step() override {
		if (tracker) {
			if (!hasFocus())
				tracker->letGo(HAND_TYPED | HAND_TYPED_RIGHT);
			tracker->frame(displays->screen);
		}
		ModuleWidget::step();
	}

	// The computer's keyboard, while the module has the focus: after a click on it, until a click elsewhere.
	template <class E>
	void typed(const E& e, Widget* target) {
		if (!tracker)
			return;
		int key = -1, hand = HAND_TYPED;
		switch (e.key) {
			case GLFW_KEY_LEFT: key = KEY_LEFT; break;
			case GLFW_KEY_DOWN: key = KEY_DOWN; break;
			case GLFW_KEY_UP: key = KEY_UP; break;
			case GLFW_KEY_RIGHT: key = KEY_RIGHT; break;
			case GLFW_KEY_LEFT_SHIFT: key = KEY_SHIFT; break;
			case GLFW_KEY_RIGHT_SHIFT:
				key = KEY_SHIFT;
				hand = HAND_TYPED_RIGHT;
				break;
			case GLFW_KEY_SPACE: key = KEY_PLAY; break;
			default: // where Z and X are, and what is called so on this keyboard
				if (e.key == GLFW_KEY_Z || e.keyName == "z")
					key = KEY_OPTION;
				else if (e.key == GLFW_KEY_X || e.keyName == "x")
					key = KEY_EDIT;
		}
		if (e.action != GLFW_RELEASE && (e.mods & (GLFW_MOD_CONTROL | GLFW_MOD_ALT | GLFW_MOD_SUPER))) { // these are Rack's, its repeated undo too
			if (e.action == GLFW_PRESS)
				tracker->letGo(HAND_TYPED | HAND_TYPED_RIGHT);
			return;
		}
		if ((e.key == GLFW_KEY_DELETE || e.key == GLFW_KEY_BACKSPACE) && !APP->scene->rack->hasSelection()) // Rack would delete the whole module
			e.consume(target);
		if (key < 0)
			return;
		// Only these two: the system also sends GLFW_REPEAT, and Rack RACK_HELD for every picture, while the key stays down.
		if (e.action == GLFW_PRESS || e.action == GLFW_RELEASE)
			tracker->hold(key, hand, e.action == GLFW_PRESS);
		e.consume(target);
	}
	void onSelectKey(const SelectKeyEvent& e) override { typed(e, this); }

	void appendContextMenu(ui::Menu* menu) override {
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createMenuLabel("Arrow keys"));
		menu->addChild(new TimeSlider("Repeat delay", [](const RepeatTimes& t) { return t.delay; }, &RepeatTimes::setDelay, RepeatTimes::delayMin(), RepeatTimes::delayMax()));
		menu->addChild(new TimeSlider("Repeat interval", [](const RepeatTimes& t) { return t.interval; }, &RepeatTimes::setInterval, RepeatTimes::intervalMin(), RepeatTimes::intervalMax()));
	}
};

void Displays::draw(const DrawArgs& args) {
	if (!pictures)
		pictures = Pictures::get();
	const math::Rect whole(math::Vec(), box.size);
	drawPicture(args.vg, pictures->tracker, whole, whole);
}

void Displays::drawLayer(const DrawArgs& args, int layer) {
	if (layer != 1)
		return;
	screen.draw(face->editor(), face->view(), system::getTime() * 1000.);
	drawHalo(args.vg);
	for (const layout::Rect& d : layout::kDisplay)
		drawGlass(args.vg, toRect(d), screen.colours().bg);
	pixels.draw(args.vg, screen.pixels(), math::Vec(layout::SX, layout::SY));
	lamps.update(face->editor(), face->view(), system::getTime() * 1000.);
	drawLamps(args.vg);
}

void Displays::drawLamps(NVGcontext* vg) {
	nvgSave(vg);
	nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
	for (int i = 0; i < Lamps::kLamps; i++) {
		const float light = math::clamp(lamps[i].light, 0.f, 1.f), glow = std::min(1.f, 2.6f * settings::haloBrightness) * light;
		if (light < .02f)
			continue;
		const layout::Point& p = layout::kLamps[i];
		const NVGcolor c = toColor(lamps[i].colour);
		auto disc = [&](float radius) {
			nvgBeginPath(vg);
			nvgCircle(vg, p.x, p.y, radius);
		};
		if (glow > 0.f) {
			disc(9.f);
			nvgFillPaint(vg, nvgRadialGradient(vg, p.x, p.y, 1.f, 9.f, nvgTransRGBAf(c, .6f * glow), nvgTransRGBAf(c, 0.f)));
			nvgFill(vg);
		}
		disc(1.9f);
		nvgFillColor(vg, nvgTransRGBAf(c, light));
		nvgFill(vg);
		disc(.9f);
		nvgFillColor(vg, nvgRGBAf(1.f, 1.f, 1.f, .6f * light));
		nvgFill(vg);
	}
	nvgRestore(vg);
}

// The light that the displays throw on what is around them: the picture made very small and soft, and drawn large again.
void Displays::drawHalo(NVGcontext* vg) {
	const float paper = (screen.colours().bg & 255) > 128 ? .3f : 1.f;
	const float alpha = settings::haloBrightness * (.24f + 1.36f * (1.f - settings::rackBrightness)) * paper;
	if (alpha < .004f)
		return;
	// with a margin of two rows all round, so that no neighbour is missing
	enum { M = 2, AW = GLOW_W + 2 * M, AH = GLOW_H + 2 * M, SIZE = AW * AH * 3 };
	std::vector<float>&a = soft[0], &b = soft[1];
	a.assign(SIZE, 0.f);
	b.assign(SIZE, 0.f);
	const Colour* px = screen.pixels();
	for (int y = 0; y < GH; y++)
		for (int x = 0; x < GW; x++) {
			float* to = &a[((y + PAD + M) * AW + x + PAD + M) * 3];
			for (int j = 1; j < DOT; j += 3)
				for (int i = 1; i < DOT; i += 3) {
					const Colour c = px[std::min(layout::SH - 1, y * DOT + j) * layout::SW + std::min(layout::SW - 1, x * DOT + i)];
					for (int k = 0; k < 3; k++)
						to[k] += (c >> k * 8 & 255) / 16.f;
				}
		}
	for (int n = 0; n < 6; n++) {
		const int d = n % 2 ? AW * 3 : 3;
		const float* from = a.data();
		float* to = b.data();
		for (int i = AW * 3 * M; i < SIZE - AW * 3 * M; i++)
			to[i] = from[i] * .4f + (from[i - d] + from[i + d]) * .2f + (from[i - 2 * d] + from[i + 2 * d]) * .1f;
		a.swap(b);
	}
	for (int y = 0; y < GLOW_H; y++)
		for (int x = 0; x < GLOW_W; x++) {
			const float* c = &a[((y + M) * AW + x + M) * 3];
			haloPixels[y * GLOW_W + x] = 0xff000000 | (Colour) c[0] | (Colour) c[1] << 8 | (Colour) c[2] << 16;
		}
	halo.drawGlow(vg, &haloPixels[0], math::Rect(layout::SX - PAD * DOT, layout::SY - PAD * DOT, GLOW_W * DOT, GLOW_H * DOT), alpha);
}

void Displays::onButton(const ButtonEvent& e) {
	if (!face->tracker || e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT || (e.mods & RACK_MOD_MASK & ~GLFW_MOD_SHIFT)) // Shift is one of the eight keys
		return;
	bool big = false; // the two large displays are for the pointer; at the others the module can be taken hold of
	for (int k : {layout::DISPLAY_PATTERN, layout::DISPLAY_ROWS}) {
		const layout::Rect& d = layout::kDisplay[k];
		big = big || math::Rect(d.x, d.y, d.w, d.h).contains(e.pos);
	}
	if (!big)
		return;
	const Screen::Hit h = screen.hitAt((int) std::floor(e.pos.x) - layout::SX, (int) std::floor(e.pos.y) - layout::SY);
	Editor& editor = face->tracker->editor;
	switch (editor.picking && h.kind != Screen::Hit::PICK ? Screen::Hit::NOTHING : h.kind) {
		case Screen::Hit::PICK:
			if (editor.picking) {
				editor.pickX = h.a;
				editor.pickY = h.b;
			}
			break;
		case Screen::Hit::CELL: editor.clickCell(h.a, h.b); break;
		case Screen::Hit::SCREEN: editor.go((ScreenId) h.a); break;
		case Screen::Hit::INSTRUMENT: editor.clickInstrument(h.a); break;
		default: break;
	}
	e.consume(this);
}
void Displays::onSelectKey(const SelectKeyEvent& e) { face->typed(e, this); }
void KeyCap::onSelectKey(const SelectKeyEvent& e) { face->typed(e, this); }
void Dial::onSelectKey(const SelectKeyEvent& e) { face->typed(e, this); }
void TrackerJack::onSelectKey(const SelectKeyEvent& e) { face->typed(e, this); }

void KeyCap::hold(int hand, bool on) {
	if (face->tracker)
		face->tracker->hold(key(), hand, on);
}

void KeyCap::onButton(const ButtonEvent& e) {
	if (e.button == GLFW_MOUSE_BUTTON_RIGHT && face->tracker) {
		if (e.action == GLFW_PRESS)
			hold(HAND_STAY, !(face->tracker->hands[key()] & HAND_STAY));
		e.consume(this);
		return;
	}
	if (e.button == GLFW_MOUSE_BUTTON_LEFT && e.action == GLFW_PRESS)
		hold(HAND_STAY, false);
	ParamWidget::onButton(e);
}

void KeyCap::draw(const DrawArgs& args) {
	const std::shared_ptr<Pictures>& pictures = face->displays->pictures;
	if (!pictures || !face->tracker)
		return;
	const layout::Rect& all = layout::kKeysArea;
	if (face->tracker->editor.isHeld((Key) key())) {
		const math::Rect whole(math::Vec(all.x, all.y).minus(box.pos), math::Vec(all.w, all.h));
		drawPicture(args.vg, pictures->keysDown, whole, math::Rect(0.f, -.5f, box.size.x, box.size.y + 1.f));
	}
	if (face->tracker->hands[key()] & HAND_STAY) {
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 2.5f, 2.5f, box.size.x - 5.f, box.size.y - 5.f, 3.f);
		nvgStrokeWidth(args.vg, .75f);
		nvgStrokeColor(args.vg, nvgRGBA(0xff, 0xd2, 0xa6, 230));
		nvgStroke(args.vg);
	}
}

Model* modelZhamba = createModel<ZhambaModule, ZhambaWidget>("Zhamba");
