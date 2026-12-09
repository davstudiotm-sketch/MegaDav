#include "state.hpp"
#include "lang.hpp"
#include "theme.hpp"
#include "config.hpp"
#include "modules/spam_core.hpp"
#include <algorithm>
#include <string>

using namespace geode::prelude;

namespace megadav {

namespace {

constexpr char const* MODE_KEYS[SPAM_MODES] = { "cube", "ship", "ball", "ufo", "wave", "robot", "spider", "swing" };

struct Reader {
    template <class T>
    void operator()(char const* key, T& value) const {
        value = Mod::get()->getSavedValue<T>(key, value);
    }

    void operator()(char const* key, float& value) const {
        value = static_cast<float>(Mod::get()->getSavedValue<double>(key, static_cast<double>(value)));
    }
};

struct Writer {
    template <class T>
    void operator()(char const* key, T& value) const {
        Mod::get()->setSavedValue<T>(key, value);
    }

    void operator()(char const* key, float& value) const {
        Mod::get()->setSavedValue<double>(key, static_cast<double>(value));
    }
};

template <class F>
void visit(State& s, F&& f) {
    f("noclip", s.noclip);
    f("noclip-p1", s.noclipP1);
    f("noclip-p2", s.noclipP2);
    f("noclip-practice", s.noclipPractice);
    f("safe-mode", s.safeMode);
    f("auto-safe", s.autoSafe);
    f("show-badge", s.showBadge);
    f("jump-hack", s.jumpHack);
    f("no-particles", s.noParticles);
    f("no-trail", s.noTrail);
    f("hide-ui", s.hideUi);
    f("speed-on", s.speedOn);
    f("speed", s.speed);
    f("tps-on", s.tpsOn);
    f("tps", s.tps);
    f("extrapolate", s.extrapolate);
    f("extrap-strength", s.extrapStrength);
    f("extrap-camera", s.extrapCamera);
    f("spam", s.spam);
    f("spam-trigger", s.spamTrigger);
    f("spam-trigger-cps", s.spamTriggerCps);
    f("spam-hold", s.spamHold);
    f("spam-match", s.spamMatch);
    f("spam-quick", s.spamQuick);
    f("spam-straight", s.spamStraight);
    f("spam-ufo-straight", s.spamUfoStraight);
    f("spam-path", s.spamPath);
    f("spam-angle", s.spamAngle);
    for (int i = 0; i < SPAM_MODES; ++i) {
        std::string const key = std::string("spam-cps-") + MODE_KEYS[i];
        f(key.c_str(), s.spamCps[i]);
    }
    f("click", s.click);
    f("click-ticks", s.clickAll);
    f("click-wave", s.clickWave);
    f("click-ship", s.clickShip);
    f("click-scope", s.clickScope);
    f("hud-status", s.statusHud);
    f("hud-cps", s.cpsHud);
    f("hud-clicks", s.clicksHud);
    f("hud-deaths", s.deathsHud);
    f("hud-timer", s.timerHud);
    f("glass", s.glass);
    f("glass-opacity", s.glassOpacity);
    f("glass-shine", s.glassShine);
    f("dim", s.dim);
    f("theme", s.theme);
    f("accent", s.accent);
    f("panel", s.panel);
    f("ink", s.ink);
    f("ui-scale", s.uiScale);
    f("launcher", s.launcher);
    f("launcher-size", s.launcherSize);
    f("launcher-opacity", s.launcherOpacity);
    f("launcher-pause", s.launcherPause);
    f("card-style", s.cardStyle);
    f("border-width", s.borderWidth);
    f("font-style", s.fontStyle);
    f("text-scale", s.textScale);
    f("columns", s.columns);
    f("panel-width", s.panelWidth);
    f("animations", s.animations);
    for (int i = 0; i < THEME_SLOTS; ++i) {
        std::string const index = std::to_string(i);
        std::string const a = "slot-accent-" + index;
        std::string const p = "slot-panel-" + index;
        std::string const k = "slot-ink-" + index;
        f(a.c_str(), s.slotAccent[i]);
        f(p.c_str(), s.slotPanel[i]);
        f(k.c_str(), s.slotInk[i]);
    }
    f("english", s.english);
    f("tutorial-done", s.tutorialDone);
}

void sanitize(State& s) {
    s.speed = std::clamp(s.speed, 0.25f, 5.f);
    s.spamTrigger = std::clamp(s.spamTrigger, 0, 1);
    s.spamTriggerCps = std::clamp(s.spamTriggerCps, 3, 30);
    s.spamHold = std::clamp(s.spamHold, 10, 90);
    s.spamPath = std::clamp(s.spamPath, -1, 1);
    s.spamAngle = std::clamp(s.spamAngle, 5, 35);
    for (int& cps : s.spamCps) {
        cps = cps <= 0 ? 0 : std::clamp(cps, 2, 60);
    }
    s.clickAll = std::clamp(s.clickAll, 1, 80);
    s.clickWave = std::clamp(s.clickWave, 1, 80);
    s.clickShip = std::clamp(s.clickShip, 1, 80);
    s.clickScope = std::clamp(s.clickScope, 0, 2);
    s.glassOpacity = std::clamp(s.glassOpacity, 20, 100);
    s.dim = std::clamp(s.dim, 0, 90);
    s.theme = std::clamp(s.theme, -1, PRESET_COUNT - 1);
    s.tps = std::clamp(s.tps, TPS_MIN, TPS_MAX);
    s.extrapStrength = std::clamp(s.extrapStrength, 10, 100);
    s.cardStyle = std::clamp(s.cardStyle, 0, 2);
    s.borderWidth = std::clamp(s.borderWidth, 0, 6);
    s.fontStyle = std::clamp(s.fontStyle, 0, 1);
    s.textScale = std::clamp(s.textScale, 80, 130);
    s.columns = std::clamp(s.columns, 2, 3);
    s.panelWidth = std::clamp(s.panelWidth, 70, 100);
    s.launcherSize = std::clamp(s.launcherSize, 60, 150);
    s.launcherOpacity = std::clamp(s.launcherOpacity, 30, 100);
    for (int i = 0; i < THEME_SLOTS; ++i) {
        s.slotAccent[i] = s.slotAccent[i] < 0 ? -1 : (s.slotAccent[i] & 0xFFFFFF);
        s.slotPanel[i] = s.slotPanel[i] < 0 ? -1 : (s.slotPanel[i] & 0xFFFFFF);
        s.slotInk[i] = s.slotInk[i] < 0 ? -1 : (s.slotInk[i] & 0xFFFFFF);
    }
    s.accent &= 0xFFFFFF;
    s.panel &= 0xFFFFFF;
    s.ink &= 0xFFFFFF;
    s.uiScale = std::clamp(s.uiScale, 70, 120);
    s.launcher = std::clamp(s.launcher, 0, 2);
}

double baseInterval = 0.0;

}

State& state() {
    static State instance;
    return instance;
}

void loadState() {
    auto& s = state();
    visit(s, Reader{});
    sanitize(s);
    applyTickRate();
}

void saveState() {
    auto& s = state();
    sanitize(s);
    visit(s, Writer{});
}

void resetState() {
    bool const english = state().english;
    State const old = state();
    state() = State{};
    state().english = english;
    for (int i = 0; i < THEME_SLOTS; ++i) {
        state().slotAccent[i] = old.slotAccent[i];
        state().slotPanel[i] = old.slotPanel[i];
        state().slotInk[i] = old.slotInk[i];
    }
    state().tutorialDone = true;
    saveState();
}

bool savesBlocked() {
    auto const& s = state();
    if (s.safeMode) {
        return true;
    }
    if (!s.autoSafe) {
        return false;
    }
    return s.noclip || s.jumpHack || (s.speedOn && s.speed != 1.f) || tpsActive() || s.spam || s.click;
}

bool tpsActive() {
#if MEGADAV_TPS
    auto const& s = state();
    return s.tpsOn && s.tps != TPS_NATIVE;
#else
    return false;
#endif
}

int effectiveTps() {
    return tpsActive() ? state().tps : TPS_NATIVE;
}

void applyTickRate() {
    spam::tickRate = static_cast<double>(effectiveTps());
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
    badge->setColor(unpackColor(state().accent));
    badge->setVisible(state().showBadge && savesBlocked());
}

void applyLive() {
    applyTickRate();
    applySpeed(PlayLayer::get() != nullptr);
    refreshBadge();
    if (auto* play = PlayLayer::get()) {
        if (play->m_uiLayer) {
            play->m_uiLayer->setVisible(!state().hideUi);
        }
    }
}

}

$execute {
    megadav::loadState();
}
