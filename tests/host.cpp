#include "plugin.h"
#include <gdiplus.h>
#include <cstdio>
#include <cassert>
#include <vector>
#include <chrono>
#include <psapi.h>
using namespace oh;
using namespace Gdiplus;
using E=Steinberg_Vst_Event;
static E event[32];
static int ne=0;
static Steinberg_Vst_IEventListVtbl events{
    nullptr,nullptr,nullptr,[](void*){return ne;},
    [](void*,int i,E* e){*e=event[i];return ok;},nullptr
};
static void note(int pitch,bool down,int offset=0){
    E& e=event[ne++];e={};e.type=down?0:1;e.sampleOffset=offset;
    if(down){
        auto& a=e.Steinberg_Vst_Event_noteOn;
        a.pitch=short(pitch);a.noteId=pitch;a.velocity=.85f;
    }else{auto& a=e.Steinberg_Vst_Event_noteOff;a.pitch=short(pitch);a.noteId=pitch;}
}
static std::vector<unsigned char> state;
static Steinberg_IBStreamVtbl streamTable{
    nullptr,nullptr,nullptr,
    [](void*,void* data,int n,int* size){if(int(state.size())!=n)return no;memcpy(data,state.data(),n);*size=n;return ok;},
    [](void*,void* data,int n,int* size){state.resize(n);memcpy(state.data(),data,n);*size=n;return ok;},
    nullptr,nullptr
};
static void screen(Steinberg_Vst_IEditController* ctrl){
    auto view=ctrl->lpVtbl->createView(ctrl,"editor");assert(view);
    RectI r;assert(view->lpVtbl->getSize(view,&r)==ok);
    HWND parent=CreateWindowW(L"STATIC",L"Test",WS_POPUP,0,0,r.right,r.bottom,nullptr,nullptr,nullptr,nullptr);
    assert(view->lpVtbl->attached(view,parent,"HWND")==ok);
    HWND w=GetWindow(parent,GW_CHILD);assert(w);
    HDC dc=GetDC(w),mem=CreateCompatibleDC(dc);
    auto bm=CreateCompatibleBitmap(dc,r.right,r.bottom);auto old=SelectObject(mem,bm);
    SendMessage(w,WM_PRINTCLIENT,WPARAM(mem),PRF_CLIENT);SelectObject(mem,old);
    CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
    { Bitmap b(bm,nullptr);assert(b.Save(L"build/tree.png",&png)==Ok); }
    DeleteObject(bm);DeleteDC(mem);ReleaseDC(w,dc);
    assert(view->lpVtbl->removed(view)==ok);view->lpVtbl->release(view);DestroyWindow(parent);
}
static void saveWav(const std::vector<short>& pcm,const char* file="dist/OpenHarmonic.wav"){
    FILE* f=nullptr;fopen_s(&f,file,"wb");assert(f);
    U bytes=U(pcm.size()*2);
    U header[]={0x46464952,36+bytes,0x45564157,0x20746d66,16,0x20001,48000,192000,0x100004,0x61746164,bytes};
    fwrite(header,1,sizeof header,f);fwrite(pcm.data(),2,pcm.size(),f);fclose(f);
}
static void testTree(){
    for(int k=0;k<scenes;k++){
        auto v=preset(k);
        for(float x:v)assert(x>=0&&x<=1);
        for(int b=0;b<branches;b++){
            assert(path(v,b,0)==0);
            for(int stage=1;stage<=stages;stage++){
                assert(std::abs(path(v,b,stage/8.f)-pitch(v[node(stage,b)]))<.001);
                for(int root=0;root<12;root++)for(bool minor:{false,true}){
                    int n=voiceChord(v,stage,b,root,minor);
                    int pc=(n-root+36)%12;
                    assert(n>=-24&&n<=36&&(pc==0||pc==7||pc==(minor?3:4)));
                }
            }
        }
    }
    auto v=preset(0);
    Synth synth;Display display;
    synth.reset(48000);
    float l[256],r[256];
    auto run=[&]{synth.render(l,r,256,v,display);};
    synth.start(48,1,0,0);run();
    float start=display.position;
    synth.start(55,1,1,0);run();
    assert(display.root==55&&display.active==1&&display.position>start);
    synth.stop(55,1,0);run();assert(display.root==48);
    v[Clock]=1;v[Growth]=.75f;v[Pedal]=1;
    for(int i=0;i<80;i++)run();
    assert(fabs(display.position-.75f)<.0001);
    synth.stop(48,0,0);
    for(int i=0;i<600;i++)run();
    assert(display.active==1);
    v[Pedal]=0;
    for(int i=0;i<650;i++)run();
    assert(display.active==0);
    assert(advance(1.25f,1,0)==.75f&&advance(1.5f,0,0)==1);
    puts("PASS: stages, chord picker, legato return, wheel, sustain and release");
    for(float rate:{44100.f,48000.f,96000.f}){
        synth.reset(rate);
        v=preset(0);v[Release]=0;
        run();
        for(int j=0;j<256;j++)assert(l[j]==0&&r[j]==0);
        synth.start(0,1,1,0,true);synth.start(127,1,2,0,true);
        for(int i=0;i<200;i++){
            if(i==20)synth.stop(0,1,0);
            if(i==100){assert(display.active==1&&display.root==127);synth.stop(127,2,0);}
            run();
            for(int j=0;j<256;j++)assert(std::isfinite(l[j])&&std::isfinite(r[j])&&fabs(l[j])<1&&fabs(r[j])<1);
        }
        assert(display.active==0);
    }
    puts("PASS: silence, extreme pitches and overlapping releases at 44.1/48/96 kHz");
}
// Exercise the actual child window without opening or modifying a DAW project.
template<class Tick> static void benchmark(Steinberg_Vst_IEditController* ed,Tick tick){
    auto parent=CreateWindowW(L"STATIC",L"Bench",WS_POPUP,0,0,1100,720,nullptr,nullptr,nullptr,nullptr);
    assert(parent);
    HDC dc=CreateCompatibleDC(nullptr);
    auto bitmap=CreateBitmap(1060,696,1,32,nullptr);
    auto old=SelectObject(dc,bitmap);
    assert(old);
    auto resources=[](){
        HANDLE h=GetCurrentProcess();
        PROCESS_MEMORY_COUNTERS_EX m{};
        K32GetProcessMemoryInfo(h,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof m);
        printf("GDI %lu USER %lu private %zu KiB\n",GetGuiResources(h,0),GetGuiResources(h,1),m.PrivateUsage/1024);
        return std::array<DWORD,2>{GetGuiResources(h,0),GetGuiResources(h,1)};
    };
    auto cycle=[&](bool measure){
        auto view=ed->lpVtbl->createView(ed,"editor");assert(view);
        assert(view->lpVtbl->attached(view,parent,"HWND")==ok);
        HWND w=GetWindow(parent,GW_CHILD);assert(w);
        auto paint=[&]{SendMessage(w,WM_PRINTCLIENT,WPARAM(dc),PRF_CLIENT);GdiFlush();};
        paint();
        if(measure){
            auto time=[&](const char* label,int n,auto action){
                auto start=std::chrono::steady_clock::now();
                for(int i=0;i<n;i++){action(i);paint();}
                printf("%s: %.3f ms/frame\n",label,std::chrono::duration<double,std::milli>(
                    std::chrono::steady_clock::now()-start).count()/n);
            };
            time("Host repaint",60,[](int){});
            time("Playback",60,[&](int){tick();});
            SendMessage(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(980,30));
            time("Follow",30,[&](int){tick();});
            resources();
        }
        assert(view->lpVtbl->removed(view)==ok);assert(!view->lpVtbl->release(view));
        assert(!GetWindow(parent,GW_CHILD));
    };
    cycle(true);
    for(int i=0;i<5;i++)cycle(false);
    auto before=resources();
    for(int i=0;i<50;i++)cycle(false);
    auto after=resources();
    assert(after[0]<=before[0]&&after[1]<=before[1]);
    SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);DestroyWindow(parent);
}
int main(int argc,char** argv){
    testTree();
    auto dll=LoadLibraryA(argc>1?argv[1]:"dist\\OpenHarmonic.vst3");assert(dll);
    assert(((bool(*)())GetProcAddress(dll,"InitDll"))());
    auto f=((Steinberg_IPluginFactory2*(*)())GetProcAddress(dll,"GetPluginFactory"))();
    Steinberg_PClassInfo2 info{};assert(f->lpVtbl->getClassInfo2(f,0,&info)==ok);
    printf("%s %s %s\n",info.name,info.version,info.subCategories);
    Steinberg_Vst_IComponent* c=nullptr;
    assert(f->lpVtbl->createInstance(f,info.cid,Steinberg_Vst_IComponent_iid,(void**)&c)==ok);
    c->lpVtbl->initialize(c,nullptr);
    Steinberg_Vst_IEditController* ed=nullptr;
    Steinberg_Vst_IAudioProcessor* a=nullptr;
    Steinberg_Vst_IMidiMapping* midi=nullptr;
    auto query=[&](const ID iid,void* ptr){assert(c->lpVtbl->queryInterface(c,iid,(void**)ptr)==ok);};
    query(Steinberg_Vst_IAudioProcessor_iid,&a);query(Steinberg_Vst_IEditController_iid,&ed);
    query(Steinberg_Vst_IMidiMapping_iid,&midi);
    U id;assert(midi->lpVtbl->getMidiControllerAssignment(midi,0,0,1,&id)==ok&&id==Growth);
    assert(midi->lpVtbl->getMidiControllerAssignment(midi,0,0,129,&id)==ok&&id==Bend);
    auto set=[&](U i,double v){assert(ed->lpVtbl->setParamNormalized(ed,i,v)==ok);};
    Stream stream{&streamTable};
    assert(c->lpVtbl->getState(c,&stream)==ok);set(Length,0);set(node(2,1),1);
    assert(c->lpVtbl->setState(c,&stream)==ok);
    assert(ed->lpVtbl->getParamNormalized(ed,Length)==.75);
    assert(ed->lpVtbl->getParamNormalized(ed,node(2,1))==preset(0)[node(2,1)]);
    state[0]=0;assert(c->lpVtbl->setState(c,&stream)!=ok);
    Steinberg_Vst_ParameterInfo param{};
    assert(ed->lpVtbl->getParameterInfo(ed,Instrument,&param)==ok&&param.stepCount==instruments-1);
    const wchar_t* legacy[]={L"Atlas Strings",L"Golden Brass",L"Vesper Choir",L"Prism Glass",L"Silk Pluck",L"Velvet Reed"};
    for(int i=0;i<instruments;i++){
        double value=i/double(instruments-1);
        set(Instrument,value);
        assert(c->lpVtbl->getState(c,&stream)==ok);
        set(Instrument,i?0:1);
        assert(c->lpVtbl->setState(c,&stream)==ok);
        auto recalled=ed->lpVtbl->getParamNormalized(ed,Instrument);
        assert(fabs(recalled-value)<1e-6);
        char16_t label[128]{};
        assert(ed->lpVtbl->getParamStringByValue(ed,Instrument,recalled,label)==ok);
        assert(!memcmp(label,sounds[i],(wcslen(sounds[i])+1)*2));
        if(i%5==0)assert(!wcscmp(sounds[i],legacy[i/5]));
    }
    set(Instrument,0);
    puts("PASS: all instrument names, original selections and state recall");
    constexpr int block=240;
    float left[block],right[block];float* bus[]={left,right};
    Steinberg_Vst_AudioBusBuffers output{};output.numChannels=2;output.Steinberg_Vst_AudioBusBuffers_channelBuffers32=bus;
    Steinberg_Vst_IEventList list{&events};
    Steinberg_Vst_ProcessData d{};d.numSamples=block;d.numOutputs=1;d.outputs=&output;d.inputEvents=&list;
    std::vector<short> pcm;
    auto run=[&](){assert(a->lpVtbl->process(a,&d)==ok);ne=0;};
    auto setup=[&](double rate){
        Steinberg_Vst_ProcessSetup cfg{0,0,block,rate};assert(a->lpVtbl->setupProcessing(a,&cfg)==ok);
        assert(c->lpVtbl->setActive(c,1)==ok);a->lpVtbl->setProcessing(a,1);
    };
    auto stop=[&](){a->lpVtbl->setProcessing(a,0);c->lpVtbl->setActive(c,0);};
    setup(48000);note(50,true,100);
    double sum=0,peak=0,diff=0,tail=0;
    for(int i=0;i<4200;i++){
        if(i==3300)note(50,false);
        if(i==1850)screen(ed);
        run();
        for(int j=0;j<block;j++){
            if(i==0&&j<100)assert(left[j]==0&&right[j]==0);
            diff+=fabs(left[j]-right[j]);
            for(float x:{left[j],right[j]}){
                assert(std::isfinite(x)&&fabs(x)<1);
                sum+=x*x;peak=std::max<double>(peak,fabs(x));pcm.push_back(short(x*32767));
                if(i>4100)tail+=fabs(x);
            }
        }
    }
    printf("21s render: peak %.3f RMS %.3f stereo delta %.4f final tail %.6f\n",peak,sqrt(sum/pcm.size()),diff/pcm.size(),tail/48000);
    assert(peak>.1&&diff>10&&tail/48000<.002);saveWav(pcm);stop();
    double last=-1;
    for(int k=0;k<instruments;k++){
        setup(44100);set(Instrument,k/double(instruments-1));set(Blend,1);set(Clock,1);
        note(48,true);double sig=0;
        for(int i=0;i<200;i++){
            if(i==70)note(55,true);
            if(i==110)note(55,false);
            set(Growth,i/200.);run();for(auto x:left)sig+=x*x;
        }
        assert(sig>1&&fabs(sig-last)>.001);printf("instrument %d energy %.4f\n",k,sig);last=sig;stop();
    }
    // A/B the new timbres using the same isolated key and mix for each.
    pcm.clear();
    auto defaults=preset(0);
    for(int i=0;i<Count;i++)set(i,defaults[i]);
    set(Attack,.12);set(Release,.14);set(Space,.17);set(Blend,1);set(Clock,1);
    for(int k=0;k<instruments;k++)if(k%5){
        set(Instrument,k/double(instruments-1));
        setup(48000);note(55,true);
        double power=0;
        for(int i=0;i<400;i++){
            if(i==310)note(55,false);
            run();
            for(int j=0;j<block;j++)for(float x:{left[j],right[j]}){
                assert(std::isfinite(x)&&fabs(x)<1);
                power+=x*x;pcm.push_back(short(x*32767));
            }
        }
        assert(power>1);stop();
    }
    saveWav(pcm,"dist/OpenHarmonic-New-Instruments.wav");
    setup(48000);note(48,true);
    for(int i=0;i<instruments*10;i++){
        set(Instrument,(i/10)/double(instruments-1));run();
        for(int j=0;j<block;j++)assert(std::isfinite(left[j])&&std::isfinite(right[j]));
    }
    stop();
    puts("PASS: held-note instrument changes and individual sound checks");
    setup(96000);set(Playing,1);
    for(int i=0;i<12;i++)note(30+5*i,true);
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<400;i++){run();for(auto x:left)assert(std::isfinite(x)&&fabs(x)<1);}
    printf("96 kHz, 8 simultaneous trees: %.3f s CPU wall time for 1 s audio\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count());
    stop();
    if(argc>1){
        for(int i=0;i<Count;i++)set(i,defaults[i]);
        setup(48000);note(48,true);
        for(int i=0;i<1500;i++)run();
        benchmark(ed,[&]{for(int i=0;i<6;i++)run();});
        stop();
    }
    midi->lpVtbl->release(midi);ed->lpVtbl->release(ed);a->lpVtbl->release(a);
    c->lpVtbl->terminate(c);c->lpVtbl->release(c);f->lpVtbl->release(f);
    assert(((bool(*)())GetProcAddress(dll,"ExitDll"))());FreeLibrary(dll);
    puts("PASS");
}
