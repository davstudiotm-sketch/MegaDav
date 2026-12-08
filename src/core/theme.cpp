#include "theme.hpp"
#include "state.hpp"
#include "lang.hpp"
#include <algorithm>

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
    { "Snow",    0x2D6BFF, 0xF2F4F8, 0x1A1D26 }
};

namespace {

Palette current{};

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
}

void applyPreset(int index) {
    auto& s = state();
    index = std::clamp(index, 0, PRESET_COUNT - 1);
    s.theme = index;
    s.accent = PRESETS[index].accent;
    s.panel = PRESETS[index].panel;
    s.ink = PRESETS[index].ink;
}

char const* themeName() {
    int const theme = state().theme;
    if (theme < 0 || theme >= PRESET_COUNT) {
        return tr(Text::Custom);
    }
    return PRESETS[theme].name;
}

}
