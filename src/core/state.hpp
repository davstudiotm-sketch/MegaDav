#pragma once

#include <Geode/Geode.hpp>

namespace megadav {

struct State {
    bool noclip = false;
    bool noclipP1 = true;
    bool noclipP2 = true;
    bool safeMode = true;
    bool autoSafe = true;
    bool speedOn = false;
    float speed = 1.f;
    bool fpsOn = false;
    int fps = 60;
    bool spam = false;
    int spamCps = 20;
    int spamHold = 50;
    bool click = false;
    int clickTicks = 2;
    bool english = true;
    bool tutorialDone = false;
};

State& state();
void loadState();
void saveState();
bool savesBlocked();
void applySpeed(bool inLevel);
void refreshFps();
void refreshBadge();

}
