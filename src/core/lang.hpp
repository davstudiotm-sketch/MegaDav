#pragma once

namespace megadav {

enum class Text {
    Title,
    TabHacks,
    TabAssist,
    TabSpeed,
    TabConfig,
    NoClip,
    Player1,
    Player2,
    SafeMode,
    AutoSafe,
    Speed,
    Fps,
    Spam,
    SpamCps,
    SpamHold,
    Click,
    ClickTicks,
    Language,
    LanguageName,
    Tutorial,
    On,
    Off,
    Hint,
    Badge,
    Next,
    Back,
    Skip,
    Done,
    Credits,
    Count
};

constexpr int TUTORIAL_STEPS = 5;

char const* tr(Text text);
char const* tutorialTitle(int step);
char const* tutorialBody(int step);
int tutorialTab(int step);

}
