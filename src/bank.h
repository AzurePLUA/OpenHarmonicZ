#pragma once
#include <cstdint>
namespace oh {
constexpr int zones=8, frames=256*128;
// FL saves a normalized value. Keep the original six instruments at
// 0, .2, .4, .6, .8 and 1, filling only the gaps between them.
enum Sound {
    Atlas, Cello, Viola, Flute, Bassoon,
    Golden, Trumpet, Horn, Drawbars, Pipes,
    Vesper, Voices, Aurora, Square, Saw,
    Prism, Felt, Tines, Celesta, Vibes,
    Silk, Nylon, Harp, Marimba, Bass,
    Velvet, instruments
};
constexpr const wchar_t* sounds[]={
    L"Atlas Strings",L"Rosin Cello",L"Chamber Viola",L"Silver Flute",L"Wooden Bassoon",
    L"Golden Brass",L"Muted Trumpet",L"French Horn",L"Drawbar Organ",L"Cathedral Pipes",
    L"Vesper Choir",L"Lunar Voices",L"Aurora Pad",L"Hollow Square",L"Neon Saw",
    L"Prism Glass",L"Felt Piano",L"Tine Piano",L"Celesta",L"Vibraphone",
    L"Silk Pluck",L"Nylon Guitar",L"Concert Harp",L"Bamboo Marimba",L"Fretless Bass",
    L"Velvet Reed"
};
static_assert(sizeof sounds/sizeof *sounds==instruments);
static_assert(Atlas==0&&Golden==5&&Vesper==10&&Prism==15&&Silk==20&&Velvet==25&&instruments==26);
struct Bank {
    int16_t pcm[instruments][zones][frames+1];
    float read(int k,int z,float phase)const {
        float pos=phase*256;
        int i=int(pos);
        const auto* w=pcm[k][z];
        return (w[i]+(w[i+1]-w[i])*(pos-i))*(1.f/10500);
    }
};
} // namespace oh
