#pragma once
#include "Encounter.h"

namespace Forge {
// Times are fractions of the actual pattern window except for contact and follow-through.
// Angle fields are degrees in the actor's frame. Hands are targets for the two-bone solvers.
struct StrikePose {
    double twist=0,bend=-13,lean=0,sit=.12,step=0,spin=0,tumble=0,lift=0,drive=0;
    double reach=1.21,side=2.18,height=2.94,azimuth=63,elevation=-7,bank=12;
    double fist=1.33,spread=2.06,elbow=3.08,anger=.23,roar=.13,chin=10,headYaw=0,trail=0;
    double foot=0,brace=0,advance=0,impact=0,shift=0,plant=0,hipYaw=0;
    static double ease(double x){
        x=clamp01(x);return x*x*(3.-2.*x);
    }
    static StrikePose sample(const Raid& r,double now,double stride,double death){
        StrikePose p;
        double u=r.progress(),left=r.left,age=r.duration-left;
        double breath=std::sin(now*2.71);
        double up=ease(u/.53),swing=ease(1.-left/.375),strike=ease(1.-left/.276);
        double charge=up*(1.-swing);
        p.sit+=.035*breath;
        p.lean=1.1*breath;p.twist=4+2.3*std::sin(now*1.87);
        p.fist+=.106*breath;p.height+=.119*std::cos(now*2.71);
        p.chin+=2.*breath;p.roar+=.052*breath;
        const auto move=r.move;
        if(r.state==State::Won){
            double drop=ease(death/.91);
            p.sit+=1.66*drop;p.bend-=48*drop;p.lean-=18*drop;p.chin-=41*drop;
            p.height-=1.65*drop;p.elbow-=1.99*drop;p.roar=.56*(1-drop);return p;
        }
        switch(move){
        case Move::Hunt:
            p.step=stride*std::sin(now*8.68);
            p.twist-=p.step*12;p.bend-=stride*6;p.fist+=.63*p.step;
            p.height-=.29*p.step;p.lean+=5*p.step;p.sit+=stride*.11;
            p.shift=.14*p.step;
            p.side+=.22;p.spread+=.38;p.elbow-=.36;
            p.azimuth-=13;p.bank-=9;p.chin+=4;
            break;
        case Move::Aim:case Move::Rush:{
            bool rush=move==Move::Rush;
            double lower=rush?1:ease(u*1.77);
            p.step=rush?std::sin(age*24):0.;
            p.twist=lower*21;p.bend-=lower*(rush?27:20);
            p.lean=-9*lower;p.sit+=lower*(rush?.36:.61);
            p.fist+=lower*1.57;p.elbow+=lower*.61;p.spread-=lower*1.32;
            p.height-=lower*.51;p.reach-=lower*2.63;p.side+=lower*.26;
            p.azimuth+=lower*80;p.elevation+=lower*28;p.bank+=lower*53;
            p.chin+=lower*12;p.anger=1;p.roar=rush?.66:ease(u*2)*(1.-.87*ease((u-.66)*4.1));
            p.drive=rush?.64:.39*lower;p.brace=lower;
            break;}
        case Move::Cleave:case Move::Return:{
            const bool back=move==Move::Return;
            // The planted foot drives the pelvis first. The elbow comes around
            // next and the head of the axe catches up on the second half.
            const double wind=ease(u/(back?.36:.47)),span=back?.475:.55;
            const double hip=ease((span+.116-left)/span);
            const double elbow=ease((span+.047-left)/span);
            const double edge=ease(1.-left/span);
            const double cross=std::sin(Pi*elbow),draw=wind*(1.-elbow);
            p.twist=4+57*wind-135*elbow;p.hipYaw=34*(elbow-hip);
            p.bend+=10*draw-15*elbow;p.lean=12*draw-11*elbow;
            p.sit+=.39*wind-.17*cross;p.shift=.28*wind-.57*hip;
            p.drive=-.24*draw+.54*cross+.29*elbow;
            p.plant=wind;p.advance=.69*hip;
            p.reach+=-2.13*draw+1.14*cross+.39*elbow;
            p.side+=.63*draw-3.81*elbow+.37*cross;
            p.height+=(back?.78:1.51)*draw-.56*elbow-.58*cross;
            p.azimuth+=58*wind-224*edge;
            p.elevation+=19*draw+3*elbow-5*cross;
            p.bank+=61*wind-18*elbow;p.brace=wind;
            p.fist+=1.09*draw-1.61*elbow;p.elbow+=1.14*draw+.23*elbow;
            p.chin+=5*draw-6*elbow;p.headYaw=-12*draw+17*elbow;
            p.anger=1;p.roar=.15+.78*cross;p.trail=ease(edge*5);
            if(back)p.spin=-180*ease(u/.56);
            break;}
        case Move::Counter:{
            const double load=ease(u/.44)*(1.-swing);
            p.twist=46*load-48*swing;p.hipYaw=-13*ease(1.-left/.48);
            p.bend+=19*load-24*swing;p.lean=12*load-6*swing;
            p.sit+=.48*up;p.plant=up;p.brace=up;
            p.height+=2.54*load-.79*swing;p.reach+=1.78*swing-.76*load;
            p.side-=1.74*up;p.azimuth-=28*load+69*swing;
            p.elevation+=63*load-3*swing;p.bank+=44*up;
            p.fist+=1.41*load-1.32*swing;p.elbow+=.73*load;
            p.drive=.68*swing;p.roar=.27+.64*swing;p.anger=1;
            p.trail=ease(swing*4);p.impact=swing;
            break;}
        case Move::Hook:{
            // The empty hand closes on the target while the haft stays outboard.
            p.twist=26*up-59*swing;p.bend-=13*charge+26*swing;p.sit+=.44*up;
            p.fist+=2.38*swing-.82*charge;p.elbow-=1.14*swing;
            p.spread-=1.89*swing;p.brace=up;p.drive=.94*swing;
            p.azimuth+=64*up;p.height+=.61*up;p.reach-=1.57*up;
            p.lean=-13*up;p.chin+=13*up;p.roar=.81*swing;p.anger=1;
            break;}
        case Move::Blast:case Move::Scissor:case Move::Volley:{
            const bool split=move==Move::Scissor, fan=move==Move::Volley;
            p.twist=(fan?31:54)*charge-(split?12:58)*swing;
            p.sit+=.36*up;p.lean=9*charge-7*swing;p.bend+=9*charge-17*swing;
            p.reach+=1.64*swing-1.44*charge;p.side-=(split?.28:2.19)*swing;
            p.height+=(split?2.51:1.13)*charge-.41*swing;
            p.azimuth+=52*charge-(split?46:82)*swing;
            p.elevation+=(split?46:14)*charge+4*swing;p.bank+=(fan?29:57)*up;
            p.fist+=split?1.78*swing:1.21*charge-1.56*swing;
            p.spread+=split?1.08*up:.39*charge;p.elbow+=1.24*charge;
            p.chin+=6*charge-4*swing;p.anger=1;p.roar=.11+.8*swing;
            p.drive+=.57*swing;p.trail=ease(swing*4);p.plant=up;
            break;}
        case Move::Wheel:case Move::Spokes:case Move::Afterspin:{
            double rotate=ease((u-.24)/.76);
            p.spin=(move==Move::Afterspin?-360.:360.)*rotate;
            p.hipYaw=-13*std::sin(Pi*rotate*2);p.shift=.19*std::sin(Pi*rotate*2);
            p.twist=41*charge-32*rotate;p.lean=9*std::sin(rotate*2*Pi);
            p.reach+=.44*rotate;p.side+=.41*std::sin(Pi*rotate);p.height+=.39*std::sin(rotate*Pi*2)-.41*rotate;
            p.elevation=-7.;p.azimuth=72+(move==Move::Wheel?14.:-50.)*rotate;p.bank=76;
            p.spread+=.91*std::sin(Pi*rotate);p.fist-=.79*rotate;
            p.sit+=.49*up-.32*std::sin(rotate*Pi);p.step=.48*std::sin(rotate*Pi*4.);
            p.trail=ease(rotate*6);p.anger=.94;p.roar=.77*up;
            break;}
        case Move::Quake:case Move::Flare:{
            bool second=move==Move::Flare;
            double high=ease(u/.48)*(1.-strike);
            p.foot=(second?-1:1)*high;p.sit+=.61*strike-.066*high;
            p.lean=(second?-1:1)*14*high;p.bend+=14*high-21*strike;p.twist=17*high;
            p.height+=1.75*high-1.14*strike;p.reach+=.54*strike;
            p.elbow+=1.3*high-.69*strike;
            p.elevation+=21*high+28*strike;p.bank+=35*strike;
            p.anger=.97;p.roar=.23+.72*strike;p.impact=strike;
            break;}
        case Move::Leap:case Move::ToCenter:{
            const bool leap=move==Move::Leap;
            double flight=clamp01((u-.17)/.83),arc=4.*flight*(1.-flight);
            p.advance=ease(flight);
            p.lift=(leap?4.65:3.03)*arc;p.tumble=leap?-360*ease((flight-.045)/.822):0;
            p.sit+=.73*std::sin(Pi*clamp01(u/.32))+.48*arc;
            p.foot=arc;p.step=.95*arc;p.lean+=9*arc;
            p.bend-=12*arc;p.chin-=18*arc;
            p.spread-=.81*arc;p.side-=.19*arc;p.reach+=.23*arc;
            p.height+=1.47*arc-1.1*strike;p.elbow+=1.12*arc;
            p.azimuth+=19*arc-38*strike;p.elevation+=38*arc-4*strike;p.bank=77;
            p.reach+=1.58*strike;p.anger=1;p.roar=.9*strike;p.impact=strike;
            break;}
        case Move::Stunned:{
            double fall=ease(age/.35)*(1.-ease(1-left/.49));
            p.sit+=1.03*fall;p.twist=-11*fall;p.bend-=33*fall;p.lean-=12*fall;p.chin-=15*fall;
            p.height-=1.61*fall;p.elbow-=1.87*fall;p.fist+=1.32*fall;
            p.elevation+=14*fall;p.bank=62;p.roar=.56*fall;
            break;}
        case Move::Break:case Move::Collapse:{
            const bool recoil=move==Move::Collapse;
            double open=recoil?1.-ease(age/.47):ease(age/.93);
            p.bend+=23*open-(recoil?17:0);p.sit+=recoil?.62:.08;
            p.elbow+=2.36*open;p.spread+=1.57*open;
            p.height+=2.38*open;p.side+=1.46*open;
            p.elevation+=41*open;
            // Keep the face forward as the chest arches back.
            p.chin+=(recoil?6.5:-12.5)*open;
            if(!recoil)p.headYaw=-open*(8.5+5*std::sin(age*3.8));
            // The jaw leads the head tilt, then quivers as the roar sustains.
            double tremor=.045*(1.-std::cos(age*17))*open;
            p.roar=.066+.934*(recoil?open:ease(age/.72))-tremor;
            p.anger=1;p.twist+=3*std::sin(now*13);p.brace=open;
            break;}
        default:{
            // Overhead splitting strike: the elbow leads the falling blade.
            p.twist+=27*charge-42*swing;p.bend+=21*charge-24*swing;
            p.height+=3.22*charge-1.11*swing;p.side-=1.14*up;
            p.reach+=.42*up+1.87*swing;p.sit+=.48*swing;
            p.azimuth-=57*up;p.elevation+=99*charge-9*swing;p.bank=66*swing;
            p.fist-=.84*swing;p.elbow+=.71*charge;
            p.roar=.89*swing;p.anger=.97;p.impact=swing;p.trail=ease(swing*4);
            if(move==Move::Twist)p.spin=45*ease(u/.57);
            if(move==Move::Rain){p.fist+=1.13*charge;p.elbow+=1.69*charge;p.chin+=18*charge;}
            if(move==Move::Rebound){p.sit+=.37*charge;p.lean-=13*charge;p.drive-=.46*charge;}
            break;}
        }
        p.bend+=r.flash*24;p.chin+=r.flash*31;p.anger=std::max(p.anger,r.flash*8);
        return p;
    }
};
}
