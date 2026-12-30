#pragma once
#include "tree.h"
#include <vector>
#include <xmmintrin.h>

namespace oh {
constexpr float pi=3.141592654f;
struct Hall {
    struct Line { std::vector<float> samples; size_t pos=0; float tone=0; };
    Line delay[8];
    void reset(float rate) {
        constexpr float ms[]={41.31f,47.77f,53.11f,59.47f,64.81f,71.93f,79.21f,89.17f};
        for(int i=0;i<8;i++) {
            auto& l=delay[i]; l.samples.assign(size_t(ms[i]*rate*.001f)|1,0);
            l.pos=0; l.tone=0;
        }
    }
    void tick(float& left,float& right,float wet) {
        float sum=0,L=0,R=0;
        for(int i=0;i<8;i++) {
            auto& l=delay[i];
            l.tone+=.54f*(l.samples[l.pos]-l.tone);
            sum+=l.tone;
            L+=(i&2?1:-1)*l.tone;
            R+=(i&4?1:-1)*l.tone;
        }
        // Householder reflection keeps the feedback matrix lossless before damping.
        for(int i=0;i<8;i++) {
            auto& l=delay[i];
            l.samples[l.pos]=.27f*(i&1?left:right)*(i==0||i==3||i==5||i==6?1:-1)
                        +(.66f+.265f*wet)*(.25f*sum-l.tone);
            if(++l.pos==l.samples.size()) l.pos=0;
        }
        left=left*(1-.23f*wet)+L*.63f*wet;
        right=right*(1-.23f*wet)+R*.63f*wet;
    }
};
struct Osc {
    float ph=0,inc=0,amp=0,pan=0,samplePhase=0;
};
struct Note {
    Osc osc[branches];
    int key=0,id=0,channel=0;
    uint64_t order=0;
    bool down=false,tail=false;
    float vel=0,env=0,clock=0,where=0,sub=0,subHz=0,baseKey=0;
    float age=0,body=1;
};
// Struck sounds settle into a quieter sustain so a long tree stays playable.
// At zero sample mix, the main attack knob and oscillator sound are unchanged.
struct Articulation {
    float attackScale=1,decay=1,sustain=1;
};
inline Articulation articulation(int sound){
    switch(sound){
        case Felt:return {.08f,.72f,.48f};
        case Tines:return {.045f,.99f,.51f};
        case Celesta:return {.035f,.51f,.45f};
        case Vibes:return {.06f,1.35f,.56f};
        case Marimba:return {.025f,.19f,.38f};
        case Nylon:return {.045f,.38f,.5f};
        case Harp:return {.05f,.85f,.47f};
        case Bass:return {.085f,.43f,.69f};
        default:return {};
    }
}
class Synth {
    Note notes[voices]{};
    struct Key { int pitch,id,channel; uint64_t order; };
    Key held[128]{};
    uint64_t lead=0;
    uint64_t serial=0;
    Hall hall;
    float rate=48000,table[4097]{},lpL=0,lpR=0,phase=0;
    bool preview=false,first=true;
    int currentSound=Atlas,nextSound=Atlas;
    float morph=1;
    Values p{};
    float sine(float x) const {
        float a=x*4096;
        int i=std::min(4095,int(a));
        return table[i]+(table[i+1]-table[i])*(a-i);
    }
    static float saw(float x,float dt) {
        float y=x+x-1;
        if(x<dt) { float a=x/dt-1; y+=a*a; }
        else if(x>1-dt) { float a=(x-1)/dt+1; y-=a*a; }
        return y;
    }
    static void stepPhase(float& x,float d){x+=d; if(x>=1) x-=1;}
public:
    const Bank* bank=nullptr;
    float tempo=120;
    Synth(){for(int i=0;i<=4096;i++) table[i]=std::sin(2*pi*i/4096);}
    void reset(float sr) {
        rate=sr; hall.reset(sr); silence();
    }
    void silence(){
        lpL=lpR=phase=0; first=true; preview=false;
        for(auto& line:hall.delay){
            std::fill(line.samples.begin(),line.samples.end(),0.f);
            line.tone=0;
        }
        for(auto& v:notes) v=Note{};
        for(auto& h:held) h={};
        lead=0;
    }
    void start(int key,float vel,int id,int channel,bool poly=false) {
        if(vel<=0){stop(key,id,channel);return;}
        if(key<0||key>127||!std::isfinite(vel))return;
        if(!poly && channel!=16){
            auto h=std::min_element(held,held+128,[](auto& x,auto& y){return x.order<y.order;});
            *h={key,id,channel,++serial};
            for(auto& v:notes) if(lead&&v.order==lead&&v.down){
                v.key=key;v.id=id;v.channel=channel;return;
            }
        }
        Note* take=notes;
        for(auto& v:notes) {
            if(!v.order){take=&v;break;}
            if(v.tail!=take->tail?v.tail:v.order<take->order) take=&v;
        }
        if(lead && lead==take->order){
            lead=0;
            for(auto& h:held)h={};
        }
        auto& v=*take; v=Note{};
        v.order=++serial; v.down=true; v.key=key; v.id=id; v.channel=channel;
        v.baseKey=float(key);
        if(!poly&&channel!=16) lead=v.order;
        v.vel=std::sqrt(std::min(1.f,vel));
        for(int b=0;b<branches;b++) {
            auto& o=v.osc[b];
            o.ph=std::fmod(.618034f*b+.11f*(serial%7),1.f);
            o.samplePhase=1.45f*o.ph;
            o.pan=(b%2?1:-1)*(.14f+.81f*((b*5)%12)/11.f);
        }
    }
    void stop(int key,int id,int channel) {
        Key* removed=nullptr;
        for(auto& h:held) if(h.order&&h.channel==channel&&(id>=0?id==h.id:key==h.pitch)
              &&(!removed||h.order<removed->order)) removed=&h;
        if(removed){
            removed->order=0;
            auto last=std::max_element(held,held+128,[](auto& x,auto& y){return x.order<y.order;});
            for(auto& v:notes) if(lead&&v.order==lead){
                if(last->order){v.key=last->pitch;v.id=last->id;v.channel=last->channel;}
                else {v.down=false;lead=0;}
                return;
            }
        }
        Note* oldest=nullptr;
        for(auto& v:notes) if(v.order && v.down && v.channel==channel &&
             (id>=0?id==v.id:key==v.key) && (!oldest||v.order<oldest->order)) oldest=&v;
        if(oldest) oldest->down=false;
    }
    void render(float* L,float* R,int n,const Values& target,Display& display) {
        if(preview!=display.preview.load()) {
            preview=!preview;
            if(preview) start(48,.81f,0,16); else stop(48,0,16);
        }
        if(first){
            p=target; first=false;
            currentSound=nextSound=indexOf(Instrument,p[Instrument]);morph=1;
        }
        for(int i=Clock;i<Count;i++) if(i!=Bend&&i!=Blend) p[i]=target[i];
        int instrument=indexOf(Instrument,p[Instrument]);
        auto shape=articulation(instrument);
        p[Length]=target[Length];
        float peak=0;
        for(int pos=0;pos<n;) {
            const int count=std::min(16,n-pos);
            float dt=count/rate;
            // Crossfade at the current oscillator phase when browsing held notes.
            if(morph>=1){
                currentSound=nextSound;
                if(instrument!=currentSound){nextSound=instrument;morph=0;}
            }
            const float morphStep=std::min(1.f-morph,dt/.018f);
            float smooth=1-std::exp(-dt*44);
            p[Blend]+=(target[Blend]-p[Blend])*smooth;
            for(int i=0;i<=Bend;i++) if(i!=Length && i!=Clock)
                p[i]+=(target[i]-p[i])*smooth;
            float brightness=std::min(1.f,p[Radiance]+.19f*p[Growth]);
            float filter=1-std::exp(-2*pi*(450+14500*brightness*brightness)/rate);
            float outGain=std::pow(10.f,db(p[Level])*.05f);
            float attackTime=attack(p[Attack]);
            if(shape.attackScale!=1)
                attackTime*=std::pow(shape.attackScale,p[Blend]);
            float a=1/(attackTime*rate),r=std::exp(-6.9f/(release(p[Release])*rate));
            const float glide=1-std::exp(-dt/(.012f+.16f*p[Slide]));
            const float tuning=1-std::exp(-dt*300);
            float l[16]{},rr[16]{};
            int active=0,root=-1; uint64_t recent=0; float where=-1;
            for(auto& v:notes) if(v.order) {
                if(!v.down && (p[Pedal]<.5f||v.channel==16)) v.tail=true;
                if(v.tail && v.env<.0001f){v.order=0; continue;}
                ++active;
                v.where=advance(v.clock,indexOf(Clock,p[Clock]),p[Growth]);
                if(v.order>recent){recent=v.order;where=v.where;root=v.key;}
                v.clock+=dt*tempo/(60*duration(p[Length]));
                if(v.clock>=2) v.clock=indexOf(Clock,p[Clock])==1?v.clock-2:1;
                v.baseKey+=(v.key-v.baseKey)*glide;
                const float base=440.f*std::exp2((v.baseKey-69+p[Bend]*4-2)/12.f)/rate;
                float bass=0;
                float vl[16]{},vr[16]{};
                for(int b=0;b<branches;b++) {
                    auto& o=v.osc[b];
                    float wobble=phase+b*.3171f;
                    float cents=p[Drift]*(o.pan*12+4.4f*sine(wobble-int(wobble)));
                    float interval=path(p,b,v.where);
                    bass=std::min(bass,interval);
                    float delta=interval+cents*.01f;
                    float hz=base*std::exp2(delta/12);
                    float dest=std::min(.45f,hz);
                    if(!o.inc) o.inc=dest;
                    float di=(dest-o.inc)*tuning/count;
                    float gain=std::clamp((.45f-hz)*10,0.f,1.f)*std::min(1.15f,std::exp2(-delta/48));
                    o.amp+=(gain-o.amp)*std::min(1.f,dt*240);
                    float spread=o.pan*p[Width]*(.52f+.48f*v.where);
                    float gl=o.amp*std::sqrt(1-spread),gr=o.amp*std::sqrt(1+spread);
                    float zone=std::clamp(std::log2(std::max(55.f,hz*48000)/55),0.f,float(zones-1));
                    int z=std::min(zones-2,int(zone));
                    float mix=zone-z;
                    for(int j=0;j<count;j++) {
                        o.inc+=di;
                        float x=sine(o.ph)*(1-.51f*brightness)-saw(o.ph,o.inc)*brightness*.93f;
                        if(bank) {
                            auto sample=[&](int sound){
                                float y=bank->read(sound,z,o.samplePhase);
                                return y+mix*(bank->read(sound,z+1,o.samplePhase)-y);
                            };
                            float y=sample(currentSound);
                            if(morph<1)y+=(morph+j*(morphStep/count))*(sample(nextSound)-y);
                            x+=p[Blend]*(y-x);
                            o.samplePhase+=o.inc*(1+.00073f*o.pan);
                            if(o.samplePhase>=128) o.samplePhase-=64;
                        }
                        vl[j]+=x*gl; vr[j]+=x*gr;
                        stepPhase(o.ph,o.inc);
                    }
                }
                v.subHz=std::min(.45f,base*std::exp2(bass/12));
                float body=1;
                if(shape.sustain!=1)
                    body-=p[Blend]*(1-shape.sustain)*(1-std::exp(-v.age/shape.decay));
                v.age+=dt;
                v.body+=(body-v.body)*smooth;
                for(int j=0;j<count;j++){
                    v.env=v.tail?v.env*r:std::min(1.f,v.env+a);
                    float sub=1.55f*sine(v.sub);
                    stepPhase(v.sub,v.subHz);
                    float amp=.092f*v.vel*v.env*v.body;
                    l[j]+=(vl[j]+sub)*amp; rr[j]+=(vr[j]+sub)*amp;
                }
            }
            morph+=morphStep;
            stepPhase(phase,dt*.213f);
            for(int j=0;j<count;j++){
                lpL+=filter*(l[j]-lpL); lpR+=filter*(rr[j]-lpR);
                float left=lpL,right=lpR;
                hall.tick(left,right,p[Space]);
                auto limit=[outGain](float x){x*=outGain; return .97f*x/std::sqrt(1+x*x);};
                L[pos+j]=limit(left); R[pos+j]=limit(right);
                peak=std::max({peak,std::abs(L[pos+j]),std::abs(R[pos+j])});
            }
            pos+=count;
            if(pos==n){display.active=active;display.root=root;display.position=where;}
        }
        display.peak=std::max(peak,display.peak.load()*std::exp(-5*n/rate));
        display.tempo=tempo;
    }
};
} // namespace oh
