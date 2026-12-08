#pragma once

#include <Geode/Geode.hpp>

namespace megadav {

constexpr int PRESET_COUNT = 12;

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
};

Palette const& pal();
void rebuildPalette();
cocos2d::ccColor3B unpackColor(int value);
int packColor(int r, int g, int b);
void applyPreset(int index);
char const* themeName();

}
