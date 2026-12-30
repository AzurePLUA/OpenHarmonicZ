// Deterministic original multisamples. Each zone contains a 64-cycle
// articulation followed by a phase-continuous 64-cycle sustain loop.
#include "bank.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
using namespace oh;
static Bank bank;
constexpr double tau=6.283185307179586;

// All sounds are synthesized here, with no recordings or external samples.
// The partials fit a whole number of cycles into the sustain loop, including
// the slightly stretched strings and non-harmonic metal and wood resonances.
static void synthesize(int sound,double f,double* waves){
    auto partial=[&](double ratio,double gain,double strike=0.,double decay=10.,
                     double motion=.04,int speed=1,double phaseOffset=0.){
        ratio=round(ratio*64)/64;
        if(ratio>1)gain*=std::clamp((10900.-ratio*f)/2200.,0.,1.);
        if(fabs(gain)<.0001)return;
        double phase=.73*sound+ratio*ratio*.61+phaseOffset;
        for(int i=0;i<frames;i++){
            double t=i/256.;
            double hit=t<64?exp(-t/decay)*(1-t/64):0;
            double sway=sin(tau*speed*t/64+phase);
            double amp=gain*(1+strike*hit)*(1+motion*sway);
            waves[i]+=amp*sin(tau*ratio*t+phase+motion*.7*sway+.024*ratio*hit);
        }
    };
    switch(sound){
        case Drawbars:
            partial(1,1);partial(2,.81);partial(3,.59,1.4);partial(4,.18);
            partial(6,.36);partial(8,.26);partial(10,.11);return;
        case Pipes:
            partial(1,1,-.35);partial(2,.39);partial(3,.14);partial(4,.68,-.68);
            partial(5,.12);partial(6,.19);partial(8,.32);partial(12,.11);return;
        case Tines:
            partial(1,1);partial(2,.16,2.8);partial(3,.085,4);
            partial(5.18,.067,7,14);partial(10.32,.028,9,6);return;
        case Celesta:
            partial(1,1);partial(2.01,.42,1.2);partial(3.95,.26,2.2,16);
            partial(5.48,.16,3.4);partial(8.65,.105,4);partial(12.2,.04,3);return;
        case Vibes:
            partial(1,1,0,10,.28);partial(4,.34,1,20,.24);
            partial(9.23,.095,4.1,18,.15);partial(16.1,.035,4);return;
        case Marimba:
            partial(1,1);partial(4,.145,6,6);partial(9.92,.04,12,4);
            partial(2.67,.056,7,3);partial(14.32,.029,9,3);return;
        case Flute:
            partial(1,1,-.26,14,.12);partial(2,.19,-.75);partial(3,.115);
            partial(4,.046);partial(5,.032);partial(6,.012);
            for(int i=0;i<9;i++)partial(2.19+i*.33,.009,3,10,.22,5+i);
            return;
    }
    for(int h=1;h<=54&&h*f<10900;h++){
        double hz=h*f;
        auto form=[&](double center,double width){double x=(hz-center)/width;return exp(-x*x);};
        double level=1./h;
        switch(sound){
            case Cello:
                partial(h,level*(.55+2.4*form(280,110)+1.7*form(940,310)+.65*form(2200,460)),
                        h==1?0:.84,8,.095,1+h%3);break;
            case Viola:
                partial(h,level*(.7+1.85*form(620,190)+2.6*form(3200,810)),
                        .28,12,.13,1+h%2);break;
            case Bassoon:
                partial(h,level*(.38+3.8*form(485,135)+1.7*form(1420,290))*(h%2?1.:.65),
                        .42,9,.09);break;
            case Trumpet:
                partial(h,level*(.5+5.8*form(1510,390)+2.1*form(3100,500)),h==1?0:1.6,6);break;
            case Horn:
                partial(h,level*(.7+2.*form(520,320))*exp(-.19*h),h==1?0:-.96,24,.07);break;
            case Voices:
                partial(h,level*(.23+4.1*form(335,93)+3.6*form(2100,220)+2.4*form(3020,330)),
                        -.35,26,.24,1+h%2);break;
            case Aurora:
                partial(h,level*exp(-.15*h),-.6,30,.08);
                // Keep the fundamental steady and let upper partials shimmer.
                if(h>1){
                    partial(h+1./64,level*.28*exp(-.12*h),-.75,25,.16,2,1.45);
                    partial(h-1./64,level*.21*exp(-.19*h),-.55,19,.12,3,-1.2);
                }
                break;
            case Square:
                if(h%2)partial(h,level,0,10,0,1,-.73*sound-h*h*.61);
                break;
            case Saw:
                partial(h,level,0,10,.025,1,-.73*sound-h*h*.61);
                if(h>=3)partial(h+1./64,level*.38,0,10,.08,1,.9);
                break;
            case Felt:
                partial(h*sqrt(1+.00029*h*h),level*exp(-.32*h),h==1?0:1.45,19,.023);break;
            case Nylon:
                partial(h,level*std::abs(sin(h*.67))*exp(-.155*h),h==1?0:2.65,13,.04);break;
            case Harp:
                partial(h,level*std::abs(sin(h*1.36))*exp(-.075*h),h==1?0:2.18,21,.09);break;
            case Bass:
                partial(h,level*exp(-.38*h)*(h==2?1.8:1),h==1?0:1.2,14,.065);break;
        }
    }
}
int main(){
    for(int sound=0;sound<instruments;sound++)for(int z=0;z<zones;z++){
        auto& dst=bank.pcm[sound][z];
        double f=55.*(1<<z), waves[frames]{};
        // Keep the original phase seeds and synthesis for existing projects.
        int k=sound/5;
        if(sound%5)synthesize(sound,f,waves);
        else for(int h=1;h<=std::min(54,int(10000/f));h++){
            double hz=h*f;
            auto form=[&](double freq,double width){double a=(hz-freq)/width;return exp(-a*a);};
            double level=1./h, accent=.0;
            switch(k){
                case 0: level*=.88+1.1*form(510,150)+1.36*form(2450,960);accent=.63;break;
                case 1: level*=1+1.9*form(700,470)+.8*form(1550,740);accent=-.72;break;
                case 2: level*=.17+3.4*form(720,125)+4*form(1160,145)+2.2*form(2800,280);accent=-.35;break;
                case 3: level=(h==1?1:h==3?.26:h==5?.34:h==8?.21:h==13?.09:0);accent=2.4;break;
                case 4: level*=.38+.84*std::abs(sin(h*1.17));accent=3.1;break;
                default: level*=(h%2?1.2:.12)*exp(-.067*h);accent=.42;
            }
            if(h==1) level=std::max(.78,level);
            if(!level)continue;
            double phase=.58*k+.77*h*h;
            for(int i=0;i<frames;i++){
                double t=i/256.;
                double hit=t<64?exp(-t/(k==4?12:8))*(1-t/64):0;
                double breath=sin(t*tau/64+phase);
                double env=1+(h==1?0:accent*hit)+.075*breath;
                double motion=.14*breath+(k==3?.09*h*hit:.04*hit*h);
                waves[i]+=level*env*sin(tau*t*h+phase+motion);
            }
        }
        double rms=0,peak=0;
        for(double x:waves){rms+=x*x;peak=std::max(peak,std::abs(x));}
        if(!(peak>0&&std::isfinite(rms)))return 1;
        double gain=std::min(9400/sqrt(rms/frames),32000/peak);
        for(int i=0;i<frames;i++)dst[i]=int16_t(waves[i]*gain);
        dst[frames]=dst[frames/2];
    }
    FILE* out=nullptr;
    if(fopen_s(&out,"build/sounds.bin","wb")) return 1;
    bool good=fwrite(&bank,sizeof bank,1,out)==1;
    return fclose(out)||!good;
}
