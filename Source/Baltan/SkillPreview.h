#pragma once
#include "Encounter.h"

namespace Forge {
// A separate target and cooldowns keep practice out of the actual encounter.
struct SkillPreview {
    static constexpr int Stance=11,Identity=12;
    Raid arena;
    int skill=-1;
    int ticks=0;
    bool active()const{return skill>=0;}
    void begin(const Setup& setup,int id){
        if(id<0||id==9||id==10||id>Identity){skill=-1;return;}
        skill=id;ticks=0;
        arena.setup=setup;
        arena.start();
        arena.events.clear();
        arena.armor=arena.pillar[0]=arena.pillar[1]=false;
        arena.hero=arena.target={-1.,-.45};
        bool block=(id==6&&setup.barrier())||id>=Stance||((!setup.blue||setup.guide)&&id==2);
        bool rush=id==1||(!setup.blue&&(id==6||id==7)&&!block);
        double distance=rush?5.33:setup.counter(id)?3.34:block?3.15:4.82;
        if(setup.blue && (id==2||id==5||(setup.guide&&id==3)))distance=3.33;
        if(setup.guide&&id==1)distance=3.2;
        arena.aim=polar(.27);arena.face=arena.aim*(-1);
        arena.boss=arena.hero+arena.aim*distance;
        if(block)arena.begin(Move::Cleave,1.12);
        else if(setup.counter(id))arena.begin(Move::Counter,1.04);
        else arena.begin(Move::Hunt,10.);
    }
    void tick(){
        Input in;
        in.mouse=arena.boss;
        in.hold=true;
        if(ticks++==48){
            if(skill==Stance)in.guard=true;
            else if(skill==Identity)in.special=true;
            else in.pressed=skill;
        }
        constexpr double step=1./120;
        if(arena.move==Move::Hunt){
            // Keep the target stationary for long-range shots.
            arena.elapsed+=step;
            arena.left-=step;
            arena.control(in,step);
        }else arena.tick(in,step);
    }
};
}
