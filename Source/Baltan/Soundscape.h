#pragma once
#include "Encounter.h"
#include <cstdint>
namespace Forge {
constexpr int Hz=24000;
// Short physical cues built from inharmonic bell modes, swept transients and filtered noise.
inline std::vector<int16_t> sound(FX kind,int slot,bool blue){
    bool cast=kind==FX::Cast;
    bool warning=kind==FX::Warn;
    bool charge=kind==FX::Prime && slot!=10;
    bool perfect=kind==FX::Parry||kind==FX::Victory;
    bool ring=perfect||kind==FX::Cleanse||kind==FX::Sword||kind==FX::Guard||kind==FX::Block||kind==FX::Drink||kind==FX::Heal||kind==FX::Power||kind==FX::GuardOn||kind==FX::GuardOff||kind==FX::Prime;
    bool slam=kind==FX::Rise||kind==FX::Grenade||kind==FX::Crush||kind==FX::Shatter||kind==FX::Death||kind==FX::Hurt;
    bool big=cast&&(slot==8||slot==10);
    bool air=kind==FX::Rush||kind==FX::Evade||kind==FX::Miss||kind==FX::GuardOff;
    double hz=warning?118:slam?53:kind==FX::Dry?137:ring?523:kind==FX::Head?309:203;
    if(kind==FX::Prime && slot==10)hz=820;
    if(kind==FX::Drink)hz=335+slot*137;
    if(kind==FX::Power)hz=260;
    if(kind==FX::Sword)hz=slot?411+slot*137:261;
    if(kind==FX::Cleanse)hz=870;
    if(cast){
        const double pitch[]={325,117,88,61,146,76,285,101,48,214,37};
        hz=pitch[slot]*(blue?1.31:1.);
    }
    double len=big?1.67:perfect?1.03:charge?.82:warning?.46:ring?.59:slam?.62:cast?.37:.23;
    std::vector<int16_t> out(int(Hz*len));
    double low=0,deep=0,prev=0;
    uint32_t seed=783u+uint32_t(kind)*3793u;
    for(size_t j=0;j<out.size();j++){
        seed=seed*1664525u+1013904223u;
        double noise=double(seed>>8)/8388608.-1.;
        low+=.155*(noise-low);deep+=.045*(low-deep);
        double t=double(j)/Hz,u=t/len,p=2*Pi*hz*t;
        double env=std::exp(-5*u)*std::min(1.,t*420.);
        double f=p*(1-.33*u)+3.4*(1.-std::exp(-54*t));
        double v=.58*std::sin(f)+.4*std::sin(f*1.58)+.94*low+noise*.29*std::exp(-29*t);
        if(slam||big)v=.88*std::sin(f)+deep*3.12+.63*low+.17*noise*std::exp(-13*u);
        if(cast && (slot==7||slot==2||slot==3))v+=std::sin(f*.54)*.52+(low+noise*.19)*std::pow(std::cos(37*t),8)*3.;
        if(cast && blue)v+=.22*std::sin(p*5.01)+.49*(noise-prev)*std::max(0.,std::sin(119*t));
        if(cast&&!blue&&(slot==3||slot==10))v+=1.32*std::exp(-8*std::fmod(t,.062))*(deep*1.4+low+.11*noise+std::sin(f*.72));
        if(cast && slot==4 && blue)v=.5*std::sin(p)+.52*std::sin(p*1.5)+.32*std::sin(p*2.);
        if(ring||warning)v=.61*std::sin(p)+.31*std::sin(2.013*p)+.17*std::sin(p*4.23)+.22*(noise-prev)*std::exp(-27*t);
        if(charge){v=.43*std::sin(p*(.32+.71*u))+.88*low;env=std::sin(Pi*u);}
        if(warning)v*=.8+.8*std::cos(32*t);
        if(perfect||big){
            double base=kind==FX::Victory?330:392;
            for(int n=0;n<3;n++){
                double t2=t-.102*n;
                if(t2>0)v+=.6*std::sin(2*Pi*base*t2*(n==0?1.:n==1?1.5:2.))*std::min(1.,t2*100.);
            }
        }
        if(air){env=std::sin(Pi*u);v=low*.8+deep;}
        if(kind==FX::Shatter)v+=.88*noise*std::pow(std::cos(53*t),6);
        double echo=j>3119?out[j-3120]*.17:0;
        out[j]=int16_t(std::clamp(9900*v*env+echo,-30000.,30000.));prev=noise;
    }
    return out;
}
}
