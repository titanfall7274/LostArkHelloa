#pragma once
#include "Encounter.h"
namespace Forge {
// Only legal inputs, no writes to encounter state during replay.
inline Input pilot(const Raid& r){
    Input i;i.mouse=r.boss;i.hold=r.charge<r.chargeTime()*.94;
    if(r.hp<=MaxHP*72/100)i.item=1;
    V b=r.boss-r.hero;
    if(r.grounded()){i.jump=r.canStand();return i;}
    if(r.move==Move::Hook){
        if(!r.threatened(r.areas())){i.stop=true;return i;}
        if(!r.dodge&&r.left<.72){
            i.mouse=r.hero+r.face*3.-r.face.side()*1.25;i.jump=true;return i;
        }
        if(!r.itemCd[3]&&r.setup.belt.at(3)==Item::TimeStop&&r.remaining(3)){i.item=3;return i;}
        i.mouse=r.hero+r.face.side()*3.-r.face*5.;i.move=true;i.guard=r.guard;return i;
    }
    if(r.spirit.active){
        if(!r.setup.blue&&!r.specialCd&&r.meter<64)i.special=true;
        if(!r.setup.blue&&r.move==Move::Wheel&&b.len()>2.27&&r.left<1.5){
            if(!r.dodge&&r.cast>=0){i.mouse=r.hero-b;i.jump=true;}
            else{i.move=true;i.guard=r.guard;}
            return i;
        }
        if((r.move==Move::Mark||r.move==Move::Blast)&&r.left<1.1&&r.threatened(r.areas())){
            i.guard=r.guard;i.move=true;
            V exit=r.move==Move::Mark?b.unit().side()*3.55:b+r.face*(-3.);
            if(!r.dodge&&(r.cast>=0||r.left<.58)){i.mouse=r.hero-exit;i.jump=true;}
            else i.mouse=r.hero+exit;
            return i;
        }
        auto& echo=r.spirit.rush;
        if(!r.guard&&r.meter>=3.&&r.left<.65&&r.threatened(r.areas()))i.guard=true;
        if(echo.live()&&echo.interruptible&&!echo.moving()){
            V target=echo.pos()+echo.dir*2.95;
            i.mouse=echo.pos();
            if(echo.blue()&&echo.accepts(r.hero,{Shape::Circle,r.hero,{},2.9,0})){
                if(r.cast<0&&r.recovery<=0){
                    for(int j:{0,4,1})if(r.setup.counter(j)&&!r.cool[j]){i.pressed=j;return i;}
                }
                return i;
            }
            if((target-r.hero).len()>.12){i.mouse=target;i.move=true;}
            return i;
        }
        if(r.spirit.gauge>=100){i.sidereal=true;return i;}
        if(echo.live()&&!echo.spent&&echo.lane().hits(r.hero,HeroRadius)){
            if(!echo.moving()&&r.meter<66){
                i.move=true;i.guard=r.guard;
                i.mouse=r.hero+echo.dir.side()*((r.hero-echo.from).dot(echo.dir.side())>=0?3.2:-3.2);
            }else if(!r.guard&&r.meter>8)i.guard=true;
            return i;
        }
    }
    if(r.armor){
        i.mouse=r.post[0]+(r.boss-r.post[0]).unit()*2.9;i.move=true;
        if(r.left<.8 || r.move==Move::Rush)i.mouse=i.mouse+(r.post[0]-r.boss).unit().side()*4;
        return i;
    }
    if(r.move==Move::ToCenter||r.move==Move::Collapse){i.move=b.len()>2.1;return i;}
    if(r.move==Move::Aim && r.left<.83){i.mouse=r.hero+r.face.side()*4;i.move=true;return i;}
    if(r.move==Move::Rush)return i;
    if(r.move==Move::Counter){
        if(!r.guard&&r.meter>5)i.guard=true;
        if(b.len()>3.95)i.move=true;
        else if(r.blue()&&r.cast<0)for(int k:{4,0,1})if(r.setup.counter(k)&&r.cool[k]<=0){i.pressed=k;break;}
        return i;
    }
    if(!r.setup.blue&&!r.specialCd&&b.len()<5)i.special=true;
    bool danger=false;
    for(auto& z:r.areas())danger|=z.hits(r.hero,HeroRadius);
    danger&=r.left<(r.move==Move::Wheel?1.22:.67);
    if(!r.setup.blue&&r.spirit.active&&!r.cool[4]&&r.meter<84&&b.len()<=4){
        i.pressed=4;return i;
    }
    i.guard=(danger && r.meter>1 && !r.guard)||(!danger && r.guard);
    if(danger && r.meter<45 && !r.ward && !r.dodge&&r.left<.22){i.mouse=r.hero+b.side();i.jump=true;i.guard=false;return i;}
    if(r.cast>=0||r.recovery>0)return i;
    if(b.len()>3.65){if(!r.cool[1]&&!r.setup.guide&&!r.spirit.active)i.pressed=1;else i.move=true;return i;}
    if(danger && r.meter<45 && !r.cool[6]){i.pressed=6;return i;}
    if(!r.setup.blue&&r.spirit.active&&r.meter<48&&!r.cool[4]){i.pressed=4;return i;}
    if(r.setup.guide){
        for(int k:{8,4,5,7,3,0,1}){
            if(k==8&&r.move!=Move::Break)continue;
            if(k==0&&r.move!=Move::Break)continue;
            if(!r.cool[k]&&r.setup.cost(k)<=r.mp){i.pressed=k;return i;}
        }
        i.basic=true;return i;
    }
    if(!r.setup.blue){
        for(int k:{8,3,7,0,5,6,4,1}){
            if(k==8 && r.move!=Move::Break)continue;
            if(k==4&&r.move!=Move::Break)continue;
            if(r.setup.cost(k)<=r.mp&&!r.cool[k]){i.pressed=k;return i;}
        }
        i.basic=true;return i;
    }
    for(int k:{4,5,2,7,3,1,8,0}){
        if(k==8 && r.move!=Move::Break)continue;
        if(r.setup.cost(k)<=r.mp && !r.cool[k] && (k!=0||r.move==Move::Break)){i.pressed=k;return i;}
    }
    i.basic=true;return i;
}
}
