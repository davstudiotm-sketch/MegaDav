#include "state.hpp"
#include "lang.hpp"
#include <algorithm>

using namespace geode::prelude;

namespace megadav {

namespace {
double baseInterval = 0.0;
bool fpsApplied = false;
}

State& state() {
    static State instance;
    return instance;
}

void loadState() {
    auto* mod = Mod::get();
    auto& s = state();
    s.noclip = mod->getSavedValue<bool>("noclip", false);
    s.noclipP1 = mod->getSavedValue<bool>("noclip-p1", true);
    s.noclipP2 = mod->getSavedValue<bool>("noclip-p2", true);
    s.safeMode = mod->getSavedValue<bool>("safe-mode", true);
    s.autoSafe = mod->getSavedValue<bool>("auto-safe", true);
    s.speedOn = mod->getSavedValue<bool>("speed-on", false);
    s.speed = static_cast<float>(mod->getSavedValue<double>("speed", 1.0));
    s.fpsOn = mod->getSavedValue<bool>("fps-on", false);
    s.fps = mod->getSavedValue<int>("fps", 60);
    s.spam = mod->getSavedValue<bool>("spam", false);
    s.spamCps = mod->getSavedValue<int>("spam-cps", 20);
    s.spamHold = mod->getSavedValue<int>("spam-hold", 50);
    s.click = mod->getSavedValue<bool>("click", false);
    s.clickTicks = mod->getSavedValue<int>("click-ticks", 2);
    s.english = mod->getSavedValue<bool>("english", true);
    s.tutorialDone = mod->getSavedValue<bool>("tutorial-done", false);
    s.speed = std::clamp(s.speed, 0.25f, 5.f);
    s.fps = std::clamp(s.fps, 30, 360);
    s.spamCps = std::clamp(s.spamCps, 2, 60);
    s.spamHold = std::clamp(s.spamHold, 10, 90);
    s.clickTicks = std::clamp(s.clickTicks, 1, 20);
}

void saveState() {
    auto* mod = Mod::get();
    auto const& s = state();
    mod->setSavedValue<bool>("noclip", s.noclip);
    mod->setSavedValue<bool>("noclip-p1", s.noclipP1);
    mod->setSavedValue<bool>("noclip-p2", s.noclipP2);
    mod->setSavedValue<bool>("safe-mode", s.safeMode);
    mod->setSavedValue<bool>("auto-safe", s.autoSafe);
    mod->setSavedValue<bool>("speed-on", s.speedOn);
    mod->setSavedValue<double>("speed", static_cast<double>(s.speed));
    mod->setSavedValue<bool>("fps-on", s.fpsOn);
    mod->setSavedValue<int>("fps", s.fps);
    mod->setSavedValue<bool>("spam", s.spam);
    mod->setSavedValue<int>("spam-cps", s.spamCps);
    mod->setSavedValue<int>("spam-hold", s.spamHold);
    mod->setSavedValue<bool>("click", s.click);
    mod->setSavedValue<int>("click-ticks", s.clickTicks);
    mod->setSavedValue<bool>("english", s.english);
    mod->setSavedValue<bool>("tutorial-done", s.tutorialDone);
}

bool savesBlocked() {
    auto const& s = state();
    if (s.safeMode) {
        return true;
    }
    if (!s.autoSafe) {
        return false;
    }
    return s.noclip || (s.speedOn && s.speed != 1.f) || s.spam || s.click;
}

void applySpeed(bool inLevel) {
    auto const& s = state();
    float const scale = (inLevel && s.speedOn) ? std::clamp(s.speed, 0.25f, 5.f) : 1.f;
    if (auto* director = CCDirector::get()) {
        if (auto* scheduler = director->getScheduler()) {
            scheduler->setTimeScale(scale);
        }
    }
}

void refreshFps() {
    auto* director = CCDirector::get();
    if (!director) {
        return;
    }
    auto const& s = state();
    if (s.fpsOn) {
        if (baseInterval <= 0.0) {
            baseInterval = director->getAnimationInterval();
        }
        director->setAnimationInterval(1.0 / static_cast<double>(std::clamp(s.fps, 30, 360)));
        fpsApplied = true;
    }
    else if (fpsApplied && baseInterval > 0.0) {
        director->setAnimationInterval(baseInterval);
        fpsApplied = false;
    }
}

void refreshBadge() {
    auto* play = PlayLayer::get();
    if (!play) {
        return;
    }
    auto* badge = typeinfo_cast<CCLabelBMFont*>(play->getChildByID("megadav-badge"));
    if (!badge) {
        return;
    }
    badge->setString(tr(Text::Badge));
    badge->setVisible(savesBlocked());
}

}

$execute {
    megadav::loadState();
}
