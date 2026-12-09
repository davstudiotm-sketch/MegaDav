#include "theme.hpp"
#include "state.hpp"
#include "lang.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>

using namespace geode::prelude;

namespace megadav {

Preset const PRESETS[PRESET_COUNT] = {
    { "Cyan",    0x00E5FF, 0x0C1024, 0xFFFFFF },
    { "Violet",  0x8B5CF6, 0x120F24, 0xF3EEFF },
    { "Rose",    0xFF5C8A, 0x1E1018, 0xFFEFF4 },
    { "Amber",   0xFFB020, 0x1B150A, 0xFFF4DD },
    { "Mint",    0x2EE6A6, 0x0A1A16, 0xE9FFF6 },
    { "Ocean",   0x3B9BFF, 0x0A1426, 0xEAF4FF },
    { "Crimson", 0xF0364F, 0x1C0E12, 0xFFECEF },
    { "Mono",    0xD0D4DC, 0x14151A, 0xFFFFFF },
    { "Sunset",  0xFF7A45, 0x1D120E, 0xFFF0E8 },
    { "Grape",   0xC04CFF, 0x160D20, 0xF8EBFF },
    { "Lime",    0xA6E22E, 0x12190A, 0xF4FFE0 },
    { "Snow",    0x2D6BFF, 0xF2F4F8, 0x1A1D26 },
    { "Teal",    0x14B8A6, 0x08171A, 0xE6FFFB },
    { "Gold",    0xFACC15, 0x17140A, 0xFFF9DB },
    { "Sakura",  0xF9A8D4, 0x1F1420, 0xFFF0F8 },
    { "Ice",     0x7DD3FC, 0x0B1620, 0xF0F9FF },
    { "Neon",    0x39FF14, 0x050805, 0xE8FFE0 },
    { "Indigo",  0x6366F1, 0x080A1A, 0xEEF0FF },
    { "Coral",   0xFF6F61, 0x1F1211, 0xFFEFEC },
    { "Paper",   0xE11D48, 0xFAF7F2, 0x241C1C }
};

namespace {

Palette current{};

int hsv(float h, float sat, float val) {
    h = h - std::floor(h);
    float const scaled = h * 6.f;
    int const sector = static_cast<int>(scaled);
    float const f = scaled - static_cast<float>(sector);
    float const p = val * (1.f - sat);
    float const q = val * (1.f - sat * f);
    float const t = val * (1.f - sat * (1.f - f));
    float r = val;
    float g = t;
    float b = p;
    switch (sector % 6) {
        case 1: r = q; g = val; b = p; break;
        case 2: r = p; g = val; b = t; break;
        case 3: r = p; g = q; b = val; break;
        case 4: r = t; g = p; b = val; break;
        case 5: r = val; g = p; b = q; break;
        default: break;
    }
    return packColor(static_cast<int>(r * 255.f + .5f), static_cast<int>(g * 255.f + .5f), static_cast<int>(b * 255.f + .5f));
}

ccColor3B mix(ccColor3B a, ccColor3B b, float t) {
    auto lerp = [t](int x, int y) {
        return static_cast<GLubyte>(std::clamp(static_cast<int>(x + (y - x) * t + .5f), 0, 255));
    };
    return ccColor3B{ lerp(a.r, b.r), lerp(a.g, b.g), lerp(a.b, b.b) };
}

int luma(ccColor3B c) {
    return (c.r * 299 + c.g * 587 + c.b * 114) / 1000;
}

}

ccColor3B unpackColor(int value) {
    return ccColor3B{
        static_cast<GLubyte>((value >> 16) & 0xFF),
        static_cast<GLubyte>((value >> 8) & 0xFF),
        static_cast<GLubyte>(value & 0xFF)
    };
}

int packColor(int r, int g, int b) {
    return (std::clamp(r, 0, 255) << 16) | (std::clamp(g, 0, 255) << 8) | std::clamp(b, 0, 255);
}

Palette const& pal() {
    return current;
}

void rebuildPalette() {
    auto const& s = state();
    auto& p = current;
    p.accent = unpackColor(s.accent);
    p.panel = unpackColor(s.panel);
    p.ink = unpackColor(s.ink);
    p.card = mix(p.panel, p.ink, .10f);
    p.cardOn = mix(p.panel, p.accent, .45f);
    p.cardStep = mix(p.panel, p.ink, .06f);
    p.tab = mix(p.panel, p.ink, .14f);
    p.dim = mix(p.ink, p.panel, .45f);
    p.knob = mix(p.panel, p.ink, .32f);
    p.onAccent = luma(p.accent) > 150 ? ccColor3B{ 10, 12, 22 } : ccColor3B{ 255, 255, 255 };
    p.danger = ccColor3B{ 205, 62, 88 };
    p.glass = s.glass;
    p.shine = s.glass && s.glassShine;
    p.panelOp = s.glass ? static_cast<unsigned char>(s.glassOpacity * 255 / 100) : 255;
    p.cardOp = s.glass ? static_cast<unsigned char>(std::min(255, 60 + s.glassOpacity * 12 / 10)) : 255;
    p.borderOp = s.glass ? 90 : 255;
    p.dimOp = static_cast<unsigned char>(s.dim * 255 / 100);
    p.font = s.fontStyle == 1 ? "chatFont.fnt" : "bigFont.fnt";
    p.textScale = static_cast<float>(s.textScale) / 100.f;
    p.borderW = s.borderWidth;
    p.cardStyle = s.cardStyle;
}

void applyPreset(int index) {
    auto& s = state();
    index = std::clamp(index, 0, PRESET_COUNT - 1);
    s.theme = index;
    s.accent = PRESETS[index].accent;
    s.panel = PRESETS[index].panel;
    s.ink = PRESETS[index].ink;
}

void randomizeColors() {
    static std::mt19937 engine{ std::random_device{}() };
    std::uniform_real_distribution<float> unit(0.f, 1.f);
    auto& s = state();
    float const hue = unit(engine);
    bool const light = unit(engine) < .18f;
    s.accent = hsv(hue, .6f + unit(engine) * .35f, light ? .75f + unit(engine) * .15f : .85f + unit(engine) * .15f);
    if (light) {
        s.panel = hsv(hue + .02f, .05f + unit(engine) * .06f, .95f + unit(engine) * .04f);
        s.ink = hsv(hue, .3f, .13f);
    }
    else {
        s.panel = hsv(hue + .03f, .35f + unit(engine) * .35f, .08f + unit(engine) * .08f);
        s.ink = hsv(hue, .06f, .98f);
    }
    s.theme = -1;
}

void saveSlot(int slot) {
    if (slot < 0 || slot >= THEME_SLOTS) {
        return;
    }
    auto& s = state();
    s.slotAccent[slot] = s.accent;
    s.slotPanel[slot] = s.panel;
    s.slotInk[slot] = s.ink;
}

bool slotUsed(int slot) {
    return slot >= 0 && slot < THEME_SLOTS && state().slotAccent[slot] >= 0;
}

bool loadSlot(int slot) {
    if (!slotUsed(slot)) {
        return false;
    }
    auto& s = state();
    s.accent = s.slotAccent[slot];
    s.panel = s.slotPanel[slot] >= 0 ? s.slotPanel[slot] : s.panel;
    s.ink = s.slotInk[slot] >= 0 ? s.slotInk[slot] : s.ink;
    s.theme = -1;
    return true;
}

std::string exportTheme() {
    auto const& s = state();
    char buffer[48];
    std::snprintf(buffer, sizeof(buffer), "MD1-%06X-%06X-%06X", s.accent & 0xFFFFFF, s.panel & 0xFFFFFF, s.ink & 0xFFFFFF);
    return buffer;
}

bool importTheme(std::string const& text) {
    auto const at = text.find("MD1-");
    if (at == std::string::npos) {
        return false;
    }
    unsigned int accent = 0;
    unsigned int panel = 0;
    unsigned int ink = 0;
    if (std::sscanf(text.c_str() + at, "MD1-%6x-%6x-%6x", &accent, &panel, &ink) != 3) {
        return false;
    }
    auto& s = state();
    s.accent = static_cast<int>(accent & 0xFFFFFF);
    s.panel = static_cast<int>(panel & 0xFFFFFF);
    s.ink = static_cast<int>(ink & 0xFFFFFF);
    s.theme = -1;
    return true;
}

char const* themeName() {
    int const theme = state().theme;
    if (theme < 0 || theme >= PRESET_COUNT) {
        return tr(Text::Custom);
    }
    return PRESETS[theme].name;
}

}
