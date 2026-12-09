#include "panel.hpp"
#include "core/state.hpp"
#include "core/theme.hpp"
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

namespace {

CCNode* launcherSprite(float scale) {
    megadav::rebuildPalette();
    auto const& p = megadav::pal();
    int const style = megadav::state().launcher;
    float const alpha = static_cast<float>(megadav::state().launcherOpacity) / 100.f;
    float const radius = 21.f;
    float const size = radius * 2.f + 4.f;

    auto* root = CCNode::create();
    root->setContentSize(CCSize(size, size));
    root->setAnchorPoint(CCPoint(.5f, .5f));
    CCPoint const center(size * .5f, size * .5f);

    ccColor4F fill = { 1.f, 1.f, 1.f, alpha };
    ccColor4F edge = { 0.f, 0.f, 0.f, .22f * alpha };
    ccColor3B ink = { 0, 0, 0 };
    if (style == 1) {
        fill = { p.accent.r / 255.f, p.accent.g / 255.f, p.accent.b / 255.f, alpha };
        ink = p.onAccent;
    }
    else if (style == 2) {
        fill = { 1.f, 1.f, 1.f, .22f * alpha };
        edge = { 1.f, 1.f, 1.f, .7f * alpha };
        ink = { 255, 255, 255 };
    }

    auto* draw = CCDrawNode::create();
    if (style != 2) {
        draw->drawCircle(CCPoint(center.x, center.y - 1.5f), radius, ccColor4F{ 0.f, 0.f, 0.f, .25f * alpha }, 0.f, ccColor4F{ 0.f, 0.f, 0.f, 0.f }, 40);
    }
    draw->drawCircle(center, radius, fill, 1.2f, edge, 40);
    root->addChild(draw);

    auto* letter = CCLabelBMFont::create("D", "bigFont.fnt");
    letter->setScale(.78f);
    letter->setColor(ink);
    letter->setOpacity(static_cast<GLubyte>(255.f * alpha));
    letter->setPosition(CCPoint(center.x, center.y + 1.f));
    root->addChild(letter, 2);

    root->setScale(scale * static_cast<float>(megadav::state().launcherSize) / 100.f);
    return root;
}

}

class $modify(MegaMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }
        megadav::applySpeed(false);

        auto* button = CCMenuItemSpriteExtra::create(launcherSprite(1.f), this, menu_selector(MegaMenu::onMega));
        button->setID("megadav-launcher");
        if (auto* bottom = this->getChildByID("bottom-menu")) {
            bottom->addChild(button);
            bottom->updateLayout();
        }
        else {
            auto* menu = CCMenu::create();
            menu->setPosition(CCPoint(0.f, 0.f));
            button->setPosition(CCPoint(34.f, 34.f));
            menu->addChild(button);
            this->addChild(menu, 10);
        }
        return true;
    }

    void onMega(CCObject*) {
        megadav::MegaPanel::open();
    }
};

class $modify(MegaPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (!megadav::state().launcherPause) {
            return;
        }
        auto const win = CCDirector::get()->getWinSize();
        auto* menu = CCMenu::create();
        menu->setPosition(CCPoint(0.f, 0.f));
        auto* button = CCMenuItemSpriteExtra::create(launcherSprite(.9f), this, menu_selector(MegaPause::onMega));
        button->setPosition(CCPoint(win.width - 34.f, 34.f));
        menu->addChild(button);
        this->addChild(menu, 20);
    }

    void onMega(CCObject*) {
        megadav::MegaPanel::open();
    }
};
