#pragma once
#include "Combat/RaidRules.h"

namespace Forge {
struct Raid {
    using Id=Warlord::Id;
    Setup setup;
    Defense defense;
    Afflictions debuff;
    SpiritPhase spirit;
    double rising=0,down=0,riseCd=0,nellTime=0,barrierTime=0,leadership=0,lightStep=0;
    int barrierHP=0;
    double critProgress=0.,bleeding=0.,orbTime=0.,orbCooldown=0.;
    int quickCounter=0;
    double mp=MaxMP,fury=0,frozen=0,specialCd=0,empower=0,vengeance=0;
    double itemCd[4]={};int consumed[4]={};
    int remaining(int slot)const{return info(setup.belt.at(slot)).uses-consumed[slot];}
    Throw airborne[2];
    double corrosion=0,darkness=0,burn=0;
    V flames;
    int armorDamage=0;
    double poiseDamage=0;
    static constexpr double MaxPoise=580.;
    double poiseRemaining()const{
        if(move==Move::Stunned||move==Move::Collapse)return 0.;
        return 1.-clamp01(move==Move::Break?stagger/need():poiseDamage/MaxPoise);
    }
    State state=State::Ready;
    Reason reason=Reason::None;
    Move move=Move::Hunt,lastHit=Move::Hunt;
    V hero{0,-4.5},boss{0,2.4},face{0,-1},aim{0,1},target=hero,origin,marked,forced;
    V post[2]={{-Arena::pillarDistance,0},{Arena::pillarDistance,0}};
    bool pillar[2]={true,true};
    double radius=Arena::outer, elapsed=0, left=0, duration=1, meter=68, stagger=0;
    double dodge=0,evade=0,push=0,stun=0,ward=0,taunt=0,flash=0,hitFlash=0;
    V sanctum;
    double aegis=0;
    bool protectedByGuardian()const{return aegis>0&&(hero-sanctum).len()<=10.;}
    double riposte=0,fortified=0;
    int volleys=0,bulletSequence=0;
    double cool[10]={},castLeft=0,recovery=0,charge=0,boost=1,queuedTime=0;
    BossHP health=MaxBoss;
    bool ghost()const{return phase==2&&health<=GhostHP;}
    int hp=MaxHP,phase=0,cycle=0,counters=0,landed=0,taken=0,heads=0;
    int cast=-1,queued=-1,combo=0,action=-1;
    bool armor=true,guard=false,rushHit=false,charging=false;
    BladeContact previousEdge{};
    bool sampled=false,edgeHit=false,edgeSound=false;
    double prevBasic=-1;
    std::vector<Event> events;
    void start(){Setup saved=setup;Defense gear=defense;*this=Raid{};setup=saved;defense=gear;state=State::Active;begin(Move::Aim,3.25);}
    void emit(FX fx,V p,int n=0,Zone z={}){events.push_back({fx,p,n,z});}
    void lose(Reason why){state=State::Lost;reason=why;emit(FX::Death,hero);}
    void begin(Move m,double time){
        move=m;left=duration=time;origin=boss;
        if(m==Move::Stunned||m==Move::Break)poiseDamage=0;
        sampled=edgeHit=edgeSound=false;
        if(m==Move::Mark||m==Move::Rain||m==Move::Leap)marked=m==Move::Leap?hero.cap(radius-1.7):hero;
        if(m==Move::Counter||m==Move::Break||m==Move::Aim||m==Move::Hook) emit(FX::Warn,boss);
    }
    bool front() const {return (hero-boss).unit().dot(face)>=.5;}
    bool blue() const {return move==Move::Counter && left<=.74;}
    double progress() const {return clamp01(1-left/duration);}
    double need() const {return phase?112:96;}
    double nextRadius() const {return Arena::edge(phase+1);}
    double rushLength() const {
        double k=origin.dot(face);
        return -k+std::sqrt(std::max(0.,k*k+(radius-1.6)*(radius-1.6)-origin.dot(origin)));
    }
    std::vector<Zone> areas() const {
        // Only arena-wide patterns should reach the far edge. Melee ranges
        // and the widths of all safe gaps stay in the same world units.
        const double span=radius+boss.len();
        switch(move){
        case Move::Aim:case Move::Rush:return {{Shape::Line,origin,face,rushLength()+chargeReach,1.44}};
        case Move::Cleave:return {{Shape::Fan,boss,face,7.8,1.43}};
        case Move::Return:return {{Shape::Fan,boss,face*(-1),7.8,1.58}};
        case Move::Quake:return {{Shape::Circle,boss,{},4.75,0}};
        case Move::Flare:return {{Shape::Circle,boss,{},span,4.75}};
        case Move::Mark:return {{Shape::Circle,marked,{},3.25,0}};
        case Move::Counter:return {{Shape::Fan,boss,face,12,2.1}};
        case Move::Cross:case Move::Twist:{
            V f=move==Move::Twist?face.rot(Pi/4):face;
            return {{Shape::Line,boss-f*span,f,2*span,1.26},{Shape::Line,boss-f.side()*span,f.side(),2*span,1.26}};
        }
        case Move::Hook:return {{Shape::Fan,boss,face,5.45,spirit.active?1.38:.55}};
        case Move::Wheel:return {{Shape::Circle,boss,{},8.6,2.83}};
        case Move::Spokes:case Move::Afterspin:{
            std::vector<Zone> result;
            for(int i=0;i<4;i++)result.push_back({Shape::Fan,boss,face.rot((i+(move==Move::Spokes?0:.5))*Pi/2),span,.372});
            return result;
        }
        case Move::Rain:{
            std::vector<Zone> result={{Shape::Circle,marked,{},2.4,0}};
            for(int i=0;i<5;i++)result.push_back({Shape::Circle,marked+polar(2*Pi*i/5)*5.8,{},1.94,0});
            return result;
        }
        case Move::Scissor:return {{Shape::Line,boss+face.side()*3.25-face*span,face,2*span,1.5},
                                   {Shape::Line,boss-face.side()*3.25-face*span,face,2*span,1.5}};
        case Move::Leap:return {{Shape::Circle,marked,{},3.9,0}};
        case Move::Volley:return {{Shape::Line,boss,face,14,1.01},{Shape::Line,boss,face.rot(.79),14,1.01},
                                  {Shape::Line,boss,face.rot(-.79),14,1.01}};
        case Move::Blast:return {{Shape::Fan,boss,face,7.2,2.29}};
        case Move::Rebound:return {{Shape::Circle,boss,{},5.12,2.48}};
        case Move::Collapse:return {{Shape::Circle,{},{},radius,nextRadius()}};
        default:return {};
        }
    }
    // Once the charge starts the path behind the boss is safe. The moving
    // front only damages the hero when it reaches their collision circle.
    static constexpr double chargeReach=1.10;
    bool rushContact(const Zone& path)const{
        return !rushHit && std::abs((hero-boss).dot(face))<=chargeReach+HeroRadius &&
               path.hits(hero,HeroRadius);
    }
    std::vector<Zone> warnings()const{
        if(state!=State::Active || (move==Move::Rush && rushHit)||edgeHit)return {};
        auto result=areas();
        if(sampled&&(move==Move::Cleave||move==Move::Return)){
            auto& fan=result.front();
            double angle=std::atan2(previousEdge.direction.dot(fan.face.side()),previousEdge.direction.dot(fan.face));
            double past=std::clamp(angle+fan.width-.045,0.,fan.width*2.);
            fan.face=fan.face.rot(past*.5);
            fan.width-=past*.5;
            if(fan.width<.001)return {};
        }
        if(move==Move::Rush){
            auto& line=result.front();
            double past=std::max(0.,(boss-origin).dot(face)-chargeReach);
            line.o=line.o+face*past;
            line.range-=past;
        }
        return result;
    }
    bool threatened(const std::vector<Zone>& zones)const{
        return std::any_of(zones.begin(),zones.end(),[&](const Zone& z){return z.hits(hero,HeroRadius);});
    }

#include "Combat/WarlordControl.inl"

