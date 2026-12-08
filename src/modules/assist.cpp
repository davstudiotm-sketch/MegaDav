#include "assist.hpp"
#include "core/state.hpp"
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace megadav {

namespace {

constexpr double PHYSICS_RATE = 240.0;

struct Slot {
    bool userHeld = false;
    bool pressed = false;
    bool capped = false;
    int pressTick = 0;
    int releaseAt = 0;
    double nextAt = 0.0;
};

Slot slots[2];
int tickCount = 0;
bool injecting = false;

double periodOf(int cps) {
    return PHYSICS_RATE / static_cast<double>(std::clamp(cps, 2, 60));
}

int holdOf(double period, int percent) {
    int const span = std::max(2, static_cast<int>(period));
    int const wanted = static_cast<int>(std::lround(period * std::clamp(percent, 10, 90) / 100.0));
    return std::clamp(wanted, 1, span - 1);
}

void inject(GJBaseGameLayer* layer, bool down, int index) {
    injecting = true;
    layer->handleButton(down, 1, index == 0);
    injecting = false;
}

}

void assistReset() {
    slots[0] = Slot{};
    slots[1] = Slot{};
}

bool assistIntercept(GJBaseGameLayer* layer, bool down, int button, bool first) {
    if (injecting || button != 1) {
        return false;
    }
    auto* play = PlayLayer::get();
    if (!play || static_cast<GJBaseGameLayer*>(play) != layer) {
        return false;
    }
    auto const& s = state();
    auto& slot = slots[first ? 0 : 1];
    if (down) {
        double const period = periodOf(s.spamCps);
        slot.userHeld = true;
        slot.pressed = true;
        slot.capped = false;
        slot.pressTick = tickCount;
        slot.releaseAt = tickCount + holdOf(period, s.spamHold);
        slot.nextAt = static_cast<double>(tickCount) + period;
        return false;
    }
    bool const swallow = !slot.pressed;
    slot.userHeld = false;
    slot.pressed = false;
    slot.capped = false;
    return swallow;
}

void assistTick(PlayLayer* layer) {
    ++tickCount;
    auto const& s = state();
    if (!s.spam && !s.click) {
        return;
    }
    auto* base = static_cast<GJBaseGameLayer*>(layer);
    for (int index = 0; index < 2; ++index) {
        auto& slot = slots[index];
        if (!slot.userHeld) {
            continue;
        }
        if (s.spam) {
            double const period = periodOf(s.spamCps);
            if (slot.pressed && tickCount >= slot.releaseAt) {
                slot.pressed = false;
                inject(base, false, index);
            }
            else if (!slot.pressed && static_cast<double>(tickCount) >= slot.nextAt) {
                slot.pressed = true;
                slot.releaseAt = tickCount + holdOf(period, s.spamHold);
                slot.nextAt += period;
                if (slot.nextAt <= static_cast<double>(tickCount)) {
                    slot.nextAt = static_cast<double>(tickCount) + period;
                }
                inject(base, true, index);
            }
        }
        else if (slot.pressed && !slot.capped && tickCount - slot.pressTick >= std::clamp(s.clickTicks, 1, 20)) {
            slot.capped = true;
            slot.pressed = false;
            inject(base, false, index);
        }
    }
}

}
