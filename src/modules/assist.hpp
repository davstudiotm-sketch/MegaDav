#pragma once

#include <Geode/Geode.hpp>

namespace megadav {

bool assistIntercept(GJBaseGameLayer* layer, bool down, int button, bool first);
void assistTick(PlayLayer* layer);
void assistReset();

}
