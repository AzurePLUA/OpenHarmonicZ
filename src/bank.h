#pragma once
#include <cstdint>
namespace oh {
constexpr int instruments=6, zones=8, frames=256*128;
constexpr const wchar_t* sounds[]={L"Atlas Strings",L"Golden Brass",L"Vesper Choir",L"Prism Glass",L"Silk Pluck",L"Velvet Reed"};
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
