#pragma once

#include <Geode/Geode.hpp>
#include <string>

namespace megadav {

extern char const* const CLICK_PRESET_NAMES[8];
extern int const CLICK_PRESET_ALL[8];
extern int const CLICK_PRESET_WAVE[8];

bool assistIntercept(GJBaseGameLayer* layer, bool down, int button, bool first);
void assistTick(PlayLayer* layer);
void assistReset();
int assistAttemptTicks();
std::string assistStatus();
int clickPresetIndex();

}
