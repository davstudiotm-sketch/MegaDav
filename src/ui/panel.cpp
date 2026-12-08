#include "panel.hpp"
#include "core/state.hpp"
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace megadav {

namespace {

constexpr ccColor3B ACCENT = { 0, 229, 255 };
constexpr ccColor3B TAB_ON = { 0, 200, 230 };
constexpr ccColor3B TAB_OFF = { 28, 34, 70 };
constexpr ccColor3B CARD_OFF = { 32, 38, 76 };
constexpr ccColor3B CARD_ON = { 12, 140, 150 };
constexpr ccColor3B CARD_STEP = { 26, 31, 62 };
constexpr ccColor3B PANEL = { 12, 16, 36 };
constexpr ccColor3B INK = { 255, 255, 255 };
constexpr ccColor3B DIM = { 150, 160, 210 };
constexpr ccColor3B DARK = { 8, 12, 30 };
constexpr ccColor3B DANGER = { 190, 50, 80 };
constexpr ccColor3B KNOB_OFF = { 70, 78, 130 };

constexpr float PANEL_HEIGHT = 276.f;
constexpr float ROW_HEIGHT = 48.f;
constexpr float ROW_STRIDE = 56.f;

}

MegaPanel* MegaPanel::open() {
    auto* scene = CCDirector::get()->getRunningScene();
    if (!scene) {
        return nullptr;
    }
    if (auto* existing = scene->getChildByID("megadav-panel")) {
        return static_cast<MegaPanel*>(existing);
    }
    auto* panel = new MegaPanel();
    if (panel && panel->init()) {
        panel->autorelease();
        panel->setID("megadav-panel");
        scene->addChild(panel, 99999);
        return panel;
    }
    delete panel;
    return nullptr;
}

bool MegaPanel::init() {
    if (!CCLayerColor::initWithColor(ccc4(0, 0, 0, 0))) {
        return false;
    }
    this->setTouchEnabled(true);
    this->setKeypadEnabled(true);

    auto const win = CCDirector::get()->getWinSize();
    m_w = std::min(win.width - 20.f, 470.f);
    m_h = PANEL_HEIGHT;

    m_card = CCNode::create();
    m_card->setContentSize(CCSize(m_w, m_h));
    m_card->setAnchorPoint(CCPoint(.5f, .5f));
    m_card->ignoreAnchorPointForPosition(false);
    m_card->setPosition(CCPoint(win.width * .5f, win.height * .5f));
    this->addChild(m_card);

    plate(m_card, -3.f, -3.f, m_w + 6.f, m_h + 6.f, ACCENT, 255);
    plate(m_card, 0.f, 0.f, m_w, m_h, PANEL, 255);

    m_step = state().tutorialDone ? -1 : 0;
    m_tab = m_step >= 0 ? tutorialTab(m_step) : 0;
    build();

    m_card->setScale(.9f);
    m_card->runAction(CCEaseBackOut::create(CCScaleTo::create(.2f, 1.f)));
    this->runAction(CCFadeTo::create(.15f, 170));
    return true;
}

void MegaPanel::registerWithTouchDispatcher() {
    CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -1200, true);
}

int MegaPanel::hitAt(CCTouch* touch) const {
    auto const point = m_card->convertToNodeSpace(touch->getLocation());
    for (int index = static_cast<int>(m_hits.size()) - 1; index >= 0; --index) {
        if (m_hits[index].rect.containsPoint(point)) {
            return index;
        }
    }
    return -1;
}

bool MegaPanel::ccTouchBegan(CCTouch* touch, CCEvent*) {
    m_pressed = hitAt(touch);
    return true;
}

void MegaPanel::ccTouchEnded(CCTouch* touch, CCEvent*) {
    int const index = hitAt(touch);
    if (index >= 0 && index == m_pressed) {
        auto act = m_hits[index].act;
        m_pressed = -1;
        act();
        return;
    }
    if (index < 0 && m_pressed < 0 && m_step < 0) {
        auto const point = m_card->convertToNodeSpace(touch->getLocation());
        if (!CCRect(0.f, 0.f, m_w, m_h).containsPoint(point)) {
            close();
            return;
        }
    }
    m_pressed = -1;
}

void MegaPanel::ccTouchCancelled(CCTouch*, CCEvent*) {
    m_pressed = -1;
}

