#include "plugin.h"
namespace oh {
HINSTANCE instance;
using namespace std;
using Data=Steinberg_Vst_ProcessData;
using Event=Steinberg_Vst_Event;
using Info=Steinberg_Vst_ParameterInfo;
using Bus=Steinberg_Vst_BusInfo;
using Routing=Steinberg_Vst_RoutingInfo;
using Setup=Steinberg_Vst_ProcessSetup;
using Context=Steinberg_FUnknown;

// Each interface has its own vtable pointer followed by its owner.
static Plugin* self(void* port) {
    Plugin* p;
    memcpy(&p,static_cast<char*>(port)+sizeof(void*),sizeof p);
    return p;
}
static Result query(void* port,const ID iid,void** obj) {
    auto p=self(port);
    *obj=nullptr;
    if(same(iid,Steinberg_FUnknown_iid)||same(iid,Steinberg_IPluginBase_iid)||
        same(iid,Steinberg_Vst_IComponent_iid)) *obj=&p->component;
    else if(same(iid,Steinberg_Vst_IAudioProcessor_iid)) *obj=&p->processor;
    else if(same(iid,Steinberg_Vst_IEditController_iid)) *obj=&p->controller;
    else if(same(iid,Steinberg_Vst_IMidiMapping_iid)) *obj=&p->midi;
    if(!*obj) return unknown;
    ++p->refs;
    return ok;
}
static U retain(void* port){return ++self(port)->refs;}
static U drop(void* port){auto p=self(port); U left=--p->refs; if(!left) delete p; return left;}
static Result init(void*,Context*){return ok;}
static Result terminatePlugin(void* port){self(port)->setHost(nullptr);return ok;}
struct State { U tag=0x314D484F; Values values; };
static Result save(void* port,Stream* s){
    if(!s) return no;
    State st; st.values=self(port)->snapshot(); st.values[Pedal]=0; st.values[Bend]=.5f;
    int n=0;
    return s->lpVtbl->write(s,&st,sizeof st,&n)==ok&&n==sizeof st?ok:no;
}
static Result load(void* port,Stream* s){
    if(!s) return no;
    State st; int n=0;
    if(s->lpVtbl->read(s,&st,sizeof st,&n)!=ok||n!=sizeof st||st.tag!=State{}.tag) return no;
    for(float v:st.values) if(!isfinite(v)||v<0||v>1) return no;
    for(int i=0;i<Count;i++) self(port)->set(i,st.values[i]);
    return ok;
}
static int buses(void*,int type,int dir){return (type==0&&dir==1)||(type==1&&dir==0);}
static void string128(char16_t* dst,const wchar_t* src){
    static_assert(sizeof(wchar_t)==sizeof(char16_t));
    memcpy(dst,src,(min<size_t>(127,wcslen(src)))*2);
    dst[min<size_t>(127,wcslen(src))]=0;
}
static Steinberg_Vst_IComponentVtbl componentTable{
    query,retain,drop,init,terminatePlugin,
    [](void*,ID){return no;},[](void*,int){return ok;},buses,
    [](void*,int type,int dir,int i,Bus* b){
        if(i||!buses(nullptr,type,dir)) return no;
        *b={};b->mediaType=type; b->direction=dir;b->channelCount=type?16:2;b->flags=1;
        string128(b->name,type?L"MIDI In":L"Stereo Out");return ok;
    },
    [](void*,Routing*,Routing*){return no;},
    [](void*,int t,int d,int i,Byte){return !i&&buses(nullptr,t,d)?ok:no;},
    [](void* port,Byte active){
        auto p=self(port);
        if(active) p->engine.reset(p->rate);
        p->display.active=0;p->display.position=-1;p->display.root=-1;p->display.peak=0;
        return ok;
    },load,save
};
static Result process(void* port,Data* d){
    auto p=self(port);
    if(auto list=d->inputParameterChanges){
        int n=list->lpVtbl->getParameterCount(list);
        for(int i=0;i<n;i++){
            auto q=list->lpVtbl->getParameterData(list,i);
            if(!q) continue;
            int last=q->lpVtbl->getPointCount(q)-1,offset;
            double value;
            if(last>=0 && q->lpVtbl->getPoint(q,last,&offset,&value)==ok)
                p->set(q->lpVtbl->getParameterId(q),value);
        }
    }
    if(auto ctx=d->processContext; ctx&&(ctx->state&1024)&&ctx->tempo>=1&&ctx->tempo<=1000)
        p->engine.tempo=float(ctx->tempo);
    auto list=d->inputEvents;
    int events=list?list->lpVtbl->getEventCount(list):0;
    const auto controls=p->snapshot();
    float** out=nullptr;
    if(d->numOutputs && d->outputs && d->outputs->numChannels==2 && !d->symbolicSampleSize){
        out=d->outputs->Steinberg_Vst_AudioBusBuffers_channelBuffers32;
        d->outputs->silenceFlags=0;
    }
    auto csr=_mm_getcsr();_mm_setcsr(csr|0x8040);
    int pos=0;
    auto until=[&](int to){
        if(out&&out[0]&&out[1]&&to>pos)
            p->engine.render(out[0]+pos,out[1]+pos,to-pos,controls,p->display);
        pos=to;
    };
    for(int i=0;i<events;i++){
        Event e{};
        if(list->lpVtbl->getEvent(list,i,&e)!=ok) continue;
        until(clamp(e.sampleOffset,pos,d->numSamples));
        if(e.type==0){auto& a=e.Steinberg_Vst_Event_noteOn;p->engine.start(a.pitch,a.velocity,a.noteId,a.channel,controls[Playing]>.5f);}
        if(e.type==1){auto& a=e.Steinberg_Vst_Event_noteOff;p->engine.stop(a.pitch,a.noteId,a.channel);}
    }
    until(d->numSamples);
    _mm_setcsr(csr);
    return ok;
}
static Steinberg_Vst_IAudioProcessorVtbl audioTable{
    query,retain,drop,
    [](void*,Arr*,int ni,Arr* o,int n){return !ni&&n==1&&o&&*o==3?ok:no;},
    [](void*,int dir,int i,Arr* a){if(dir!=1||i)return no;*a=3;return ok;},
    [](void*,int size){return size==0?ok:no;},
    [](void*){return 0u;},
    [](void* port,Setup* setup){
        if(setup->symbolicSampleSize||!(setup->sampleRate>=8000&&setup->sampleRate<=768000)) return no;
        self(port)->rate=float(setup->sampleRate);return ok;
    },
    [](void* port,Byte on){
        if(!on){
            auto p=self(port);
            p->engine.silence();
            p->display.position=-1;p->display.root=-1;p->display.active=0;p->display.peak=0;
        }
        return ok;
    },process,
    [](void* port){return U(self(port)->rate*18);}
};
static Result parameterInfo(void*,int i,Info* info){
    if(i<0||i>=Count)return no;
    static const auto defaults=preset(0);
    *info={};info->id=i;info->stepCount=step(i);info->defaultNormalizedValue=defaults[i];
    info->flags=i==Patch?0:1;
    wchar_t name[64];
    if(i>=Nodes) swprintf_s(name,L"Stage %d Voice %02d",(i-Nodes)/branches+1,(i-Nodes)%branches+1);
    else wcscpy_s(name,labels[i]);
    string128(info->title,name);string128(info->shortTitle,name);
    return ok;
}
static Steinberg_Vst_IEditControllerVtbl editTable{
    query,retain,drop,init,terminatePlugin,
    [](void*,Stream*){return ok;},[](void*,Stream*){return no;},[](void*,Stream*){return no;},
    [](void*){return int(Count);},parameterInfo,
    [](void*,U id,double v,char16_t* s){
        if(id>=Count||!isfinite(v))return no;
        wchar_t buf[128]; format(id,float(clamp(v,0.,1.)),buf);string128(s,buf);return ok;
    },
    [](void*,U,char16_t*,double*){return no;},
    [](void*,U id,double v){return id>=Nodes?v*60-24:step(id)?v*step(id):v;},
    [](void*,U id,double v){return id>=Nodes?(v+24)/60:step(id)?v/step(id):v;},
    [](void* port,U id){return id<Count?double(self(port)->params[id].load()):0.;},
    [](void* port,U id,double v){return self(port)->set(id,v);},
    [](void* port,Handler* h){self(port)->setHost(h);return ok;},
    [](void* port,const char* name){return name&&!strcmp(name,"editor")?makeView(self(port)):nullptr;}
};
static Steinberg_Vst_IMidiMappingVtbl midiTable{
    query,retain,drop,
    [](void*,int bus,short,short cc,U* id){
        if(bus) return no;
        if(cc==1)*id=Growth;else if(cc==129)*id=Bend;else if(cc==64)*id=Pedal;else return no;
        return ok;
    }
};
Plugin::Plugin():component{{&componentTable},this},processor{{&audioTable},this},
    controller{{&editTable},this},midi{{&midiTable},this}{
    auto res=FindResourceW(instance,MAKEINTRESOURCEW(101),RT_RCDATA);
    if(res&&SizeofResource(instance,res)==sizeof(Bank))
        engine.bank=static_cast<const Bank*>(LockResource(LoadResource(instance,res)));
    auto v=preset(0);
    for(int i=0;i<Count;i++)params[i]=v[i];
}

static atomic<U> factoryRefs{1};
static Steinberg_IPluginFactory2Vtbl factoryTable{
    [](void* f,const ID iid,void** obj){
        *obj=nullptr;
        if(!same(iid,Steinberg_FUnknown_iid)&&!same(iid,Steinberg_IPluginFactory_iid)&&
           !same(iid,Steinberg_IPluginFactory2_iid)) return unknown;
        *obj=f; ++factoryRefs;return ok;
    },
    [](void*){return ++factoryRefs;},[](void*){return --factoryRefs;},
    [](void*,Steinberg_PFactoryInfo* info){*info={};strcpy_s(info->vendor,"OpenHarmonicZ");return ok;},
    [](void*){return 1;},
    [](void*,int i,Steinberg_PClassInfo* c){
        if(i)return no;*c={};memcpy(c->cid,classId,16);c->cardinality=INT_MAX;
        strcpy_s(c->category,"Audio Module Class");strcpy_s(c->name,"OpenHarmonic");return ok;
    },
    [](void*,const char* cid,const char* iid,void** obj){
        *obj=nullptr;if(!same(cid,classId))return unknown;
        auto p=new(nothrow) Plugin;
        if(!p)return no;
        auto result=query(&p->component,iid,obj);p->drop();return result;
    },
    [](void*,int i,Steinberg_PClassInfo2* c){
        if(i)return no;*c={};memcpy(c->cid,classId,16);c->cardinality=INT_MAX;
        strcpy_s(c->category,"Audio Module Class");strcpy_s(c->name,"OpenHarmonic");
        strcpy_s(c->vendor,"OpenHarmonicZ");strcpy_s(c->subCategories,"Instrument|Synth");
        strcpy_s(c->version,"0.2.0");strcpy_s(c->sdkVersion,"VST 3.8.0");return ok;
    }
};
static Steinberg_IPluginFactory2 factory{&factoryTable};
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD event,LPVOID){
    if(event==DLL_PROCESS_ATTACH) oh::instance=h;
    return TRUE;
}
extern "C" __declspec(dllexport) bool InitDll(){return true;}
extern "C" __declspec(dllexport) bool ExitDll(){return true;}
extern "C" __declspec(dllexport) Steinberg_IPluginFactory2* GetPluginFactory(){
    ++oh::factoryRefs;return &oh::factory;
}
