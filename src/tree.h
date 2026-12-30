#pragma once
#include "bank.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cwchar>
#include <cstdint>

namespace oh {
constexpr int branches=12, stages=8, voices=8;
enum Param { Growth, Length, Slide, Radiance, Drift, Width, Space, Attack, Release, Level,
             Clock, Bend, Pedal, Patch, Playing, Instrument, Blend, Nodes, Count=Nodes+branches*stages };
constexpr int node(int stage,int branch) { return Nodes+(stage-1)*branches+branch; }
using Values=std::array<float,Count>;
using Params=std::array<std::atomic<float>,Count>;
constexpr const wchar_t* labels[]={L"Growth",L"Length",L"Glide",L"Radiance",L"Drift",L"Width",L"Space",L"Attack",L"Release",L"Output",L"Clock",L"Pitch bend",L"Sustain",L"Scene",L"Play mode",L"Instrument",L"Sample mix"};
constexpr const wchar_t* modes[]={L"Once",L"Cycle",L"Wheel"};
constexpr int scenes=5;
constexpr const wchar_t* titles[]={L"Cathedral Bloom",L"Solar Fanfare",L"Glass Orchard",L"Event Horizon",L"Slow Aurora"};
constexpr int beats[]={2,4,8,12,16,24,32,48,64};
inline int step(int id) {return id==Instrument?instruments-1:id>=Nodes?60:id==Length?8:id==Clock?2:id==Patch?scenes-1:(id==Pedal||id==Playing)?1:0;}
inline int indexOf(int id,float v){return int(v*step(id)+.5f);}
inline float normPitch(int p){return (p+24)/60.f;}
inline int pitch(float v){return int(v*60+.5f)-24;}
inline int duration(float v){return beats[indexOf(Length,v)];}
inline float attack(float v){return .008f+v*v*3.f;}
inline float release(float v){return .06f+v*v*8.f;}
inline float db(float v){return 36*v-30;}
inline void format(int id,float v,wchar_t* out,size_t n=128) {
    if(id>=Nodes) swprintf_s(out,n,L"%+d st",pitch(v));
    else if(id==Length) swprintf_s(out,n,L"%d beats",duration(v));
    else if(id==Clock) wcscpy_s(out,n,modes[indexOf(id,v)]);
    else if(id==Instrument) wcscpy_s(out,n,sounds[indexOf(id,v)]);
    else if(id==Playing) wcscpy_s(out,n,v>.5f?L"Poly":L"Legato");
    else if(id==Patch) wcscpy_s(out,n,titles[indexOf(id,v)]);
    else if(id==Bend) swprintf_s(out,n,L"%+.2f st",v*4-2);
    else if(id==Attack||id==Release) swprintf_s(out,n,L"%.2f s",id==Attack?attack(v):release(v));
    else if(id==Level) swprintf_s(out,n,L"%+.1f dB",db(v));
    else swprintf_s(out,n,L"%d%%",int(100*v+.5f));
}

inline int voiceChord(const Values& p,int s,int b,int root,bool minor) {
    int v=0;
    constexpr int anchors[]={-12,-7,-3,0,3,7,10,13,16,19,22,26};
    int third=minor?3:4;
    int goal=anchors[b];
    if(b==0) v=root-12-(root>6?12:0);
    else {
        int best=1000;
        for(int x=-12;x<=30;x++){
            int rel=(x-root+36)%12;
            if(rel!=0&&rel!=third&&rel!=7) continue;
            int cost=3*std::abs(x-goal);
            if(s>1) cost+=2*std::abs(x-pitch(p[node(s-1,b)]));
            if(cost<best){v=x;best=cost;}
        }
    }
    return v;
}

// Shared pitches are coincident paths. Each column gives every oscillator
// an independent destination, so voices may reunite and split again.
inline Values preset(int k) {
    static constexpr int tree[stages][branches]={
     {-12,-12,-12,-5,-5,0,0,4,4,7,7,7},
     {-12,-12,-12,-5,-5,0,0,4,4,7,7,7},
     {-17,-17,-12,-5,-5,0,0,3,3,7,7,7},
     {-17,-12,-12,-5,0,0,0,3,7,7,10,10},
     {-19,-12,-12,-5,0,0,0,3,7,10,14,17},
     {-19,-12,-12,-5,0,0,3,7,7,12,15,19},
     {-19,-12,-5,-5,0,0,3,7,10,14,19,22},
     {-24,-12,-5,0,0,2,3,7,12,14,19,24}};
    static constexpr float settings[scenes][10]={
      {0,.75f,.48f,.79f,.41f,.88f,.51f,.24f,.52f,.70f},
      {0,.25f,.33f,.87f,.32f,.78f,.32f,.08f,.33f,.65f},
      {0,.50f,.77f,.28f,.19f,.96f,.68f,.35f,.72f,.70f},
      {0,.75f,.91f,.73f,.69f,.82f,.63f,.41f,.56f,.63f},
      {0,.75f,.98f,.42f,.47f,.94f,.70f,.52f,.77f,.68f}};
    Values p{};
    std::copy_n(settings[k],10,p.begin());
    p[Clock]=k==4?.5f:0;
    constexpr Sound sceneSounds[]={Atlas,Golden,Prism,Velvet,Vesper};
    p[Instrument]=sceneSounds[k]/float(instruments-1);p[Blend]=.7f;
    p[Bend]=.5f; p[Patch]=k/float(scenes-1);
    for(int s=1;s<=stages;s++) for(int b=0;b<branches;b++) {
        int v=tree[s-1][b];
        int pc=(v+24)%12;
        if(k==0||k==1||k==4) {
            // Voice leading balances proximity to the previous note and desired register.
            constexpr int roots[][8]={{0,5,8,3,-2,5,7,0},{0,7,9,5,2,9,7,0},{0,-3,2,5,0,7,5,0}};
            constexpr bool minor[][8]={{1,1,0,0,0,1,0,1},{0,0,1,0,1,1,0,0},{1,0,1,0,1,1,0,1}};
            int row=k==4?2:k;
            v=voiceChord(p,s,b,roots[row][s-1],minor[row][s-1]);
        }
        if(k==2) { if(pc==3||pc==4) v-=pc-2; if(b>=8 && s>=4) v+=12; }
        if(k==3) { v=-v; if(pc==4) v++; if(s==5) v=0; }
        p[node(s,b)]=normPitch(v);
    }
    return p;
}
inline float path(const Values& p,int b,float t) {
    float x=t*stages;
    int s=std::min(stages-1,int(x));
    float a=s?float(pitch(p[node(s,b)])):0.f;
    float z=float(pitch(p[node(s+1,b)]));
    float span=.09f+.91f*p[Slide];
    float u=std::clamp((x-s-1+span)/span,0.f,1.f);
    return a+(z-a)*u*u*(3-2*u);
}
inline float advance(float clock,int mode,float growth) {
    if(mode==2) return growth;
    float u=mode==0?std::min(1.f,clock):1-std::abs(1-std::fmod(clock,2.f));
    return u+(1-u)*growth;
}
struct Display {
    std::atomic<float> position{-1},peak{0},tempo{120};
    std::atomic<int> root{-1},active{0};
    std::atomic<bool> preview{false};
};
} // namespace oh