void MegaPanel::keyBackClicked() {
    close();
}

void MegaPanel::close() {
    this->removeFromParentAndCleanup(true);
}

void MegaPanel::addHit(CCRect rect, std::function<void()> act) {
    m_hits.push_back(Hit{ rect, std::move(act) });
}

float MegaPanel::colW() const {
    return (m_w - 24.f - 8.f) * .5f;
}

float MegaPanel::colX(int col) const {
    return 12.f + static_cast<float>(col) * (colW() + 8.f);
}

float MegaPanel::rowY(int row) const {
    return m_h - 88.f - ROW_HEIGHT - static_cast<float>(row) * ROW_STRIDE;
}

extension::CCScale9Sprite* MegaPanel::plate(CCNode* parent, float x, float y, float w, float h, ccColor3B color, unsigned char opacity) {
    auto* sprite = extension::CCScale9Sprite::create("square02b_001.png", CCRect(0.f, 0.f, 80.f, 80.f));
    sprite->setContentSize(CCSize(w, h));
    sprite->setAnchorPoint(CCPoint(0.f, 0.f));
    sprite->setPosition(CCPoint(x, y));
    sprite->setColor(color);
    sprite->setOpacity(opacity);
    parent->addChild(sprite, 1);
    return sprite;
}

CCLabelBMFont* MegaPanel::text(char const* value, float x, float y, float scale, ccColor3B color, CCPoint anchor) {
    auto* label = CCLabelBMFont::create(value, "bigFont.fnt");
    label->setScale(scale);
    label->setColor(color);
    label->setAnchorPoint(anchor);
    label->setPosition(CCPoint(x, y));
    m_content->addChild(label, 2);
    return label;
}

void MegaPanel::build() {
    if (m_content) {
        m_content->removeFromParentAndCleanup(true);
    }
    m_hits.clear();
    m_content = CCNode::create();
    m_card->addChild(m_content, 5);

    drawHeader();
    drawTabs();
    if (m_step >= 0) {
        drawTutorial();
    }
    else {
        drawBody();
    }
}

void MegaPanel::commit() {
    saveState();
    applySpeed(PlayLayer::get() != nullptr);
    refreshFps();
    refreshBadge();
    build();
}

void MegaPanel::drawHeader() {
    auto* title = text(tr(Text::Title), 16.f, m_h - 24.f, .62f, ACCENT, CCPoint(0.f, .5f));
    float const after = 16.f + title->getScaledContentSize().width + 10.f;
    text(tr(Text::Credits), after, m_h - 25.f, .26f, DIM, CCPoint(0.f, .5f));

    plate(m_content, m_w - 44.f, m_h - 38.f, 30.f, 28.f, DANGER);
    text("X", m_w - 29.f, m_h - 24.f, .5f, INK, CCPoint(.5f, .5f));
    addHit(CCRect(m_w - 52.f, m_h - 46.f, 46.f, 44.f), [this] { close(); });
}

void MegaPanel::drawTabs() {
    Text const labels[4] = { Text::TabHacks, Text::TabAssist, Text::TabSpeed, Text::TabConfig };
    float const gap = 6.f;
    float const width = (m_w - 24.f - gap * 3.f) / 4.f;
    for (int index = 0; index < 4; ++index) {
        float const x = 12.f + static_cast<float>(index) * (width + gap);
        bool const selected = index == m_tab;
        plate(m_content, x, m_h - 78.f, width, 30.f, selected ? TAB_ON : TAB_OFF);
        text(tr(labels[index]), x + width * .5f, m_h - 63.f, .34f, selected ? DARK : DIM, CCPoint(.5f, .5f));
        if (m_step < 0) {
            addHit(CCRect(x, m_h - 82.f, width, 38.f), [this, index] {
                m_tab = index;
                build();
            });
        }
    }
}