    double remainingTime()const{
        return std::max(0.,std::min(Limit-elapsed,spirit.active?SpiritPhase::limit-spirit.time:double(Limit)));
    }
    void startSpirit(){
        spirit.enter();armor=false;poiseDamage=0;cycle=0;
        begin(Move::ToCenter,1.25);emit(FX::Rise,boss);
    }
    bool counterSpirit(int i,const Zone& z){
        auto& phantom=spirit.rush;
        if(!setup.counter(i)||!phantom.accepts(hero,z))return false;
        ++counters;++spirit.parries;
        spirit.plates=std::max(0,spirit.plates-1);
        spirit.gauge=std::min(100.,spirit.gauge+20.);
        meter=std::min(100.,meter+18);
        emit(FX::Parry,phantom.pos(),2);
        phantom={};
        return true;
    }
    void updateSpirit(double dt){
        spirit.time+=dt;
        if(spirit.sword>0){
            const double old=spirit.sword;
            spirit.sword=std::max(0.,old-dt);
            if((old>.54&&spirit.sword<=.54)||spirit.sword==0){
                emit(FX::Sword,spirit.cut.o,spirit.sword==0?2:1,spirit.cut);
                if(spirit.cut.hits(boss,BossRadius))hitBoss(12000,0,false);
                if(state!=State::Active)return;
            }
        }
        auto& echo=spirit.rush;
        if(!echo.live()&&(spirit.time>=spirit.nextSummon||spirit.time>=spirit.nextCrossing)){
            spirit.summon(hero,radius);emit(FX::Warn,echo.from);
        }
        if(!echo.live())return;
        bool blueBefore=echo.blue(),movingBefore=echo.moving();
        bool hit=echo.advance(dt,hero);
        if(!blueBefore&&echo.blue())emit(FX::Prime,echo.from,10);
        if(!movingBefore&&echo.moving())emit(FX::Rush,echo.from);
        if(hit)impact(Move::Rush,4100,6.3,echo.dir);
        if(echo.distance()>=echo.length)echo={};
    }
    void spiritMove(){
        face=(hero-boss).unit();
        if(spirit.grabDue(health)){
            ++spirit.grabs;begin(Move::Hook,1.03);return;
        }
        constexpr Move moves[]={Move::Cleave,Move::Quake,Move::Cross,Move::Volley,Move::Blast,Move::Mark,Move::Wheel,Move::Spokes};
        begin(moves[cycle++%8],1.18);
    }
    void decide(){
        if(spirit.active){spiritMove();return;}
        static constexpr Move seq[]={Move::Cleave,Move::Quake,Move::Counter,Move::Mark,Move::Cross,Move::Wheel,Move::Aim,Move::Counter,Move::Volley,Move::Leap,Move::Hook,Move::Rain,Move::Scissor,Move::Spokes,Move::Blast,Move::Counter};
        const Move choice=armor?Move::Aim:seq[cycle++%16];
        face=(hero-boss).unit();
        double wind=choice==Move::Aim?2.4:choice==Move::Counter?1.55:choice==Move::Hook?1.6:choice==Move::Leap?1.76:choice==Move::Rain?1.45:1.22;
        begin(choice,wind*(1-.09*phase));
    }
    // Resolve only the portion of the weapon arc traversed since the preceding
    // physics tick. The shaft covers the inside, except for the wheel's safe eye.
    void sweepBlade(BladeSource* source){
        bool wheel=move==Move::Wheel;
        double span=wheel?duration*.76:move==Move::Return?.475:.55;
        if(left>span)return;
        auto envelope=areas().front();
        double t=clamp01(1.-left/span);
        double f=t*t*(3.-2.*t);
        // Standalone simulation and skill preview have no scene or pose solver.
        BladeContact edge=source?source->bladeAt(*this):BladeContact{
            wheel?face.rot(-1.25-2.*Pi*f):envelope.face.rot(-2.04+3.84*f),envelope.range};
        if(!sampled)previousEdge=edge;
        V start=previousEdge.direction;
        double turn=std::atan2(start.side().dot(edge.direction),start.dot(edge.direction));
        Zone slice{Shape::Fan,boss,start.rot(turn*.5),std::max(previousEdge.reach,edge.reach),
                   .045+std::abs(turn)*.5};
        previousEdge=edge;sampled=true;
        if(!edgeSound&&(wheel||slice.hits(boss+envelope.face*4.,0.)||left<=0)){
            edgeSound=true;
            emit(FX::Crush,boss,0,slice);
        }
        if(!edgeHit&&envelope.hits(hero,HeroRadius)&&slice.hits(hero,HeroRadius)){
            edgeHit=true;
            hurt(move==Move::Return?3000:3900,phase==2?4.9:3.7,hero-boss);
        }
    }
    void enemy(double dt,BladeSource* source=nullptr){
        left-=dt;
        if(move==Move::Counter && left<=.74 && left+dt>.74)emit(FX::Prime,boss,10);
        if(move==Move::Hunt&&!spirit.hold){
            V v=hero-boss;face=v.unit();
            if(!spirit.active&&v.len()>3.18)boss=boss+face*std::min(v.len()-3.18,dt*(3.7+.4*phase));
        }
        if(move==Move::Aim && left>.85)face=(hero-boss).unit();
        if(move==Move::Counter && left>.76)face=(hero-boss).unit();
        if(move==Move::ToCenter)boss=origin*(1-progress());
        if(move==Move::Rush){
            boss=origin+face*(rushLength()*progress());
            for(int j=0;j<2;j++)if(pillar[j] && (boss-post[j]).len()<=2.18){
                pillar[j]=false;armor=false;begin(Move::Stunned,4.5);emit(FX::Shatter,post[j]);return;
            }
            if(rushContact(areas().front())){
                rushHit=true;hurt(4600,5.3,face);
            }
        }
        bool direct=move==Move::Cleave||move==Move::Return||move==Move::Wheel;
        if(direct&&state==State::Active){
            auto attack=move;
            sweepBlade(source);
            if(move!=attack)return;
        }
        if(left>0 || state!=State::Active)return;
        switch(move){
        case Move::Hunt:decide();return;
        case Move::Aim:rushHit=false;begin(Move::Rush,std::max(.12,rushLength()/23.));return;
        case Move::ToCenter:
            if(spirit.active){boss={};face=(hero-boss).unit();begin(Move::Wheel,1.58);return;}
            stagger=0;begin(Move::Break,5.4);return;
        case Move::Break:lose(Reason::BreakFail);return;
        case Move::Collapse:
            radius=nextRadius();++phase;pillar[0]=pillar[1]=false;cycle=phase==1?7:13;
            emit(FX::Shatter,boss);
            if(hero.len()+HeroRadius>=radius){lose(Reason::Fall);return;}
            begin(Move::Stunned,2.7);return;
        case Move::Rush:case Move::Stunned:begin(Move::Hunt,1.0);return;
        default:break;
        }
        const auto zones=direct?std::vector<Zone>{}:areas();
        const bool struck=threatened(zones);
        for(const auto& z:zones)emit(FX::Crush,z.o,0,z);
        if(move==Move::Leap)boss=marked;
        if(struck){
            bool big=move==Move::Counter;
            hurt(big?7600:3900,big?7.5:phase==2?4.9:3.7,hero-(move==Move::Mark||move==Move::Rain?marked:boss));
            if(state!=State::Active)return;
        }
        if(spirit.hold>0)begin(Move::Hunt,1.58);
        else if(move==Move::Cleave)begin(Move::Return,.79);
        else if(move==Move::Quake)begin(Move::Flare,1.07);
        else if(move==Move::Cross)begin(Move::Twist,.99);
        else if(move==Move::Spokes)begin(Move::Afterspin,1.14);
        else if(move==Move::Blast)begin(Move::Rebound,.91);
        else begin(Move::Hunt,1.68-phase*.23);
    }
    void tick(const Input& in,double dt,BladeSource* source=nullptr){
        if(state!=State::Active)return;
        elapsed+=dt;if(elapsed>=Limit||(spirit.active&&spirit.time+dt>=SpiritPhase::limit)){lose(Reason::Enrage);return;}
        control(in,dt);if(state!=State::Active)return;
        if(hero.len()>radius){lose(Reason::Fall);return;}
        if(spirit.active){updateSpirit(dt);if(state!=State::Active)return;}
        enemy(dt,source);
        if(move!=Move::Rush && move!=Move::ToCenter && push<=0 && (hero-boss).len()<MeleeStop){
            hero=(boss+(hero-boss).unit()*MeleeStop).cap(radius-.33);
        }
    }
};
}
