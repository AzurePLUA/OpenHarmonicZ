// Deterministic original multisamples. Each zone contains a 64-cycle
// articulation followed by a phase-continuous 64-cycle sustain loop.
#include "bank.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
using namespace oh;
static Bank bank;
int main(){
    constexpr double tau=6.283185307179586;
    for(int k=0;k<instruments;k++)for(int z=0;z<zones;z++){
        auto& dst=bank.pcm[k][z];
        double f=55.*(1<<z), waves[frames]{};
        for(int h=1;h<=std::min(54,int(10000/f));h++){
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
        double gain=std::min(9400/sqrt(rms/frames),32000/peak);
        for(int i=0;i<frames;i++)dst[i]=int16_t(waves[i]*gain);
        dst[frames]=dst[frames/2];
    }
    FILE* out=nullptr;
    if(fopen_s(&out,"build/sounds.bin","wb")) return 1;
    bool good=fwrite(&bank,sizeof bank,1,out)==1;
    return fclose(out)||!good;
}