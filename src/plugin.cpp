#include "plugin.hpp"

Plugin* pluginInstance;
zhamba::RepeatTimes repeatTimes;

void init(Plugin* p) {
	pluginInstance = p;
	p->addModel(modelZhamba);
	p->addModel(modelZhambaSplit);
	p->addModel(modelAntioch);
}

// Rack keeps these with its own settings, for all patches.
json_t* settingsToJson() {
	return json_pack("{s:f, s:f}", "repeatDelay", repeatTimes.delay, "repeatInterval", repeatTimes.interval);
}

void settingsFromJson(json_t* settings) {
	const json_t *delay = json_object_get(settings, "repeatDelay"), *interval = json_object_get(settings, "repeatInterval");
	if (json_is_number(delay))
		repeatTimes.setDelay(json_number_value(delay));
	if (json_is_number(interval))
		repeatTimes.setInterval(json_number_value(interval));
}
