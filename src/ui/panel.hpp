#pragma once

#include <Geode/Geode.hpp>
#include "core/lang.hpp"
#include <functional>
#include <string>
#include <vector>

namespace megadav {

class MegaPanel : public cocos2d::CCLayerColor {
public:
    static MegaPanel* open();

protected:
    struct Hit {
        cocos2d::CCRect rect;
        std::function<void()> act;
    };

    cocos2d::CCNode* m_card = nullptr;
    cocos2d::CCNode* m_content = nullptr;
    std::vector<Hit> m_hits;
    float m_w = 0.f;
    float m_h = 0.f;
    int m_tab = 0;
    int m_step = -1;
    int m_pressed = -1;

    bool init() override;
    void registerWithTouchDispatcher() override;
    bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void keyBackClicked() override;

    void build();
    void drawHeader();
    void drawTabs();
    void drawBody();
    void drawTutorial();
    void commit();
    void close();
    void finishTutorial();
    void gotoStep(int step);
    int hitAt(cocos2d::CCTouch* touch) const;
    void addHit(cocos2d::CCRect rect, std::function<void()> act);

    float colW() const;
    float colX(int col) const;
    float rowY(int row) const;

    cocos2d::extension::CCScale9Sprite* plate(cocos2d::CCNode* parent, float x, float y, float w, float h, cocos2d::ccColor3B color, unsigned char opacity = 255);
    cocos2d::CCLabelBMFont* text(char const* value, float x, float y, float scale, cocos2d::ccColor3B color, cocos2d::CCPoint anchor);

    void toggleCard(int col, int row, Text label, bool on, std::function<void()> act);
    void stepperCard(int col, int row, Text label, std::string value, std::function<void(int)> change);
    void buttonCard(int col, int row, char const* label, char const* sub, std::function<void()> act);
};

}
