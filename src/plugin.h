#pragma once
#include <windows.h>
#include "vst3_c_api.h"
#include "synth.h"

namespace oh {
using Result=Steinberg_tresult;
using ID=Steinberg_TUID;
using Stream=Steinberg_IBStream;
using Handler=Steinberg_Vst_IComponentHandler;
using View=Steinberg_IPlugView;
using RectI=Steinberg_ViewRect;
using Arr=Steinberg_Vst_SpeakerArrangement;
using Byte=Steinberg_TBool;
using U=uint32_t;
constexpr Result ok=0,no=1,unknown=Steinberg_kNoInterface;
inline bool same(const char* a,const char* b){return !memcmp(a,b,16);}
inline const ID classId=SMTG_INLINE_UID(0x7E6FCC1A,0xF2C143D2,0x86AE4E42,0x5A9D41D3);
extern HINSTANCE instance;

struct Plugin;
template<class Interface> struct Port {
    Interface api;
    Plugin* owner;
};
struct Plugin {
    std::atomic<U> refs{1};
    Port<Steinberg_Vst_IComponent> component;
    Port<Steinberg_Vst_IAudioProcessor> processor;
    Port<Steinberg_Vst_IEditController> controller;
    Port<Steinberg_Vst_IMidiMapping> midi;
    Handler* host=nullptr;
    Params params{};
    Display display;
    Synth engine;
    float rate=48000;
    Plugin();
    void setHost(Handler* h){
        if(h) h->lpVtbl->addRef(h);
        if(host) host->lpVtbl->release(host);
        host=h;
    }
    ~Plugin(){setHost(nullptr);}
    void drop(){if(!--refs) delete this;}
    Values snapshot()const {
        Values v;
        for(int i=0;i<Count;i++) v[i]=params[i].load(std::memory_order_relaxed);
        return v;
    }
    Result set(U id,double v){
        if(id>=Count||!std::isfinite(v)) return no;
        float x=float(std::clamp(v,0.,1.));
        params[id]=step(id)?indexOf(id,x)/float(step(id)):x;
        return ok;
    }
    void begin(int id){if(host) host->lpVtbl->beginEdit(host,id);}
    void edit(int id,float v){
        set(id,v);
        if(host) host->lpVtbl->performEdit(host,id,params[id]);
    }
    void end(int id){if(host) host->lpVtbl->endEdit(host,id);}
    void change(int id,float v){begin(id);edit(id,v);end(id);}
};
View* makeView(Plugin*);
} // namespace oh
