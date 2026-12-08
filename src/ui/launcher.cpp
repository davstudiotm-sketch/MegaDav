#include "panel.hpp"
#include "core/state.hpp"
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

namespace {

CCSprite* launcherSprite(float scale) {
    auto* base = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
    auto* label = CCLabelBMFont::create("MD", "goldFont.fnt");
    label->setScale(.75f);
    auto const size = base->getContentSize();
    label->setPosition(CCPoint(size.width * .5f, size.height * .5f + 1.f));
    base->addChild(label);
    base->setScale(scale);
    return base;
}

}

class $modify(MegaMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }
        megadav::refreshFps();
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
