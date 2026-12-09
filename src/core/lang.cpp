#include "lang.hpp"
#include "state.hpp"

namespace megadav {

namespace {

struct Pair {
    char const* en;
    char const* es;
};

constexpr Pair TEXTS[] = {
#define MEGADAV_ROW(name, en, es) { en, es },
    MEGADAV_TEXTS(MEGADAV_ROW)
#undef MEGADAV_ROW
};

constexpr Pair STEP_TITLES[TUTORIAL_STEPS] = {
    { "Welcome", "Bienvenido" },
    { "Hacks", "Trucos" },
    { "Assists", "Asistentes" },
    { "Speed", "Velocidad" },
    { "Visual", "Visual" },
    { "Stay safe", "Mantente seguro" }
};

constexpr Pair STEP_BODIES[TUTORIAL_STEPS] = {
    { "MegaDav is your control deck.\nOpen it with the white D button in the\nmain menu or in the pause menu.",
      "MegaDav es tu panel de control.\nAbrelo con el boton blanco D del menu\nprincipal o del menu de pausa." },
    { "Tap a card to switch a hack on or off.\nThe gear on a card opens its own\nsettings page.",
      "Toca una tarjeta para activar un truco.\nLa tuerca de una tarjeta abre su\npagina de ajustes." },
    { "Spam Assist pulses the jump button at\nyour CPS, per game mode. Click Assist\ntrims every tap to a tick limit.",
      "Spam Assist pulsa el salto a tus CPS,\npor modo de juego. Click Assist\nrecorta cada toque a un limite de ticks." },
    { "Slow down or speed up the game with\nthe stepper, the slider or a preset.\nTPS Bypass and Frame Extrapolation live here too.",
      "Frena o acelera el juego con los\nbotones, la barra o un preajuste.\nAqui estan tambien TPS libres y la Extrapolacion." },
    { "Pick a theme, mix your own colors, save\nthem in slots or change the layout, font\nand launcher. Counters live here too.",
      "Elige un tema, mezcla tus colores, guardalos\nen ranuras o cambia el diseno, la fuente\ny el boton. Aqui estan los contadores." },
    { "Auto Safe turns on safe mode while\nany cheat is active, so your stats\nand records stay clean.",
      "Seguro auto activa el modo seguro\nmientras haya un truco activo, asi\ntus datos y records quedan limpios." }
};

constexpr int STEP_TABS[TUTORIAL_STEPS] = { 0, 0, 1, 2, 3, 0 };

char const* pick(Pair const& pair) {
    return state().english ? pair.en : pair.es;
}

}

char const* tr(Text text) {
    return pick(TEXTS[static_cast<int>(text)]);
}

char const* tutorialTitle(int step) {
    return pick(STEP_TITLES[step]);
}

char const* tutorialBody(int step) {
    return pick(STEP_BODIES[step]);
}

int tutorialTab(int step) {
    return STEP_TABS[step];
}

}
