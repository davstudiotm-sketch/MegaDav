#pragma once

#include <Geode/Geode.hpp>

namespace megadav {

void extrapTick(PlayerObject* player, bool first, cocos2d::CCPoint before, cocos2d::CCPoint after, float step);
void extrapBegin(GJBaseGameLayer* layer);
void extrapEnd(GJBaseGameLayer* layer, float delta);
void extrapRestore();
void extrapReset();

}
