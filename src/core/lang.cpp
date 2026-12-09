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
    { "Mods", "Mods" },
    { "Click Assist", "Click Assist" },
    { "Personalize", "Personaliza" },
    { "Settings", "Ajustes" },
    { "Stay safe", "Mantente seguro" }
};

constexpr Pair STEP_BODIES[TUTORIAL_STEPS] = {
    { "MegaDav is your control deck.\nOpen it with the white D button in the\nmain menu or in the pause menu.",
      "MegaDav es tu panel de control.\nAbrelo con el boton blanco D del menu\nprincipal o del menu de pausa." },
    { "Tap a card to switch a hack on or off.\nThe gear on a card opens its own\nsettings page.",
      "Toca una tarjeta para activar un truco.\nLa tuerca de una tarjeta abre su\npagina de ajustes." },
    { "Click Assist trims every tap to a\nchosen physics tick limit. Open its\nsettings to tune each mode.",
      "Click Assist ajusta cada toque a un\nlimite de ticks. Abre sus ajustes\npara configurar cada modo." },
    { "Your gameplay modules, movement\noptions and visual controls live in\nthe Mods section.",
      "Tus modulos de juego, movimiento\ny controles visuales estan en\nla seccion Mods." },
    { "Use the settings pages to personalize\nthe panel, themes, launcher and HUD.\nSwitch between English and Spanish.",
      "Personaliza el panel, los temas, el\nboton y el HUD desde sus ajustes.\nCambia entre ingles y espanol." },
    { "Auto Safe turns on safe mode while\nany cheat is active, so your stats\nand records stay clean.",
      "Seguro auto activa el modo seguro\nmientras haya un truco activo, asi\ntus datos y records quedan limpios." }
};

constexpr int STEP_TABS[TUTORIAL_STEPS] = { 0, 0, 1, 0, 0, 0 };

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
