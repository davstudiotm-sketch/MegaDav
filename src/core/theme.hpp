#pragma once

#include <Geode/Geode.hpp>
#include <string>

namespace megadav {

constexpr int PRESET_COUNT = 20;

struct Preset {
    char const* name;
    int accent;
    int panel;
    int ink;
};

extern Preset const PRESETS[PRESET_COUNT];

struct Palette {
    cocos2d::ccColor3B accent;
    cocos2d::ccColor3B panel;
    cocos2d::ccColor3B ink;
    cocos2d::ccColor3B card;
    cocos2d::ccColor3B cardOn;
    cocos2d::ccColor3B cardStep;
    cocos2d::ccColor3B tab;
    cocos2d::ccColor3B dim;
    cocos2d::ccColor3B knob;
    cocos2d::ccColor3B onAccent;
    cocos2d::ccColor3B danger;
    unsigned char panelOp;
    unsigned char cardOp;
    unsigned char borderOp;
    unsigned char dimOp;
    bool glass;
    bool shine;
    char const* font;
    float textScale;
    int borderW;
    int cardStyle;
};

Palette const& pal();
void rebuildPalette();
cocos2d::ccColor3B unpackColor(int value);
int packColor(int r, int g, int b);
void applyPreset(int index);
char const* themeName();
void randomizeColors();
void saveSlot(int slot);
bool slotUsed(int slot);
bool loadSlot(int slot);
std::string exportTheme();
bool importTheme(std::string const& text);

}