void MegaPanel::toggleCard(int col, int row, Text label, bool on, std::function<void()> act) {
    float const x = colX(col);
    float const y = rowY(row);
    float const w = colW();
    plate(m_content, x, y, w, ROW_HEIGHT, on ? CARD_ON : CARD_OFF);
    text(tr(label), x + 12.f, y + ROW_HEIGHT * .5f + 7.f, .4f, INK, CCPoint(0.f, .5f));
    text(on ? tr(Text::On) : tr(Text::Off), x + 12.f, y + ROW_HEIGHT * .5f - 10.f, .28f, on ? INK : DIM, CCPoint(0.f, .5f));
    float const pillX = x + w - 46.f;
    float const pillY = y + ROW_HEIGHT * .5f - 9.f;
    plate(m_content, pillX, pillY, 34.f, 18.f, on ? INK : KNOB_OFF);
    plate(m_content, on ? pillX + 19.f : pillX + 3.f, pillY + 3.f, 12.f, 12.f, on ? CARD_ON : DIM);
    addHit(CCRect(x, y, w, ROW_HEIGHT), std::move(act));
}

void MegaPanel::stepperCard(int col, int row, Text label, std::string value, std::function<void(int)> change) {
    float const x = colX(col);
    float const y = rowY(row);
    float const w = colW();
    plate(m_content, x, y, w, ROW_HEIGHT, CARD_STEP);
    text(tr(label), x + w * .5f, y + ROW_HEIGHT - 10.f, .28f, DIM, CCPoint(.5f, .5f));
    plate(m_content, x + 8.f, y + 6.f, 38.f, 26.f, TAB_OFF);
    plate(m_content, x + w - 46.f, y + 6.f, 38.f, 26.f, TAB_OFF);
    text("-", x + 27.f, y + 19.f, .6f, ACCENT, CCPoint(.5f, .5f));
    text("+", x + w - 27.f, y + 19.f, .6f, ACCENT, CCPoint(.5f, .5f));
    text(value.c_str(), x + w * .5f, y + 19.f, .45f, INK, CCPoint(.5f, .5f));
    addHit(CCRect(x, y, 56.f, ROW_HEIGHT), [change] { change(-1); });
    addHit(CCRect(x + w - 56.f, y, 56.f, ROW_HEIGHT), [change] { change(1); });
}

void MegaPanel::buttonCard(int col, int row, char const* label, char const* sub, std::function<void()> act) {
    float const x = colX(col);
    float const y = rowY(row);
    float const w = colW();
    plate(m_content, x, y, w, ROW_HEIGHT, CARD_OFF);
    bool const hasSub = sub && sub[0] != '\0';
    text(label, x + 12.f, y + ROW_HEIGHT * .5f + (hasSub ? 7.f : 0.f), .4f, INK, CCPoint(0.f, .5f));
    if (hasSub) {
        text(sub, x + 12.f, y + ROW_HEIGHT * .5f - 10.f, .3f, ACCENT, CCPoint(0.f, .5f));
    }
    text(">", x + w - 18.f, y + ROW_HEIGHT * .5f, .5f, ACCENT, CCPoint(.5f, .5f));
    addHit(CCRect(x, y, w, ROW_HEIGHT), std::move(act));
}

