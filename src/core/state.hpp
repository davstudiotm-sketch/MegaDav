#pragma once

#include <Geode/Geode.hpp>

namespace megadav {

constexpr int SPAM_MODES = 8;
constexpr int CLICK_PRESETS = 8;

struct State {
    bool noclip = false;
    bool noclipP1 = true;
    bool noclipP2 = true;
    bool noclipPractice = false;
    bool safeMode = true;
    bool autoSafe = true;
    bool showBadge = true;
    bool jumpHack = false;
    bool noParticles = false;
    bool noTrail = false;
    bool hideUi = false;

    bool speedOn = false;
    float speed = 1.f;

    bool spam = false;
    int spamTrigger = 0;
    int spamTriggerCps = 8;
    int spamHold = 50;
    bool spamMatch = false;
    bool spamQuick = false;
    bool spamStraight = true;
    bool spamUfoStraight = false;
    int spamPath = 0;
    int spamAngle = 20;
    int spamCps[SPAM_MODES] = { 30, 20, 30, 24, 15, 30, 30, 30 };

    bool click = false;
    int clickAll = 2;
    int clickWave = 2;
    int clickShip = 2;
    int clickScope = 0;

    bool statusHud = true;
    bool cpsHud = false;
    bool clicksHud = false;
    bool deathsHud = false;
    bool timerHud = false;

    bool glass = false;
    int glassOpacity = 55;
    bool glassShine = true;
    int dim = 55;
    int theme = 0;
    int accent = 0x00E5FF;
    int panel = 0x0C1024;
    int ink = 0xFFFFFF;
    int uiScale = 100;
    int launcher = 0;

    bool english = true;
    bool tutorialDone = false;
};

State& state();
void loadState();
void saveState();
void resetState();
bool savesBlocked();
void applySpeed(bool inLevel);
void refreshBadge();
void applyLive();

}
