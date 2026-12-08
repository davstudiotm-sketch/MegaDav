#include "assist.hpp"
#include "hud.hpp"
#include "spam_core.hpp"
#include "core/state.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

using namespace geode::prelude;

namespace megadav {

char const* const CLICK_PRESET_NAMES[8] = { "tight", "quick", "steady", "flow", "deep", "wide", "max", "ultra" };
int const CLICK_PRESET_ALL[8] = { 2, 4, 8, 16, 24, 32, 40, 80 };
int const CLICK_PRESET_WAVE[8] = { 2, 4, 8, 8, 12, 16, 20, 40 };

namespace {

enum Mode { Cube, Ship, Ball, Ufo, Wave, Robot, Spider, Swing };

struct Slot {
    spam::Meter meter;
    spam::Pulse pulse;
    spam::Hover hover;
    spam::Slope slope;
    bool active = false;
    bool down = false;
    bool userHeld = false;
    bool pressed = false;
    bool capped = false;
    int pressTick = 0;
    int lastMode = -1;
    double cps = 0.0;
    double stoppedAt = -1e9;
};

Slot slots[2];
int tickCount = 0;
int attemptTicks = 0;
bool sending = false;

double clockNow() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

Mode modeOf(PlayerObject* player) {
    if (player->m_isShip) return Ship;
    if (player->m_isBall) return Ball;
    if (player->m_isBird) return Ufo;
    if (player->m_isDart) return Wave;
    if (player->m_isRobot) return Robot;
    if (player->m_isSpider) return Spider;
    if (player->m_isSwing) return Swing;
    return Cube;
}

bool flying(Mode mode) {
    return mode == Ship || mode == Wave || mode == Ufo || mode == Swing;
}

PlayerObject* playerOf(PlayLayer* layer, int index) {
    return index == 0 ? layer->m_player1 : layer->m_player2;
}

void send(GJBaseGameLayer* layer, Slot& slot, bool down, bool first) {
    slot.down = down;
    sending = true;
    layer->handleButton(down, 1, first);
    sending = false;
}

double cpsFor(Slot const& slot, Mode mode) {
    auto const& s = state();
    double const set = static_cast<double>(s.spamCps[mode]);
    if (s.spamMatch && s.spamTrigger == 1) {
        double const mine = slot.meter.rate(5);
        if (mine > 0.0) {
            return std::clamp(mine, 2.0, 60.0);
        }
    }
    return set;
}

int spamStep(Slot& slot, PlayerObject* player, unsigned tick) {
    auto const& s = state();
    Mode const mode = modeOf(player);
    double const up = player->m_isUpsideDown ? -1.0 : 1.0;
    double const x = player->getPositionX();
    double const y = player->getPositionY();
    double const period = spam::TICK_RATE / slot.cps;
    double const fraction = s.spamHold / 100.0;
    if (mode == Wave && s.spamPath != 0) {
        slot.slope.observe(x, y);
        slot.pulse.sync(slot.down, tick);
        double const rise = s.spamPath * std::tan(s.spamAngle * 3.14159265358979323846 / 180.0);
        return slot.pulse.step(tick, slot.cps, slot.slope.hold(rise, up));
    }
    bool const level = s.spamStraight && flying(mode) && (mode != Ufo || s.spamUfoStraight);
    if (level) {
        slot.hover.held = slot.down;
        int const half = std::max(1, static_cast<int>(std::lround(period / 2.0)));
        int const gap = std::max(2, static_cast<int>(std::lround(period)));
        switch (mode) {
            case Ship: return slot.hover.hold(y, up, 10.0, half);
            case Wave: return slot.hover.hold(y, up, 1.0, half);
            case Ufo: return slot.hover.tap(y, up, 12.0, gap);
            default: return slot.hover.swing(y, player->m_isUpsideDown, 1.5, std::max(2, gap / 2));
        }
    }
    slot.pulse.sync(slot.down, tick);
    return slot.pulse.step(tick, slot.cps, fraction);
}

void spamStop(GJBaseGameLayer* layer, Slot& slot, bool first) {
    if (!slot.active) {
        return;
    }
    slot.active = false;
    slot.stoppedAt = clockNow();
    if (slot.down != slot.userHeld) {
        send(layer, slot, slot.userHeld, first);
    }
    slot.pulse.held = false;
}

bool spamPress(GJBaseGameLayer* layer, PlayLayer* play, Slot& slot, int index, bool down, bool first) {
    auto const& s = state();
    double const now = clockNow();
    slot.userHeld = down;
    if (!down) {
        slot.meter.release(now);
        if (slot.active && s.spamTrigger == 0) {
            spamStop(layer, slot, first);
            return true;
        }
        return slot.active;
    }
    slot.meter.press(now);
    if (slot.active) {
        return true;
    }
    auto* player = playerOf(play, index);
    if (!player) {
        return false;
    }
    Mode const mode = modeOf(player);
    if (s.spamCps[mode] <= 0) {
        return false;
    }
    if (s.spamTrigger == 1) {
        int const needed = (s.spamQuick || now - slot.stoppedAt < .4) ? 2 : 3;
        if (!slot.meter.fast(s.spamTriggerCps, needed)) {
            return false;
        }
    }
    auto const tick = static_cast<unsigned>(tickCount);
    slot.active = true;
    slot.cps = cpsFor(slot, mode);
    slot.lastMode = mode;
    slot.pulse.start(tick);
    slot.hover.start(player->getPositionY());
    slot.slope.start(player->getPositionX(), player->getPositionY());
    slot.pulse.step(tick, slot.cps, s.spamHold / 100.0);
    slot.hover.held = true;
    slot.hover.dwell = 0;
    send(layer, slot, true, first);
    return true;
}

void spamTick(PlayLayer* play, Slot& slot, int index) {
    auto const& s = state();
    bool const first = index == 0;
    auto* base = static_cast<GJBaseGameLayer*>(play);
    auto* player = playerOf(play, index);
    if (!player || !s.spam) {
        spamStop(base, slot, first);
        return;
    }
    Mode const mode = modeOf(player);
    if (s.spamCps[mode] <= 0) {
        spamStop(base, slot, first);
        return;
    }
    bool const keep = s.spamTrigger == 0 ? slot.userHeld : slot.meter.alive(clockNow(), s.spamTriggerCps);
    if (!keep) {
        spamStop(base, slot, first);
        return;
    }
    slot.cps = cpsFor(slot, mode);
    if (static_cast<int>(mode) != slot.lastMode) {
        slot.lastMode = mode;
        slot.hover.start(player->getPositionY());
    }
    int const action = spamStep(slot, player, static_cast<unsigned>(tickCount));
    if (action != 0) {
        send(base, slot, action > 0, first);
    }
}

int clickLimit(PlayerObject* player) {
    auto const& s = state();
    Mode const mode = modeOf(player);
    if (s.clickScope == 1 && mode != Wave) {
        return 0;
    }
    if (s.clickScope == 2 && mode == Wave) {
        return 0;
    }
    if (mode == Wave) {
        return s.clickWave;
    }
    if (mode == Ship || mode == Ufo || mode == Swing) {
        return s.clickShip;
    }
    return s.clickAll;
}

bool clickPress(Slot& slot, bool down) {
    if (down) {
        slot.userHeld = true;
        slot.pressed = true;
        slot.capped = false;
        slot.pressTick = tickCount;
        return false;
    }
    bool const swallow = !slot.pressed;
    slot.userHeld = false;
    slot.pressed = false;
    slot.capped = false;
    return swallow;
}

void clickTick(PlayLayer* play, Slot& slot, int index) {
    if (!slot.userHeld || !slot.pressed || slot.capped) {
        return;
    }
    auto* player = playerOf(play, index);
    if (!player) {
        return;
    }
    int const limit = clickLimit(player);
    if (limit > 0 && tickCount - slot.pressTick >= limit) {
        slot.capped = true;
        slot.pressed = false;
        send(static_cast<GJBaseGameLayer*>(play), slot, false, index == 0);
    }
}

}

void assistReset() {
    slots[0] = Slot{};
    slots[1] = Slot{};
    attemptTicks = 0;
}

int assistAttemptTicks() {
    return attemptTicks;
}

bool assistIntercept(GJBaseGameLayer* layer, bool down, int button, bool first) {
    if (sending || button != 1) {
        return false;
    }
    auto* play = PlayLayer::get();
    if (!play || static_cast<GJBaseGameLayer*>(play) != layer) {
        return false;
    }
    if (down) {
        hudClick(clockNow());
    }
    auto const& s = state();
    int const index = first ? 0 : 1;
    auto& slot = slots[index];
    if (s.spam) {
        return spamPress(layer, play, slot, index, down, first);
    }
    if (slot.active) {
        spamStop(layer, slot, first);
    }
    if (s.click) {
        return clickPress(slot, down);
    }
    slot.userHeld = down;
    return false;
}

void assistTick(PlayLayer* layer) {
    ++tickCount;
    ++attemptTicks;
    auto const& s = state();
    for (int index = 0; index < 2; ++index) {
        auto& slot = slots[index];
        if (s.spam) {
            if (slot.active) {
                spamTick(layer, slot, index);
            }
        }
        else {
            if (slot.active) {
                spamStop(static_cast<GJBaseGameLayer*>(layer), slot, index == 0);
            }
            if (s.click) {
                clickTick(layer, slot, index);
            }
        }
    }
    hudUpdate(layer, tickCount);
}

std::string assistStatus() {
    auto const& s = state();
    if (s.spam) {
        auto const& slot = slots[0];
        if (slot.active) {
            return fmt::format("SPAM {:.0f} cps", slot.cps);
        }
        return "SPAM ready";
    }
    if (s.click) {
        return fmt::format("CLICK {}t", s.clickAll);
    }
    return "";
}

int clickPresetIndex() {
    auto const& s = state();
    for (int i = 0; i < CLICK_PRESETS; ++i) {
        if (s.clickAll == CLICK_PRESET_ALL[i] && s.clickWave == CLICK_PRESET_WAVE[i] && s.clickShip == CLICK_PRESET_ALL[i]) {
            return i;
        }
    }
    return -1;
}

}
