#pragma once

#include <Geode/Geode.hpp>
#include "core/lang.hpp"
#include <functional>
#include <string>
#include <vector>

namespace megadav {

struct PanelItem {
    enum class Kind { Toggle, Stepper, Button, Slider, Locked };

    Kind kind = Kind::Button;
    std::string label;
    std::string value;
    bool on = false;
    float t = 0.f;
    int gear = -1;
    int swatch = -1;
    std::function<void()> act;
    std::function<void(int)> step;
    std::function<void(float)> drag;
};

class MegaPanel : public cocos2d::CCLayerColor {
public:
    static MegaPanel* open();

protected:
    enum class Screen { Main, NoClip, Safe, Spam, Click, Speed, Glass, Colors, Tps, Extrap, Layout, Themes, Launcher, About };

    struct Hit {
        cocos2d::CCRect rect;
        std::function<void()> act;
        std::function<void(float)> drag;
        float trackX = 0.f;
        float trackW = 1.f;
    };

    cocos2d::CCNode* m_card = nullptr;
    cocos2d::CCNode* m_base = nullptr;
    cocos2d::CCNode* m_content = nullptr;
    std::vector<Hit> m_hits;
    float m_w = 0.f;
    float m_h = 0.f;
    int m_tab = 0;
    int m_page = 0;
    int m_step = -1;
    int m_pressed = -1;
    int m_drag = -1;
    bool m_ready = false;
    bool m_animate = false;
    int m_cols = 2;
    cocos2d::CCNode* m_pressNode = nullptr;
    Screen m_screen = Screen::Main;

    bool init() override;
    void registerWithTouchDispatcher() override;
    bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void keyBackClicked() override;

    void layout();
    void build();
    void drawBase();
    void drawHeader();
    void drawTabs();
    void drawItems(std::vector<PanelItem> const& items);
    void drawItem(PanelItem const& item, float x, float y, float w, float h);
    void drawTutorial();
    void showPress(int index);
    void clearPress();
    void animateIn();
    void notify(char const* message);
    void drawGear(float cx, float cy);
    std::vector<PanelItem> collect();
    Text screenTitle() const;
    void commit();
    void close();
    void goBack();
    void openScreen(int screen);
    void finishTutorial();
    void gotoStep(int step);
    void dragTo(cocos2d::CCTouch* touch);
    int hitAt(cocos2d::CCTouch* touch) const;
    void addHit(cocos2d::CCRect rect, std::function<void()> act);

    float colW() const;
    float colX(int col) const;

    cocos2d::extension::CCScale9Sprite* plate(cocos2d::CCNode* parent, float x, float y, float w, float h, cocos2d::ccColor3B color, unsigned char opacity = 255);
    void line(cocos2d::CCNode* parent, float x, float y, float w, float h, cocos2d::ccColor3B color, unsigned char opacity);
    void cardPlate(float x, float y, float w, float h, bool on);
    cocos2d::CCLabelBMFont* text(char const* value, float x, float y, float scale, cocos2d::ccColor3B color, cocos2d::CCPoint anchor, float maxWidth = 0.f);
};

}
