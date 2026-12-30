#pragma once

#include <iterator>

namespace oh {

// Projects store the scene as a fraction. The five original choices
// still land on 0, one quarter, one half, three quarters and 1.
enum SceneId {
    CathedralBloom,
    JoyToTheWorld,
    SilentNight,
    SolarFanfare,
    WeThreeKings,
    GoodKingWenceslas,
    GlassOrchard,
    FurElise,
    OdeToJoy,
    EventHorizon,
    Entertainer,
    Twinkle,
    SlowAurora,
    Gladiators,
    CanCan,
    BlueDanube,
    WilliamTell,
    Bumblebee,
    Barber,
    Trepak,
    Weasel,
    Lacrimosa,
    Toccata,
    Moonlight,
    DiesIrae,
    MountainKing,
    Fifth,
    FuneralMarch,
    Valkyries,
    AuraBoost,
    FinalForm,
    LockedIn,
    Ascended,
    DomainExpansion,
    NegativeAura,
    scenes
};

constexpr const wchar_t* titles[] = {
    L"Cathedral Bloom",
    L"Joy to the World",
    L"Silent Night",
    L"Solar Fanfare",
    L"We Three Kings",
    L"Good King Wenceslas",
    L"Glass Orchard",
    L"F\u00fcr Elise",
    L"Ode to Joy",
    L"Event Horizon",
    L"The Entertainer",
    L"Twinkle Twinkle",
    L"Slow Aurora",
    L"Entry of the Gladiators",
    L"Can Can",
    L"The Blue Danube",
    L"William Tell Overture",
    L"Flight of the Bumblebee",
    L"The Barber of Seville",
    L"Nutcracker Trepak",
    L"Pop Goes the Weasel",
    L"Lacrimosa",
    L"Toccata in D Minor",
    L"Moonlight Sonata",
    L"Verdi Dies Irae",
    L"Hall of the Mountain King",
    L"Beethoven\u2019s Fifth",
    L"Funeral March",
    L"Ride of the Valkyries",
    L"+10000 Aura",
    L"Final Form",
    L"Locked In",
    L"Bro Ascended",
    L"Domain Expansion",
    L"Negative Aura",
};

constexpr bool isSong(int scene) {
    return scene > SlowAurora || scene % 3 != 0;
}

static_assert(CathedralBloom == 0 && SolarFanfare == 3 && GlassOrchard == 6 && EventHorizon == 9 &&
              SlowAurora == 12);

// The old bank used twelfths. Each row starts at one of those saved values.
// Two new slots fit in each gap. The last two spare slots fall back to their
// nearest neighbour and have no menu entry.
// clang-format off
constexpr SceneId sceneSlots[] = {
    CathedralBloom,     Gladiators,       CanCan,
    JoyToTheWorld,      BlueDanube,       WilliamTell,
    SilentNight,        Bumblebee,        Barber,
    SolarFanfare,       Trepak,           Weasel,
    WeThreeKings,       Lacrimosa,        Toccata,
    GoodKingWenceslas,  Moonlight,        DiesIrae,
    GlassOrchard,       MountainKing,     Fifth,
    FurElise,           FuneralMarch,     Valkyries,
    OdeToJoy,           AuraBoost,        FinalForm,
    EventHorizon,       LockedIn,         Ascended,
    Entertainer,        DomainExpansion,  NegativeAura,
    Twinkle,            Twinkle,          SlowAurora,
    SlowAurora,
};
// clang-format on
constexpr int sceneSteps = int(std::size(sceneSlots)) - 1;

constexpr float sceneValue(int scene) {
    if (scene <= SlowAurora) {
        return scene / 12.f;
    }
    for (int slot = 0; slot < sceneSteps; ++slot) {
        if (sceneSlots[slot] == scene) {
            return float(slot) / sceneSteps;
        }
    }
    return 0;
}

inline bool isOriginalSound(int sound) {
    return sound % 5 == 0;
}

// FL saves a normalized value. Keep the original six instruments at
// 0, .2, .4, .6, .8 and 1, filling only the gaps between them.
enum Sound {
    Atlas,
    Cello,
    Viola,
    Flute,
    Bassoon,
    Golden,
    Trumpet,
    Horn,
    Drawbars,
    Pipes,
    Vesper,
    Voices,
    Aurora,
    Square,
    Saw,
    Prism,
    Felt,
    Tines,
    Celesta,
    Vibes,
    Silk,
    Nylon,
    Harp,
    Marimba,
    Bass,
    Velvet,
    instruments
};

constexpr const wchar_t* sounds[] = {
    L"Atlas Strings", L"Rosin Cello",   L"Chamber Viola", L"Silver Flute",   L"Wooden Bassoon",
    L"Golden Brass",  L"Muted Trumpet", L"French Horn",   L"Drawbar Organ",  L"Cathedral Pipes",
    L"Vesper Choir",  L"Lunar Voices",  L"Aurora Pad",    L"Hollow Square",  L"Neon Saw",
    L"Prism Glass",   L"Felt Piano",    L"Tine Piano",    L"Celesta",        L"Vibraphone",
    L"Silk Pluck",    L"Nylon Guitar",  L"Concert Harp",  L"Bamboo Marimba", L"Fretless Bass",
    L"Velvet Reed"};
static_assert(std::size(sounds) == instruments);
static_assert(Atlas == 0 && Golden == 5 && Vesper == 10 && Prism == 15 && Silk == 20 && Velvet == 25 &&
              instruments == 26);

// Struck sounds settle into a quieter sustain so a long tree stays playable.
// At zero sample mix, the main attack knob and oscillator sound are unchanged.
struct Articulation {
    float attackScale = 1, decay = 1, sustain = 1;
};

inline Articulation articulation(int sound) {
    switch (sound) {
        case Felt:
            return {.08f, .72f, .48f};
        case Tines:
            return {.045f, .99f, .51f};
        case Celesta:
            return {.035f, .51f, .45f};
        case Vibes:
            return {.06f, 1.35f, .56f};
        case Marimba:
            return {.025f, .19f, .38f};
        case Nylon:
            return {.045f, .38f, .5f};
        case Harp:
            return {.05f, .85f, .47f};
        case Bass:
            return {.085f, .43f, .69f};
        default:
            return {};
    }
}

} // namespace oh