void MegaPanel::drawBody() {
    auto const& s = state();
    if (m_tab == 0) {
        toggleCard(0, 0, Text::NoClip, s.noclip, [this] {
            auto& v = state();
            v.noclip = !v.noclip;
            commit();
        });
        toggleCard(1, 0, Text::SafeMode, s.safeMode, [this] {
            auto& v = state();
            v.safeMode = !v.safeMode;
            commit();
        });
        toggleCard(0, 1, Text::Player1, s.noclipP1, [this] {
            auto& v = state();
            v.noclipP1 = !v.noclipP1;
            commit();
        });
        toggleCard(1, 1, Text::Player2, s.noclipP2, [this] {
            auto& v = state();
            v.noclipP2 = !v.noclipP2;
            commit();
        });
        toggleCard(0, 2, Text::AutoSafe, s.autoSafe, [this] {
            auto& v = state();
            v.autoSafe = !v.autoSafe;
            commit();
        });
    }
    else if (m_tab == 1) {
        toggleCard(0, 0, Text::Spam, s.spam, [this] {
            auto& v = state();
            v.spam = !v.spam;
            commit();
        });
        stepperCard(1, 0, Text::SpamCps, fmt::format("{}", s.spamCps), [this](int dir) {
            auto& v = state();
            v.spamCps = std::clamp(v.spamCps + dir * 2, 2, 60);
            commit();
        });
        stepperCard(1, 1, Text::SpamHold, fmt::format("{}%", s.spamHold), [this](int dir) {
            auto& v = state();
            v.spamHold = std::clamp(v.spamHold + dir * 10, 10, 90);
            commit();
        });
        toggleCard(0, 2, Text::Click, s.click, [this] {
            auto& v = state();
            v.click = !v.click;
            commit();
        });
        stepperCard(1, 2, Text::ClickTicks, fmt::format("{}", s.clickTicks), [this](int dir) {
            auto& v = state();
            v.clickTicks = std::clamp(v.clickTicks + dir, 1, 20);
            commit();
        });
    }
    else if (m_tab == 2) {
        toggleCard(0, 0, Text::Speed, s.speedOn, [this] {
            auto& v = state();
            v.speedOn = !v.speedOn;
            commit();
        });
        stepperCard(1, 0, Text::Speed, fmt::format("x{:.2f}", s.speed), [this](int dir) {
            auto& v = state();
            v.speed = std::clamp(v.speed + static_cast<float>(dir) * .25f, .25f, 5.f);
            commit();
        });
        toggleCard(0, 1, Text::Fps, s.fpsOn, [this] {
            auto& v = state();
            v.fpsOn = !v.fpsOn;
            commit();
        });
        stepperCard(1, 1, Text::Fps, fmt::format("{}", s.fps), [this](int dir) {
            auto& v = state();
            v.fps = std::clamp(v.fps + dir * 30, 30, 360);
            commit();
        });
    }
    else {
        buttonCard(0, 0, tr(Text::Language), tr(Text::LanguageName), [this] {
            auto& v = state();
            v.english = !v.english;
            commit();
        });
        buttonCard(1, 0, tr(Text::Tutorial), "", [this] {
            gotoStep(0);
        });
    }
    text(tr(Text::Hint), m_w * .5f, 13.f, .24f, DIM, CCPoint(.5f, .5f));
}

void MegaPanel::gotoStep(int step) {
    m_step = step;
    m_tab = tutorialTab(step);
    build();
}

void MegaPanel::finishTutorial() {
    m_step = -1;
    m_tab = 0;
    state().tutorialDone = true;
    saveState();
    build();
}

void MegaPanel::drawTutorial() {
    float const x = 12.f;
    float const y = 28.f;
    float const w = m_w - 24.f;
    float const h = m_h - 116.f;

    plate(m_content, x - 2.f, y - 2.f, w + 4.f, h + 4.f, ACCENT);
    plate(m_content, x, y, w, h, PANEL);

    text(tutorialTitle(m_step), x + 16.f, y + h - 24.f, .55f, ACCENT, CCPoint(0.f, .5f));
    text(tutorialBody(m_step), x + 16.f, y + h - 46.f, .33f, INK, CCPoint(0.f, 1.f));

    text(tr(Text::Skip), x + w - 16.f, y + h - 22.f, .3f, DIM, CCPoint(1.f, .5f));
    addHit(CCRect(x + w - 84.f, y + h - 38.f, 76.f, 32.f), [this] { finishTutorial(); });

    for (int index = 0; index < TUTORIAL_STEPS; ++index) {
        float const dotX = x + w * .5f + static_cast<float>(index - 2) * 16.f - 4.f;
        plate(m_content, dotX, y + 20.f, 8.f, 8.f, index == m_step ? ACCENT : TAB_OFF);
    }

    bool const last = m_step >= TUTORIAL_STEPS - 1;
    plate(m_content, x + w - 106.f, y + 10.f, 94.f, 28.f, TAB_ON);
    text(last ? tr(Text::Done) : tr(Text::Next), x + w - 59.f, y + 24.f, .38f, DARK, CCPoint(.5f, .5f));
    addHit(CCRect(x + w - 110.f, y + 6.f, 102.f, 36.f), [this, last] {
        if (last) {
            finishTutorial();
        }
        else {
            gotoStep(m_step + 1);
        }
    });

    if (m_step > 0) {
        plate(m_content, x + 12.f, y + 10.f, 94.f, 28.f, TAB_OFF);
        text(tr(Text::Back), x + 59.f, y + 24.f, .38f, INK, CCPoint(.5f, .5f));
        addHit(CCRect(x + 8.f, y + 6.f, 102.f, 36.f), [this] { gotoStep(m_step - 1); });
    }
}

}
