#include "Link.hpp"
using namespace zhamba;

Link Link::all[LINKS];
int Link::find(int64_t tracker) {
	for (int i = 0; tracker >= 0 && i < LINKS; i++)
		if (all[i].tracker == tracker && all[i].rack == APP)
			return i;
	return -1;
}
int Link::take(int64_t tracker) {
	for (int i = 0; i < LINKS; i++) {
		int64_t nobody = -1;
		if (all[i].tracker.compare_exchange_strong(nobody, tracker)) {
			all[i].rack = APP;
			return i;
		}
	}
	return -1;
}

void Tap::listenTo(app::PortWidget* in) {
	const std::vector<app::CableWidget*> cables = APP->scene->rack->getCompleteCablesOnPort(in);
	out = cables.size() == 1 ? cables[0]->outputPort : nullptr;
	if (out && zhambaTheme(out->module) < 0) // another module's
		out = nullptr;
	set(out ? out->module->id : -1, out ? out->portId : -1);
}
void Tap::set(int64_t module, int to) {
	if (module == tracker && to == port)
		return;
	tracker = module;
	link = Link::find(module);
	port = to;
}
void Tap::toJson(json_t* data) const {
	if (port < 0)
		return;
	json_object_set_new(data, "tracker", json_integer(tracker));
	if (port < kInstruments)
		json_object_set_new(data, "instrument", json_integer(port));
	else
		json_object_set_new(data, "jack", json_integer(port - kInstruments));
}
void Tap::fromJson(json_t* data) {
	const json_t *t = json_object_get(data, "tracker"), *i = json_object_get(data, "instrument"), *k = json_object_get(data, "jack");
	if (!json_is_integer(t))
		return;
	if (json_is_integer(k) && json_integer_value(k) >= 0 && json_integer_value(k) < kLogicJacks)
		set(json_integer_value(t), kInstruments + (int) json_integer_value(k));
	else if (json_is_integer(i) && json_integer_value(i) >= 0 && json_integer_value(i) < kInstruments)
		set(json_integer_value(t), (int) json_integer_value(i));
}
