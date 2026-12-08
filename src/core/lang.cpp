#include "lang.hpp"
#include "state.hpp"

namespace megadav {

namespace {

struct Pair {
    char const* en;
    char const* es;
};

constexpr Pair TEXTS[] = {
    { "MegaDav", "MegaDav" },
    { "Hacks", "Trucos" },
    { "Assists", "Asistentes" },
    { "Speed", "Velocidad" },
    { "Config", "Ajustes" },
    { "NoClip", "NoClip" },
    { "Player 1", "Jugador 1" },
    { "Player 2", "Jugador 2" },
    { "Safe Mode", "Modo seguro" },
    { "Auto Safe", "Seguro auto" },
    { "Speed", "Velocidad" },
    { "FPS Unlock", "FPS libres" },
    { "Spam Assist", "Spam Assist" },
    { "Spam CPS", "CPS de spam" },
    { "Hold %", "Mantener %" },
    { "Click Assist", "Click Assist" },
    { "Tap Ticks", "Ticks de toque" },
    { "Language", "Idioma" },
    { "English", "Espanol" },
    { "Replay Tutorial", "Ver tutorial" },
    { "ON", "ACTIVO" },
    { "OFF", "APAGADO" },
    { "Tap a card to change it. Tap outside to close.", "Toca una tarjeta para cambiarla. Toca fuera para cerrar." },
    { "SAFE MODE", "MODO SEGURO" },
    { "Next", "Sig." },
    { "Back", "Atras" },
    { "Skip", "Saltar" },
    { "Done", "Listo" },
    { "v1.0.0  DavStudio", "v1.0.0  DavStudio" }
};

static_assert(sizeof(TEXTS) / sizeof(TEXTS[0]) == static_cast<int>(Text::Count));

constexpr Pair STEP_TITLES[TUTORIAL_STEPS] = {
    { "Welcome", "Bienvenido" },
    { "Hacks", "Trucos" },
    { "Assists", "Asistentes" },
    { "Speed", "Velocidad" },
    { "Stay safe", "Mantente seguro" }
};

constexpr Pair STEP_BODIES[TUTORIAL_STEPS] = {
    { "MegaDav is your control deck.\nOpen it with the MD button in the\nmain menu or in the pause menu.",
      "MegaDav es tu panel de control.\nAbrelo con el boton MD del menu\nprincipal o del menu de pausa." },
    { "NoClip lets you pass through hazards.\nSafe Mode stops progress from saving.\nTap a card to switch it.",
      "NoClip te deja atravesar peligros.\nEl modo seguro evita guardar progreso.\nToca una tarjeta para cambiarla." },
    { "Hold the jump button and Spam Assist\npulses it at your CPS.\nClick Assist trims each tap short.",
      "Manten el boton de salto y Spam Assist\nlo pulsa a tus CPS.\nClick Assist recorta cada toque." },
    { "Slow down or speed up the game and\nunlock the FPS cap.\nUse the - and + buttons to tune it.",
      "Frena o acelera el juego y libera\nel limite de FPS.\nUsa los botones - y + para ajustarlo." },
    { "Auto Safe turns on safe mode while\nany cheat is active, so your stats\nand records stay clean.",
      "Seguro auto activa el modo seguro\nmientras haya un truco activo, asi\ntus datos y records quedan limpios." }
};

constexpr int STEP_TABS[TUTORIAL_STEPS] = { 0, 0, 1, 2, 0 };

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
