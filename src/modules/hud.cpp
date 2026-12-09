#include "hud.hpp"
#include "assist.hpp"
#include "core/lang.hpp"
#include "core/state.hpp"
#include <chrono>
#include <deque>
#include <string>

using namespace geode::prelude;

namespace megadav {

namespace {

std::deque<double> stamps;
int clicks = 0;
int blocked = 0;
double lastBlock = -1e9;

double clockNow() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void trim(double now) {
    while (!stamps.empty() && now - stamps.front() > 1.0) {
        stamps.pop_front();
    }
}

}

void hudInit(PlayLayer* layer) {
    auto const win = CCDirector::get()->getWinSize();
    auto* label = CCLabelBMFont::create("", "bigFont.fnt", 320.f, kCCTextAlignmentLeft);
    label->setID("megadav-hud");
    label->setScale(.3f);
    label->setAnchorPoint(CCPoint(0.f, 1.f));
    label->setPosition(CCPoint(6.f, win.height - 20.f));
    label->setColor(ccc3(255, 255, 255));
    label->setOpacity(190);
    layer->addChild(label, 1000);
}

void hudReset() {
    stamps.clear();
    clicks = 0;
    blocked = 0;
    lastBlock = -1e9;
}

void hudClick(double now) {
    stamps.push_back(now);
    ++clicks;
    trim(now);
}

void hudBlocked(double now) {
    if (now - lastBlock > .25) {
        ++blocked;
    }
    lastBlock = now;
}

double hudCps(double now) {
    trim(now);
    return static_cast<double>(stamps.size());
}

void hudUpdate(PlayLayer* layer, int tick) {
    if (tick % 12 != 0) {
        return;
    }
    auto* label = typeinfo_cast<CCLabelBMFont*>(layer->getChildByID("megadav-hud"));
    if (!label) {
        return;
    }
    auto const& s = state();
    std::string text;
    bool const english = s.english;
    if (s.cpsHud) {
        text += fmt::format("CPS {:.0f}\n", hudCps(clockNow()));
    }
    if (s.clicksHud) {
        text += fmt::format("{} {}\n", english ? "Clicks" : "Clics", clicks);
    }
    if (s.deathsHud && s.noclip) {
        text += fmt::format("{} {}\n", tr(Text::DeathsHud), blocked);
    }
    if (s.timerHud) {
        text += fmt::format("{:.1f}s\n", static_cast<double>(assistAttemptTicks()) / static_cast<double>(effectiveTps()));
    }
    if (s.statusHud) {
        text += assistStatus();
    }
    label->setString(text.c_str());
}

}
