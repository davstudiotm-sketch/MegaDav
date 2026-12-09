#include "panel.hpp"
#include "core/config.hpp"
#include "core/state.hpp"
#include "core/theme.hpp"
#include "modules/assist.hpp"
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace megadav {

namespace {

constexpr float PI = 3.14159265358979323846f;
constexpr float SPEED_PRESETS[] = { .5f, .75f, 1.f, 1.25f, 1.5f, 2.f, 3.f, 4.f };
constexpr int SPEED_PRESET_COUNT = 8;
constexpr int TPS_PRESETS[] = { 60, 120, 240, 360, 480, 720, 960 };
constexpr int TPS_PRESET_COUNT = 7;

PanelItem toggleItem(Text label, bool on, std::function<void()> act, int gear = -1) {
    PanelItem item;
    item.kind = PanelItem::Kind::Toggle;
    item.label = tr(label);
    item.on = on;
    item.act = std::move(act);
    item.gear = gear;
    return item;
}

PanelItem stepItem(Text label, std::string value, std::function<void(int)> change) {
    PanelItem item;
    item.kind = PanelItem::Kind::Stepper;
    item.label = tr(label);
    item.value = std::move(value);
    item.step = std::move(change);
    return item;
}

PanelItem buttonItem(Text label, std::string sub, std::function<void()> act, int gear = -1) {
    PanelItem item;
    item.kind = PanelItem::Kind::Button;
    item.label = tr(label);
    item.value = std::move(sub);
    item.act = std::move(act);
    item.gear = gear;
    return item;
}

PanelItem sliderItem(Text label, std::string value, float t, std::function<void(float)> drag) {
    PanelItem item;
    item.kind = PanelItem::Kind::Slider;
    item.label = tr(label);
    item.value = std::move(value);
    item.t = std::clamp(t, 0.f, 1.f);
    item.drag = std::move(drag);
    return item;
}

PanelItem lockedItem(Text label, Text sub) {
    PanelItem item;
    item.kind = PanelItem::Kind::Locked;
    item.label = tr(label);
    item.value = tr(sub);
    return item;
}

PanelItem rawLockedItem(std::string label, std::string sub) {
    PanelItem item;
    item.kind = PanelItem::Kind::Locked;
    item.label = std::move(label);
    item.value = std::move(sub);
    return item;
}

std::string pathName(int path) {
    return path > 0 ? tr(Text::PathUp) : (path < 0 ? tr(Text::PathDown) : tr(Text::PathFlat));
}

std::string scopeName(int scope) {
    return scope == 1 ? tr(Text::ScopeWave) : (scope == 2 ? tr(Text::ScopeOther) : tr(Text::ScopeAll));
}

PanelItem rawButtonItem(std::string label, std::string sub, std::function<void()> act, int swatch = -1, int gear = -1) {
    PanelItem item;
    item.kind = PanelItem::Kind::Button;
    item.label = std::move(label);
    item.value = std::move(sub);
    item.act = std::move(act);
    item.swatch = swatch;
    item.gear = gear;
    return item;
}

std::string cardStyleName(int style) {
    return style == 1 ? tr(Text::CardOutline) : (style == 2 ? tr(Text::CardFlat) : tr(Text::CardFilled));
}

std::string fontName(int style) {
    return style == 1 ? tr(Text::FontChat) : tr(Text::FontBig);
}

std::string launcherName(int style) {
    return style == 1 ? tr(Text::LaunchAccent) : (style == 2 ? tr(Text::LaunchGlass) : tr(Text::LaunchWhite));
}

void disc(CCNode* parent, float cx, float cy, float radius, ccColor3B color, unsigned char opacity = 255) {
    auto* node = CCDrawNode::create();
    ccColor4F const fill = { color.r / 255.f, color.g / 255.f, color.b / 255.f, opacity / 255.f };
    node->drawCircle(CCPoint(cx, cy), radius, fill, 0.f, fill, 24);
    parent->addChild(node, 3);
}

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

    m_card = CCNode::create();
    m_card->setAnchorPoint(CCPoint(.5f, .5f));
    m_card->ignoreAnchorPointForPosition(false);
    auto const win = CCDirector::get()->getWinSize();
    m_card->setPosition(CCPoint(win.width * .5f, win.height * .5f));
    this->addChild(m_card);

    m_step = state().tutorialDone ? -1 : 0;
    m_tab = m_step >= 0 ? tutorialTab(m_step) : 0;
    build();

    float const scale = static_cast<float>(state().uiScale) / 100.f;
    if (state().animations) {
        m_card->setScale(scale * .9f);
        m_card->runAction(CCEaseBackOut::create(CCScaleTo::create(.2f, scale)));
        this->runAction(CCFadeTo::create(.15f, pal().dimOp));
    }
    else {
        m_card->setScale(scale);
        this->setOpacity(pal().dimOp);
    }
    m_ready = true;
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

void MegaPanel::dragTo(CCTouch* touch) {
    if (m_drag < 0 || m_drag >= static_cast<int>(m_hits.size())) {
        return;
    }
    auto const point = m_card->convertToNodeSpace(touch->getLocation());
    auto const hit = m_hits[m_drag];
    if (!hit.drag) {
        return;
    }
    float const t = std::clamp((point.x - hit.trackX) / hit.trackW, 0.f, 1.f);
    hit.drag(t);
}

bool MegaPanel::ccTouchBegan(CCTouch* touch, CCEvent*) {
    clearPress();
    m_pressed = hitAt(touch);
    m_drag = -1;
    if (m_pressed >= 0 && m_hits[m_pressed].drag) {
        m_drag = m_pressed;
        dragTo(touch);
    }
    else if (m_pressed >= 0 && m_hits[m_pressed].act) {
        showPress(m_pressed);
    }
    return true;
}

void MegaPanel::ccTouchMoved(CCTouch* touch, CCEvent*) {
    if (m_drag >= 0) {
        dragTo(touch);
    }
}

void MegaPanel::ccTouchEnded(CCTouch* touch, CCEvent*) {
    clearPress();
    if (m_drag >= 0) {
        m_drag = -1;
        m_pressed = -1;
        return;
    }
    int const index = hitAt(touch);
    if (index >= 0 && index == m_pressed) {
        auto act = m_hits[index].act;
        m_pressed = -1;
        if (act) {
            act();
        }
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
    clearPress();
    m_pressed = -1;
    m_drag = -1;
}

void MegaPanel::keyBackClicked() {
    if (m_screen != Screen::Main && m_step < 0) {
        goBack();
        return;
    }
    close();
}

void MegaPanel::close() {
    this->removeFromParentAndCleanup(true);
}

void MegaPanel::goBack() {
    m_screen = Screen::Main;
    m_page = 0;
    m_animate = true;
    build();
}

void MegaPanel::openScreen(int screen) {
    m_screen = static_cast<Screen>(screen);
    m_page = 0;
    m_animate = true;
    build();
}

void MegaPanel::showPress(int index) {
    if (index < 0 || index >= static_cast<int>(m_hits.size())) {
        return;
    }
    auto const rect = m_hits[index].rect;
    auto* glow = CCLayerColor::create(ccc4(255, 255, 255, 38), rect.size.width, rect.size.height);
    glow->setPosition(rect.origin);
    m_card->addChild(glow, 20);
    m_pressNode = glow;
}

void MegaPanel::clearPress() {
    if (m_pressNode) {
        m_pressNode->removeFromParentAndCleanup(true);
        m_pressNode = nullptr;
    }
}

void MegaPanel::animateIn() {
    if (!state().animations || !m_content) {
        return;
    }
    auto* content = static_cast<CCNodeRGBA*>(m_content);
    content->setOpacity(0);
    content->setPositionY(-8.f);
    content->runAction(CCFadeIn::create(.14f));
    content->runAction(CCEaseOut::create(CCMoveTo::create(.14f, CCPoint(0.f, 0.f)), 2.f));
}

void MegaPanel::notify(char const* message) {
    Notification::create(message, NotificationIcon::None, 1.2f)->show();
}

void MegaPanel::addHit(CCRect rect, std::function<void()> act) {
    Hit hit;
    hit.rect = rect;
    hit.act = std::move(act);
    m_hits.push_back(std::move(hit));
}

float MegaPanel::colW() const {
    return (m_w - 24.f - 8.f * static_cast<float>(m_cols - 1)) / static_cast<float>(m_cols);
}

float MegaPanel::colX(int col) const {
    return 12.f + static_cast<float>(col) * (colW() + 8.f);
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

void MegaPanel::line(CCNode* parent, float x, float y, float w, float h, ccColor3B color, unsigned char opacity) {
    auto* layer = CCLayerColor::create(ccc4(color.r, color.g, color.b, opacity), w, h);
    layer->setPosition(CCPoint(x, y));
    parent->addChild(layer, 2);
}

void MegaPanel::cardPlate(float x, float y, float w, float h, bool on) {
    auto const& p = pal();
    if (p.cardStyle == 1) {
        plate(m_content, x, y, w, h, on ? p.accent : p.knob, 255);
        plate(m_content, x + 2.f, y + 2.f, w - 4.f, h - 4.f, on ? p.cardOn : p.panel, p.glass ? std::min<unsigned char>(p.cardOp, 235) : 255);
    }
    else if (p.cardStyle == 2) {
        plate(m_content, x, y, w, h, on ? p.cardOn : p.cardStep, static_cast<unsigned char>(p.cardOp * (on ? 100 : 70) / 100));
    }
    else {
        plate(m_content, x, y, w, h, on ? p.cardOn : p.card, p.cardOp);
    }
    if (p.shine) {
        line(m_content, x + 8.f, y + h - 2.f, w - 16.f, 1.f, ccColor3B{ 255, 255, 255 }, 90);
    }
}

CCLabelBMFont* MegaPanel::text(char const* value, float x, float y, float scale, ccColor3B color, CCPoint anchor, float maxWidth) {
    auto const& p = pal();
    auto* label = CCLabelBMFont::create(value, p.font);
    float const sized = scale * p.textScale;
    label->setScale(sized);
    float const width = label->getContentSize().width * sized;
    if (maxWidth > 0.f && width > maxWidth) {
        label->setScale(sized * maxWidth / width);
    }
    label->setColor(color);
    label->setAnchorPoint(anchor);
    label->setPosition(CCPoint(x, y));
    m_content->addChild(label, 3);
    return label;
}

void MegaPanel::layout() {
    auto const win = CCDirector::get()->getWinSize();
    float const scale = static_cast<float>(state().uiScale) / 100.f;
    m_cols = std::clamp(state().columns, 2, 3);
    m_w = std::min((win.width - 16.f) / scale, 560.f) * static_cast<float>(state().panelWidth) / 100.f;
    m_h = std::min((win.height - 14.f) / scale, 312.f);
    m_card->setContentSize(CCSize(m_w, m_h));
    if (m_ready) {
        m_card->setScale(scale);
    }
}

void MegaPanel::build() {
    rebuildPalette();
    layout();
    if (m_base) {
        m_base->removeFromParentAndCleanup(true);
    }
    if (m_content) {
        m_content->removeFromParentAndCleanup(true);
    }
    clearPress();
    m_hits.clear();
    m_base = CCNode::create();
    m_card->addChild(m_base, 1);
    auto* content = CCNodeRGBA::create();
    content->setCascadeOpacityEnabled(true);
    m_content = content;
    m_card->addChild(m_content, 5);

    drawBase();
    drawHeader();
    if (m_step >= 0) {
        drawTabs();
        drawTutorial();
    }
    else if (m_screen == Screen::Main) {
        drawTabs();
        drawItems(collect());
    }
    else {
        drawItems(collect());
    }
    if (m_ready) {
        this->stopAllActions();
        this->setOpacity(pal().dimOp);
    }
    if (m_animate) {
        m_animate = false;
        animateIn();
    }
}

void MegaPanel::commit() {
    saveState();
    applyLive();
    build();
}

void MegaPanel::drawBase() {
    auto const& p = pal();
    if (p.glass) {
        if (p.borderW > 0) {
            float const border = std::max(1.f, static_cast<float>(p.borderW) - 1.f);
            plate(m_base, -border, -border, m_w + border * 2.f, m_h + border * 2.f, p.accent, 75);
        }
        plate(m_base, 0.f, 0.f, m_w, m_h, p.panel, p.panelOp);
        if (p.shine) {
            line(m_base, 14.f, m_h - 3.f, m_w - 28.f, 1.5f, ccColor3B{ 255, 255, 255 }, 120);
            plate(m_base, 3.f, 3.f, m_w - 6.f, m_h - 6.f, ccColor3B{ 255, 255, 255 }, 10);
        }
    }
    else {
        float const border = static_cast<float>(p.borderW);
        if (border > 0.f) {
            plate(m_base, -border, -border, m_w + border * 2.f, m_h + border * 2.f, p.accent, 255);
        }
        plate(m_base, 0.f, 0.f, m_w, m_h, p.panel, 255);
    }
}

Text MegaPanel::screenTitle() const {
    switch (m_screen) {
        case Screen::NoClip: return Text::NoClip;
        case Screen::Safe: return Text::SafeMode;
        case Screen::Spam: return Text::Spam;
        case Screen::Click: return Text::Click;
        case Screen::Speed: return Text::Speed;
        case Screen::Glass: return Text::Glass;
        case Screen::Colors: return Text::Colors;
        case Screen::Tps: return Text::TpsBypass;
        case Screen::Extrap: return Text::Extrapolation;
        case Screen::Layout: return Text::Layout;
        case Screen::Themes: return Text::Themes;
        case Screen::Launcher: return Text::LauncherTitle;
        case Screen::About: return Text::About;
        default: return Text::Title;
    }
}

void MegaPanel::drawHeader() {
    auto const& p = pal();
    if (m_screen == Screen::Main || m_step >= 0) {
        auto* title = text(tr(Text::Title), 16.f, m_h - 24.f, .6f, p.accent, CCPoint(0.f, .5f));
        float x = 16.f + title->getScaledContentSize().width + 8.f;
        plate(m_content, x, m_h - 33.f, 40.f, 17.f, p.accent);
        text(tr(Text::Beta), x + 20.f, m_h - 24.5f, .26f, p.onAccent, CCPoint(.5f, .5f));
        x += 48.f;
        text(tr(Text::Credits), x, m_h - 25.f, .24f, p.dim, CCPoint(0.f, .5f), m_w - x - 60.f);
    }
    else {
        plate(m_content, 12.f, m_h - 38.f, 40.f, 28.f, p.tab);
        text("<", 32.f, m_h - 24.f, .55f, p.accent, CCPoint(.5f, .5f));
        addHit(CCRect(6.f, m_h - 46.f, 54.f, 44.f), [this] { goBack(); });
        text(tr(screenTitle()), 64.f, m_h - 24.f, .55f, p.accent, CCPoint(0.f, .5f), m_w - 140.f);
    }
    disc(m_content, m_w - 29.f, m_h - 24.f, 15.f, p.danger);
    text("X", m_w - 29.f, m_h - 24.f, .5f, ccColor3B{ 255, 255, 255 }, CCPoint(.5f, .5f));
    addHit(CCRect(m_w - 52.f, m_h - 46.f, 46.f, 44.f), [this] { close(); });
}

void MegaPanel::drawTabs() {
    auto const& p = pal();
    Text const labels[2] = { Text::TabMods, Text::TabClickAssist };
    float const gap = 8.f;
    float const width = (m_w - 24.f - gap) / 2.f;
    for (int index = 0; index < 2; ++index) {
        float const x = 12.f + static_cast<float>(index) * (width + gap);
        bool const selected = index == m_tab;
        plate(m_content, x, m_h - 78.f, width, 30.f, selected ? p.accent : p.tab, selected ? 255 : p.cardOp);
        text(tr(labels[index]), x + width * .5f, m_h - 63.f, .36f, selected ? p.onAccent : p.dim, CCPoint(.5f, .5f), width - 10.f);
        if (m_step < 0) {
            addHit(CCRect(x, m_h - 82.f, width, 38.f), [this, index] {
                m_animate = index != m_tab;
                m_tab = index;
                m_page = 0;
                build();
            });
        }
    }
}

void MegaPanel::drawGear(float cx, float cy) {
    auto const& p = pal();
    auto* node = CCDrawNode::create();
    ccColor4F const color = { p.accent.r / 255.f, p.accent.g / 255.f, p.accent.b / 255.f, 1.f };
    ccColor4F const hole = { p.tab.r / 255.f, p.tab.g / 255.f, p.tab.b / 255.f, 1.f };
    for (int i = 0; i < 8; ++i) {
        float const a = static_cast<float>(i) * PI / 4.f;
        float const ca = std::cos(a);
        float const sa = std::sin(a);
        auto corner = [&](float r, float side) {
            return CCPoint(cx + ca * r - sa * side, cy + sa * r + ca * side);
        };
        CCPoint verts[4] = { corner(4.f, -2.f), corner(9.f, -2.f), corner(9.f, 2.f), corner(4.f, 2.f) };
        node->drawPolygon(verts, 4, color, 0.f, color);
    }
    node->drawCircle(CCPoint(cx, cy), 6.5f, color, 0.f, color, 24);
    node->drawCircle(CCPoint(cx, cy), 2.6f, hole, 0.f, hole, 16);
    m_content->addChild(node, 4);
}

void MegaPanel::drawItem(PanelItem const& item, float x, float y, float w, float h) {
    auto const& p = pal();
    using Kind = PanelItem::Kind;
    float const mid = y + h * .5f;
    switch (item.kind) {
        case Kind::Toggle: {
            cardPlate(x, y, w, h, item.on);
            float const reserve = item.gear >= 0 ? 82.f : 42.f;
            text(item.label.c_str(), x + 9.f, mid + 7.f, .34f, p.ink, CCPoint(0.f, .5f), w - reserve);
            text(item.on ? tr(Text::On) : tr(Text::Off), x + 9.f, mid - 8.f, .23f, item.on ? p.ink : p.dim, CCPoint(0.f, .5f));
            float const pillX = x + w - (item.gear >= 0 ? 66.f : 36.f);
            plate(m_content, pillX, mid - 8.f, 28.f, 16.f, item.on ? p.accent : p.knob);
            disc(m_content, item.on ? pillX + 20.f : pillX + 8.f, mid, 5.f, item.on ? p.onAccent : p.dim);
            addHit(CCRect(x, y, w, h), item.act);
            break;
        }
        case Kind::Button: {
            cardPlate(x, y, w, h, false);
            bool const sub = !item.value.empty();
            float const reserve = (item.gear >= 0 ? 80.f : 40.f) + (item.swatch >= 0 ? 30.f : 0.f);
            if (item.swatch >= 0) {
                float const swatchX = x + w - (item.gear >= 0 ? 70.f : 34.f) - 6.f;
                plate(m_content, swatchX - 2.f, mid - 10.f, 26.f, 20.f, p.ink, 200);
                plate(m_content, swatchX, mid - 8.f, 22.f, 16.f, unpackColor(item.swatch));
            }
            text(item.label.c_str(), x + 12.f, mid + (sub ? 8.f : 0.f), .38f, p.ink, CCPoint(0.f, .5f), w - reserve);
            if (sub) {
                text(item.value.c_str(), x + 12.f, mid - 9.f, .3f, p.accent, CCPoint(0.f, .5f), w - reserve);
            }
            if (item.gear < 0 && item.swatch < 0) {
                text(">", x + w - 18.f, mid, .5f, p.accent, CCPoint(.5f, .5f));
            }
            addHit(CCRect(x, y, w, h), item.act);
            break;
        }
        case Kind::Stepper: {
            cardPlate(x, y, w, h, false);
            text(item.label.c_str(), x + w * .5f, y + h - 10.f, .27f, p.dim, CCPoint(.5f, .5f), w - 24.f);
            disc(m_content, x + 25.f, mid, 13.f, p.tab);
            disc(m_content, x + w - 25.f, mid, 13.f, p.tab);
            text("-", x + 27.f, y + 19.f, .6f, p.accent, CCPoint(.5f, .5f));
            text("+", x + w - 27.f, y + 19.f, .6f, p.accent, CCPoint(.5f, .5f));
            text(item.value.c_str(), x + w * .5f, y + 19.f, .42f, p.ink, CCPoint(.5f, .5f), w - 110.f);
            auto change = item.step;
            addHit(CCRect(x, y, 56.f, h), [change] { change(-1); });
            addHit(CCRect(x + w - 56.f, y, 56.f, h), [change] { change(1); });
            return;
        }
        case Kind::Slider: {
            cardPlate(x, y, w, h, false);
            text(item.label.c_str(), x + 12.f, y + h - 12.f, .3f, p.dim, CCPoint(0.f, .5f), w * .55f);
            text(item.value.c_str(), x + w - 12.f, y + h - 12.f, .32f, p.ink, CCPoint(1.f, .5f), w * .35f);
            float const tx = x + 14.f;
            float const tw = w - 28.f;
            float const ty = y + 10.f;
            plate(m_content, tx, ty, tw, 8.f, p.tab);
            plate(m_content, tx, ty, std::max(8.f, tw * item.t), 8.f, p.accent);
            plate(m_content, tx + tw * item.t - 6.f, ty - 4.f, 12.f, 16.f, p.ink);
            Hit hit;
            hit.rect = CCRect(tx - 10.f, y, tw + 20.f, h - 10.f);
            hit.drag = item.drag;
            hit.trackX = tx;
            hit.trackW = tw;
            m_hits.push_back(std::move(hit));
            return;
        }
        case Kind::Locked: {
            cardPlate(x, y, w, h, false);
            text(item.label.c_str(), x + 12.f, mid + 8.f, .38f, p.dim, CCPoint(0.f, .5f), w - 24.f);
            text(item.value.c_str(), x + 12.f, mid - 9.f, .26f, p.dim, CCPoint(0.f, .5f), w - 24.f);
            return;
        }
    }
    if (item.gear >= 0) {
        float const gx = x + w - 36.f;
        disc(m_content, gx + 14.f, mid, 14.f, p.tab);
        drawGear(gx + 14.f, mid);
        int const target = item.gear;
        addHit(CCRect(x + w - 42.f, y, 42.f, h), [this, target] { openScreen(target); });
    }
}

void MegaPanel::drawItems(std::vector<PanelItem> const& items) {
    auto const& p = pal();
    bool const main = m_screen == Screen::Main;
    int const rows = 4;
    float const top = main ? m_h - 84.f : m_h - 52.f;
    float const rowH = main ? 42.f : 42.f;
    float const stride = main ? 47.f : 47.f;
    int const perPage = rows * m_cols;
    int const count = static_cast<int>(items.size());
    int const pages = std::max(1, (count + perPage - 1) / perPage);
    m_page = std::clamp(m_page, 0, pages - 1);

    for (int slot = 0; slot < perPage; ++slot) {
        int const index = m_page * perPage + slot;
        if (index >= count) {
            break;
        }
        float const x = colX(slot % m_cols);
        float const y = top - rowH - static_cast<float>(slot / m_cols) * stride;
        drawItem(items[index], x, y, colW(), rowH);
    }

    if (pages > 1) {
        float const cx = m_w * .5f;
        plate(m_content, cx - 66.f, 6.f, 36.f, 22.f, p.tab);
        plate(m_content, cx + 30.f, 6.f, 36.f, 22.f, p.tab);
        text("<", cx - 48.f, 17.f, .45f, p.accent, CCPoint(.5f, .5f));
        text(">", cx + 48.f, 17.f, .45f, p.accent, CCPoint(.5f, .5f));
        text(fmt::format("{}/{}", m_page + 1, pages).c_str(), cx, 17.f, .34f, p.ink, CCPoint(.5f, .5f));
        addHit(CCRect(cx - 80.f, 0.f, 62.f, 34.f), [this, pages] {
            m_page = (m_page + pages - 1) % pages;
            m_animate = true;
            build();
        });
        addHit(CCRect(cx + 18.f, 0.f, 62.f, 34.f), [this, pages] {
            m_page = (m_page + 1) % pages;
            m_animate = true;
            build();
        });
    }
    else if (main) {
        text(tr(Text::Hint), m_w * .5f, 14.f, .23f, p.dim, CCPoint(.5f, .5f), m_w - 30.f);
    }
}

std::vector<PanelItem> MegaPanel::collect() {
    auto const& s = state();
    std::vector<PanelItem> v;

    auto flip = [this](bool State::* field) {
        return [this, field] {
            auto& st = state();
            st.*field = !(st.*field);
            commit();
        };
    };
    auto bump = [this](int State::* field, int amount, int lo, int hi) {
        return [this, field, amount, lo, hi](int dir) {
            auto& st = state();
            st.*field = std::clamp(st.*field + dir * amount, lo, hi);
            commit();
        };
    };
    auto cycleTrigger = [this] {
        auto& st = state();
        st.spamTrigger = 1 - st.spamTrigger;
        commit();
    };
    auto cycleClickPreset = [this] {
        auto& st = state();
        int const next = (clickPresetIndex() + 1) % CLICK_PRESETS;
        st.clickAll = CLICK_PRESET_ALL[next];
        st.clickWave = CLICK_PRESET_WAVE[next];
        st.clickShip = CLICK_PRESET_ALL[next];
        commit();
    };
    auto cycleTheme = [this] {
        auto& st = state();
        applyPreset(st.theme < 0 ? 0 : (st.theme + 1) % PRESET_COUNT);
        commit();
    };
    auto speedValue = [&s] { return fmt::format("x{:.2f}", s.speed); };
    auto setSpeed = [this](float value) {
        auto& st = state();
        st.speed = std::clamp(std::round(value * 20.f) / 20.f, .25f, 5.f);
        commit();
    };
    auto speedStep = [this](int dir) {
        auto& st = state();
        st.speed = std::clamp(st.speed + static_cast<float>(dir) * .25f, .25f, 5.f);
        commit();
    };
    auto cycleSpeed = [this] {
        auto& st = state();
        int best = 0;
        for (int i = 1; i < SPEED_PRESET_COUNT; ++i) {
            if (std::abs(SPEED_PRESETS[i] - st.speed) < std::abs(SPEED_PRESETS[best] - st.speed)) {
                best = i;
            }
        }
        st.speed = SPEED_PRESETS[(best + 1) % SPEED_PRESET_COUNT];
        commit();
    };
    auto tickStep = [this](int State::* field) {
        return [this, field](int dir) {
            auto& st = state();
            int const now = st.*field;
            int const amount = (dir > 0 ? now >= 16 : now > 16) ? 4 : 1;
            st.*field = std::clamp(now + dir * amount, 1, 80);
            commit();
        };
    };
    auto channel = [this](Text label, int State::* field, int shift) {
        auto const& st = state();
        int const value = (st.*field >> shift) & 0xFF;
        return sliderItem(label, fmt::format("{}", value), static_cast<float>(value) / 255.f, [this, field, shift](float t) {
            auto& cur = state();
            int const next = static_cast<int>(std::lround(t * 255.f));
            cur.*field = (cur.*field & ~(0xFF << shift)) | (next << shift);
            cur.theme = -1;
            commit();
        });
    };
    auto modeCps = [this, &s](int mode) {
        int const value = s.spamCps[mode];
        auto label = static_cast<Text>(static_cast<int>(Text::CpsCube) + mode);
        return stepItem(label, value <= 0 ? std::string(tr(Text::Off)) : fmt::format("{}", value), [this, mode](int dir) {
            auto& st = state();
            int const now = st.spamCps[mode];
            if (now <= 0) {
                st.spamCps[mode] = dir > 0 ? 2 : 0;
            }
            else {
                int const next = now + dir * 2;
                st.spamCps[mode] = next < 2 ? 0 : std::min(next, 60);
            }
            commit();
        });
    };
    int const preset = clickPresetIndex();
    std::string const presetName = preset >= 0 ? CLICK_PRESET_NAMES[preset] : std::string(tr(Text::Custom));

    switch (m_screen) {
        case Screen::Main:
            if (m_tab == 0) {
                v.push_back(toggleItem(Text::NoClip, s.noclip, flip(&State::noclip), static_cast<int>(Screen::NoClip)));
                v.push_back(toggleItem(Text::SafeMode, s.safeMode, flip(&State::safeMode), static_cast<int>(Screen::Safe)));
                v.push_back(toggleItem(Text::JumpHack, s.jumpHack, flip(&State::jumpHack)));
                v.push_back(toggleItem(Text::NoParticles, s.noParticles, flip(&State::noParticles)));
                v.push_back(toggleItem(Text::NoTrail, s.noTrail, flip(&State::noTrail)));
                v.push_back(toggleItem(Text::HideUi, s.hideUi, flip(&State::hideUi)));
                v.push_back(toggleItem(Text::Speed, s.speedOn, flip(&State::speedOn), static_cast<int>(Screen::Speed)));
#if MEGADAV_TPS
                v.push_back(toggleItem(Text::TpsBypass, s.tpsOn, flip(&State::tpsOn), static_cast<int>(Screen::Tps)));
#else
                v.push_back(lockedItem(Text::TpsBypass, Text::TpsUnavailable));
#endif
#if MEGADAV_EXTRAPOLATE
                v.push_back(toggleItem(Text::Extrapolation, s.extrapolate, flip(&State::extrapolate), static_cast<int>(Screen::Extrap)));
#endif
                v.push_back(toggleItem(Text::Spam, s.spam, flip(&State::spam), static_cast<int>(Screen::Spam)));
                v.push_back(lockedItem(Text::Fps, Text::FpsLocked));
                v.push_back(toggleItem(Text::Glass, s.glass, flip(&State::glass), static_cast<int>(Screen::Glass)));
                PanelItem theme = buttonItem(Text::Theme, themeName(), cycleTheme, static_cast<int>(Screen::Colors));
                theme.swatch = s.accent;
                v.push_back(std::move(theme));
                v.push_back(buttonItem(Text::Themes, "", [this] { openScreen(static_cast<int>(Screen::Themes)); }));
                v.push_back(buttonItem(Text::Layout, "", [this] { openScreen(static_cast<int>(Screen::Layout)); }));
                v.push_back(buttonItem(Text::LauncherTitle, launcherName(s.launcher), [this] { openScreen(static_cast<int>(Screen::Launcher)); }));
                v.push_back(toggleItem(Text::CpsHud, s.cpsHud, flip(&State::cpsHud)));
                v.push_back(toggleItem(Text::ClicksHud, s.clicksHud, flip(&State::clicksHud)));
                v.push_back(toggleItem(Text::DeathsHud, s.deathsHud, flip(&State::deathsHud)));
                v.push_back(toggleItem(Text::TimerHud, s.timerHud, flip(&State::timerHud)));
                v.push_back(buttonItem(Text::Language, tr(Text::LanguageName), [this] {
                    auto& st = state();
                    st.english = !st.english;
                    commit();
                }));
                v.push_back(buttonItem(Text::Tutorial, "", [this] { gotoStep(0); }));
                v.push_back(buttonItem(Text::ResetAll, "", [this] {
                    resetState();
                    applyLive();
                    m_page = 0;
                    build();
                }));
                v.push_back(buttonItem(Text::About, tr(Text::AboutSub), [this] { openScreen(static_cast<int>(Screen::About)); }));
            }
            else {
                v.push_back(toggleItem(Text::Click, s.click, flip(&State::click), static_cast<int>(Screen::Click)));
                v.push_back(stepItem(Text::ClickAll, fmt::format("{}", s.clickAll), tickStep(&State::clickAll)));
                v.push_back(stepItem(Text::ClickWave, fmt::format("{}", s.clickWave), tickStep(&State::clickWave)));
                v.push_back(stepItem(Text::ClickShip, fmt::format("{}", s.clickShip), tickStep(&State::clickShip)));
                v.push_back(buttonItem(Text::ClickPreset, presetName, cycleClickPreset));
                v.push_back(buttonItem(Text::ClickScope, scopeName(s.clickScope), [this] {
                    auto& st = state();
                    st.clickScope = (st.clickScope + 1) % 3;
                    commit();
                }));
                v.push_back(toggleItem(Text::StatusHud, s.statusHud, flip(&State::statusHud)));
            }
            break;
        case Screen::NoClip:
            v.push_back(toggleItem(Text::Player1, s.noclipP1, flip(&State::noclipP1)));
            v.push_back(toggleItem(Text::Player2, s.noclipP2, flip(&State::noclipP2)));
            v.push_back(toggleItem(Text::PracticeOnly, s.noclipPractice, flip(&State::noclipPractice)));
            v.push_back(toggleItem(Text::DeathsHud, s.deathsHud, flip(&State::deathsHud)));
            break;
        case Screen::Safe:
            v.push_back(toggleItem(Text::AutoSafe, s.autoSafe, flip(&State::autoSafe)));
            v.push_back(toggleItem(Text::ShowBadge, s.showBadge, flip(&State::showBadge)));
            break;
        case Screen::Spam:
            v.push_back(buttonItem(Text::SpamTrigger, s.spamTrigger == 0 ? tr(Text::TrigHold) : tr(Text::TrigTaps), cycleTrigger));
            v.push_back(stepItem(Text::SpamTriggerCps, fmt::format("{}", s.spamTriggerCps), bump(&State::spamTriggerCps, 1, 3, 30)));
            v.push_back(stepItem(Text::SpamHold, fmt::format("{}%", s.spamHold), bump(&State::spamHold, 5, 10, 90)));
            v.push_back(toggleItem(Text::SpamMatch, s.spamMatch, flip(&State::spamMatch)));
            v.push_back(toggleItem(Text::SpamQuick, s.spamQuick, flip(&State::spamQuick)));
            v.push_back(toggleItem(Text::SpamStraight, s.spamStraight, flip(&State::spamStraight)));
            v.push_back(toggleItem(Text::SpamUfo, s.spamUfoStraight, flip(&State::spamUfoStraight)));
            v.push_back(buttonItem(Text::SpamPath, pathName(s.spamPath), [this] {
                auto& st = state();
                st.spamPath = st.spamPath == 0 ? 1 : (st.spamPath > 0 ? -1 : 0);
                commit();
            }));
            v.push_back(stepItem(Text::SpamAngle, fmt::format("{}", s.spamAngle), bump(&State::spamAngle, 1, 5, 35)));
            for (int mode = 0; mode < SPAM_MODES; ++mode) {
                v.push_back(modeCps(mode));
            }
            v.push_back(buttonItem(Text::ResetSpam, "", [this] {
                auto& st = state();
                State const fresh{};
                st.spamTrigger = fresh.spamTrigger;
                st.spamTriggerCps = fresh.spamTriggerCps;
                st.spamHold = fresh.spamHold;
                st.spamMatch = fresh.spamMatch;
                st.spamQuick = fresh.spamQuick;
                st.spamStraight = fresh.spamStraight;
                st.spamUfoStraight = fresh.spamUfoStraight;
                st.spamPath = fresh.spamPath;
                st.spamAngle = fresh.spamAngle;
                std::copy(std::begin(fresh.spamCps), std::end(fresh.spamCps), std::begin(st.spamCps));
                commit();
            }));
            break;
        case Screen::Click:
            v.push_back(stepItem(Text::ClickAll, fmt::format("{}", s.clickAll), tickStep(&State::clickAll)));
            v.push_back(stepItem(Text::ClickWave, fmt::format("{}", s.clickWave), tickStep(&State::clickWave)));
            v.push_back(stepItem(Text::ClickShip, fmt::format("{}", s.clickShip), tickStep(&State::clickShip)));
            v.push_back(buttonItem(Text::ClickPreset, presetName, cycleClickPreset));
            v.push_back(buttonItem(Text::ClickScope, scopeName(s.clickScope), [this] {
                auto& st = state();
                st.clickScope = (st.clickScope + 1) % 3;
                commit();
            }));
            break;
        case Screen::Speed:
            v.push_back(toggleItem(Text::Speed, s.speedOn, flip(&State::speedOn)));
            v.push_back(stepItem(Text::Speed, speedValue(), speedStep));
            v.push_back(sliderItem(Text::SpeedSlider, speedValue(), (s.speed - .25f) / 4.75f, [setSpeed](float t) { setSpeed(.25f + t * 4.75f); }));
            v.push_back(buttonItem(Text::SpeedPreset, speedValue(), cycleSpeed));
            break;
        case Screen::Glass:
            v.push_back(toggleItem(Text::Glass, s.glass, flip(&State::glass)));
            v.push_back(sliderItem(Text::GlassOpacity, fmt::format("{}%", s.glassOpacity), static_cast<float>(s.glassOpacity - 20) / 80.f, [this](float t) {
                state().glassOpacity = 20 + static_cast<int>(std::lround(t * 80.f));
                commit();
            }));
            v.push_back(toggleItem(Text::GlassShine, s.glassShine, flip(&State::glassShine)));
            v.push_back(sliderItem(Text::Dim, fmt::format("{}%", s.dim), static_cast<float>(s.dim) / 90.f, [this](float t) {
                state().dim = static_cast<int>(std::lround(t * 90.f));
                commit();
            }));
            break;
        case Screen::Tps: {
            auto setTps = [this](int value) {
                auto& st = state();
                st.tps = std::clamp(value, TPS_MIN, TPS_MAX);
                commit();
            };
            v.push_back(toggleItem(Text::TpsBypass, s.tpsOn, flip(&State::tpsOn)));
            v.push_back(stepItem(Text::TpsValue, fmt::format("{}", s.tps), [setTps](int dir) {
                int const now = state().tps;
                int const amount = now >= 240 ? 20 : 10;
                setTps(now + dir * amount);
            }));
            v.push_back(sliderItem(Text::TpsSlider, fmt::format("{}", s.tps), static_cast<float>(s.tps - TPS_MIN) / static_cast<float>(TPS_MAX - TPS_MIN), [setTps](float t) {
                int const raw = TPS_MIN + static_cast<int>(std::lround(t * static_cast<float>(TPS_MAX - TPS_MIN)));
                setTps((raw + 2) / 5 * 5);
            }));
            v.push_back(buttonItem(Text::TpsPreset, fmt::format("{}", s.tps), [setTps] {
                int const now = state().tps;
                int next = TPS_PRESETS[0];
                for (int i = 0; i < TPS_PRESET_COUNT; ++i) {
                    if (TPS_PRESETS[i] > now) {
                        next = TPS_PRESETS[i];
                        break;
                    }
                }
                setTps(next);
            }));
            v.push_back(lockedItem(Text::TpsNote, Text::TpsNoteSub));
            break;
        }
        case Screen::Extrap:
            v.push_back(toggleItem(Text::Extrapolation, s.extrapolate, flip(&State::extrapolate)));
            v.push_back(sliderItem(Text::ExtrapStrength, fmt::format("{}%", s.extrapStrength), static_cast<float>(s.extrapStrength - 10) / 90.f, [this](float t) {
                state().extrapStrength = 10 + static_cast<int>(std::lround(t * 90.f));
                commit();
            }));
            v.push_back(toggleItem(Text::ExtrapCamera, s.extrapCamera, flip(&State::extrapCamera)));
            v.push_back(lockedItem(Text::ExtrapNote, Text::ExtrapNoteSub));
            break;
        case Screen::Layout:
            v.push_back(buttonItem(Text::CardStyle, cardStyleName(s.cardStyle), [this] {
                auto& st = state();
                st.cardStyle = (st.cardStyle + 1) % 3;
                commit();
            }));
            v.push_back(stepItem(Text::Border, fmt::format("{}", s.borderWidth), bump(&State::borderWidth, 1, 0, 6)));
            v.push_back(buttonItem(Text::FontStyle, fontName(s.fontStyle), [this] {
                auto& st = state();
                st.fontStyle = (st.fontStyle + 1) % 2;
                commit();
            }));
            v.push_back(stepItem(Text::TextSize, fmt::format("{}%", s.textScale), bump(&State::textScale, 5, 80, 130)));
            v.push_back(buttonItem(Text::Columns, fmt::format("{}", s.columns), [this] {
                auto& st = state();
                st.columns = st.columns == 2 ? 3 : 2;
                m_page = 0;
                commit();
            }));
            v.push_back(stepItem(Text::PanelWidth, fmt::format("{}%", s.panelWidth), bump(&State::panelWidth, 5, 70, 100)));
            v.push_back(toggleItem(Text::Animations, s.animations, flip(&State::animations)));
            v.push_back(stepItem(Text::UiScale, fmt::format("{}%", s.uiScale), bump(&State::uiScale, 5, 70, 120)));
            v.push_back(buttonItem(Text::ResetLayout, "", [this] {
                auto& st = state();
                State const fresh{};
                st.cardStyle = fresh.cardStyle;
                st.borderWidth = fresh.borderWidth;
                st.fontStyle = fresh.fontStyle;
                st.textScale = fresh.textScale;
                st.columns = fresh.columns;
                st.panelWidth = fresh.panelWidth;
                st.animations = fresh.animations;
                st.uiScale = fresh.uiScale;
                m_page = 0;
                commit();
            }));
            break;
        case Screen::Themes: {
            bool const en = s.english;
            for (int slot = 0; slot < THEME_SLOTS; ++slot) {
                std::string const name = fmt::format("{} {}", en ? "Slot" : "Ranura", slot + 1);
                bool const used = slotUsed(slot);
                v.push_back(rawButtonItem(name, used ? (en ? "tap to load" : "toca para cargar") : (en ? "empty" : "vacia"), [this, slot] {
                    if (loadSlot(slot)) {
                        commit();
                    }
                    else {
                        notify(tr(Text::SlotEmpty));
                    }
                }, used ? s.slotAccent[slot] : -1));
                v.push_back(rawButtonItem(fmt::format("{} {}", en ? "Save to" : "Guardar en", slot + 1), en ? "current colors" : "colores actuales", [this, slot] {
                    saveSlot(slot);
                    notify(tr(Text::SlotSaved));
                    commit();
                }, s.accent));
            }
            v.push_back(buttonItem(Text::CopyTheme, "", [this] {
                geode::utils::clipboard::write(exportTheme());
                notify(tr(Text::ThemeCopied));
            }));
            v.push_back(buttonItem(Text::PasteTheme, "", [this] {
                if (importTheme(geode::utils::clipboard::read())) {
                    notify(tr(Text::ThemeApplied));
                    commit();
                }
                else {
                    notify(tr(Text::ThemeMissing));
                }
            }));
            v.push_back(buttonItem(Text::RandomTheme, "", [this] {
                randomizeColors();
                commit();
            }));
            break;
        }
        case Screen::Launcher:
            v.push_back(buttonItem(Text::Launcher, launcherName(s.launcher), [this] {
                auto& st = state();
                st.launcher = (st.launcher + 1) % 3;
                commit();
            }));
            v.push_back(stepItem(Text::LaunchSize, fmt::format("{}%", s.launcherSize), bump(&State::launcherSize, 10, 60, 150)));
            v.push_back(stepItem(Text::LaunchOpacity, fmt::format("{}%", s.launcherOpacity), bump(&State::launcherOpacity, 10, 30, 100)));
            v.push_back(toggleItem(Text::LaunchPause, s.launcherPause, flip(&State::launcherPause)));
            break;
        case Screen::About:
            v.push_back(rawLockedItem(tr(Text::AboutVersion), "v1.4.0-beta.1"));
            v.push_back(rawLockedItem(tr(Text::AboutDeveloper), "DavStudio"));
            v.push_back(rawLockedItem(tr(Text::AboutReference), "Eclipse Team"));
            v.push_back(rawLockedItem(tr(Text::AboutBuild), s.english ? "Source updated; build not verified" : "Codigo actualizado; compilacion sin verificar"));
            break;
        case Screen::Colors:
            v.push_back(channel(Text::AccentR, &State::accent, 16));
            v.push_back(channel(Text::AccentG, &State::accent, 8));
            v.push_back(channel(Text::AccentB, &State::accent, 0));
            v.push_back(channel(Text::PanelR, &State::panel, 16));
            v.push_back(channel(Text::PanelG, &State::panel, 8));
            v.push_back(channel(Text::PanelB, &State::panel, 0));
            v.push_back(channel(Text::InkR, &State::ink, 16));
            v.push_back(channel(Text::InkG, &State::ink, 8));
            v.push_back(channel(Text::InkB, &State::ink, 0));
            v.push_back(buttonItem(Text::Theme, themeName(), cycleTheme));
            v.push_back(buttonItem(Text::ResetColors, "", [this] {
                applyPreset(0);
                commit();
            }));
            break;
    }
    return v;
}

void MegaPanel::gotoStep(int step) {
    m_step = step;
    m_tab = tutorialTab(step);
    m_screen = Screen::Main;
    build();
}

void MegaPanel::finishTutorial() {
    m_step = -1;
    m_tab = 0;
    m_screen = Screen::Main;
    state().tutorialDone = true;
    saveState();
    build();
}

void MegaPanel::drawTutorial() {
    auto const& p = pal();
    float const x = 12.f;
    float const y = 28.f;
    float const w = m_w - 24.f;
    float const h = m_h - 116.f;

    plate(m_content, x - 2.f, y - 2.f, w + 4.f, h + 4.f, p.accent, p.glass ? 120 : 255);
    plate(m_content, x, y, w, h, p.panel, p.glass ? std::max<unsigned char>(p.panelOp, 200) : 255);

    text(tutorialTitle(m_step), x + 16.f, y + h - 24.f, .55f, p.accent, CCPoint(0.f, .5f));
    text(tutorialBody(m_step), x + 16.f, y + h - 46.f, .33f, p.ink, CCPoint(0.f, 1.f), w - 32.f);

    text(tr(Text::Skip), x + w - 16.f, y + h - 22.f, .3f, p.dim, CCPoint(1.f, .5f));
    addHit(CCRect(x + w - 84.f, y + h - 38.f, 76.f, 32.f), [this] { finishTutorial(); });

    for (int index = 0; index < TUTORIAL_STEPS; ++index) {
        float const dotX = x + w * .5f + (static_cast<float>(index) - 2.5f) * 16.f - 4.f;
        plate(m_content, dotX, y + 20.f, 8.f, 8.f, index == m_step ? p.accent : p.tab);
    }

    bool const last = m_step >= TUTORIAL_STEPS - 1;
    plate(m_content, x + w - 106.f, y + 10.f, 94.f, 28.f, p.accent);
    text(last ? tr(Text::Done) : tr(Text::Next), x + w - 59.f, y + 24.f, .38f, p.onAccent, CCPoint(.5f, .5f));
    addHit(CCRect(x + w - 110.f, y + 6.f, 102.f, 36.f), [this, last] {
        if (last) {
            finishTutorial();
        }
        else {
            gotoStep(m_step + 1);
        }
    });

    if (m_step > 0) {
        plate(m_content, x + 12.f, y + 10.f, 94.f, 28.f, p.tab);
        text(tr(Text::Back), x + 59.f, y + 24.f, .38f, p.ink, CCPoint(.5f, .5f));
        addHit(CCRect(x + 8.f, y + 6.f, 102.f, 36.f), [this] { gotoStep(m_step - 1); });
    }
}

}
