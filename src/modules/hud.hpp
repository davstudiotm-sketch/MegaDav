#pragma once

#include <Geode/Geode.hpp>

namespace megadav {

void hudInit(PlayLayer* layer);
void hudReset();
void hudClick(double now);
void hudBlocked(double now);
void hudUpdate(PlayLayer* layer, int tick);
double hudCps(double now);

}
