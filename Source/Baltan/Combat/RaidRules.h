#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "../ArkPassive.h"
#include "../BattleItems.h"
#include "../HellStats.h"
#include "../Defense.h"

// All ground positions are in metres. The simulation is independent of the renderer.
namespace Forge {
constexpr double Pi=3.141592653589793, HeroRadius=.32, BossRadius=1.42;
// Metres. The mesh, fall checks, charge, HUD and scripted captures all use these edges.
struct Arena {
    static constexpr double outer=17., middle=14., inner=10.5;
    static constexpr double pillarDistance=11.5;
    static constexpr double edge(int phase){return phase==0?outer:phase==1?middle:inner;}
};
struct V {
    double x=0,y=0;
    V operator+(V v) const {return {x+v.x,y+v.y};}
    V operator-(V v) const {return {x-v.x,y-v.y};}
    V operator*(double s) const {return {x*s,y*s};}
    double dot(V v) const {return x*v.x+y*v.y;}
    V side() const {return {-y,x};}
    double len() const {return std::sqrt(dot(*this));}
    V unit() const {double n=len();return n>.00001?*this*(1/n):V{0,1};}
    V cap(double n) const {return len()>n?unit()*n:*this;}
    V rot(double a) const {return *this*std::cos(a)+side()*std::sin(a);}
};
inline V polar(double a){return {std::cos(a),std::sin(a)};}
inline double clamp01(double x){return std::clamp(x,0.,1.);}
enum class Shape {Circle,Line,Fan};
struct Zone {
    Shape type=Shape::Circle;
    V o,face;
    double range=0, width=0; // inner radius, half-width or half-angle
    bool hits(V p,double radius) const {
        V v=p-o;
        double d=v.len(),x=v.dot(face),y=std::abs(v.dot(face.side()));
        if(type==Shape::Circle)return d<=range+radius && d+radius>=width;
        if(type==Shape::Line)
            return std::hypot(x-std::clamp(x,0.,range),std::max(0.,y-width))<=radius;
        if(d>range+radius)return false;
        if(x>=d*std::cos(width))return true;
        V edge=face.rot(v.dot(face.side())>=0?width:-width);
        return (v-edge*std::clamp(v.dot(edge),0.,range)).len()<=radius;
    }
};
enum class State {Ready,Active,Won,Lost};
enum class Reason {None,Damage,Fall,Enrage,BreakFail};
enum class Move {Hunt,Aim,Rush,Cleave,Return,Quake,Flare,Cross,Twist,Mark,Counter,Stunned,ToCenter,Break,Collapse,Hook,Wheel,Spokes,Afterspin,Rain,Scissor,Leap,Volley,Blast,Rebound};
struct Raid;
struct BladeContact { V direction; double reach; };
struct BladeSource {
    virtual BladeContact bladeAt(const Raid& r)=0;
    virtual ~BladeSource()=default;
};
constexpr double MeleeStop=2.09;
enum class FX {Cast,Hit,Head,Hurt,Guard,Evade,Crush,Parry,Shatter,Burst,Heal,Miss,Warn,Victory,Death,Dry,Power,Block,Drink,Prime,GuardOn,GuardOff,Grenade,Cleanse,Rise,Rush,Sword};
struct Event { FX type; V at; int value=0; Zone area={}; };
struct Skill {
    double cd,wind,recovery;
    int dmg,poise;
    Shape type;
    double reach,width;
};
// Spear Shot, Dash Upper Fire, Counter Gunlance, Burst Cannon,
// Bash, Fire Bullet, Shield Shock, Charged Stinger, Guardian, LMB.
constexpr Skill redKit[]={
    {7,.3,.23,1060,30,Shape::Line,5.8,.67},
    {7,.115,.17,741,33,Shape::Fan,3.12,.99},
    {12,.052,.09,1600,38,Shape::Fan,4.9,1.02},
    {12,.117,.41,2490,54,Shape::Fan,5.76,.55},
    {5,.078,.18,372,26,Shape::Fan,2.78,1.1},
    {4,.134,.17,692,31,Shape::Line,5.2,.74},
    {8,.327,.19,931,39,Shape::Circle,3.32,0},
    {11,.135,.36,2040,48,Shape::Line,7.35,.88},
    {180,.62,.48,2780,78,Shape::Circle,10,0},
    {.44,.148,.235,116,6,Shape::Line,3.25,.44}
};
constexpr Skill blueKit[]={
    {5,.068,.21,370,24,Shape::Fan,3.2,1.22},
    {6,.32,.22,715,26,Shape::Circle,3.57,0},
    {5,.19,.31,789,32,Shape::Fan,3.5,1.14},
    {9,.52,.37,1430,47,Shape::Circle,4.86,0},
    {16,.14,.19,185,12,Shape::Circle,6.2,0},
    redKit[6],
    {40,0,.08,0,0,Shape::Circle,0,0},
    {12,.6,.28,1360,48,Shape::Line,6.4,1.08},
    redKit[8],
    {.44,.14,.22,122,6,Shape::Line,3.2,.46}
};
// Logical skill ids stay stable while the eight physical key bindings can move.
constexpr Skill hellKit[]={
    blueKit[0],redKit[1],redKit[2],blueKit[2],blueKit[4],redKit[5],blueKit[6],
    blueKit[7],redKit[8],blueKit[9]
};
struct Setup {
    bool blue=false,nell=false;
    Belt belt;
    bool guide=false;
    Coordination profiles[3]={Coordination::standard(false),Coordination::standard(true),Coordination::hell()};
    int page()const{return guide?2:int(blue);}
    void select(int n){blue=n!=0;guide=n==2;}
    const Coordination& profile()const{return profiles[page()];}
    Coordination& profile(){return profiles[page()];}
    using Id=Warlord::Id;
    // Combat index 9 is the basic attack. Reserve slots exist only in the editor.
    Id ability(int i)const{return i>=0&&i<=8?catalogId(i):Id::Count;}
    Id catalogId(int i)const{
        if(i<0||i>=Warlord::slotCount)return Id::Count;
        if(i==8)return profile().layout[8]?Id::JudgmentSpear:Id::Guardian;
        if(profile().layout[0])return Id(profile().layout[i]-1);
        if(i<8)return i==6&&!blue&&nell?Id::Nell:Warlord::presets[page()][i];
        int remaining=i-9;
        for(int n=0;n<Warlord::normalCount;n++)if(equipped(Id(n))<0&&remaining--==0)return Id(n);
        return Id::Count;
    }
    int equipped(Id id)const{
        for(int i=0;i<9;i++)if(ability(i)==id)return i;
        return -1;
    }
    int slotOf(Id id)const{
        for(int i=0;i<Warlord::slotCount;i++)if(catalogId(i)==id)return i;
        return -1;
    }
    bool bindSkill(Id id,int key){
        auto& c=profile();
        if(key==8&&Warlord::awakening(id)){c.layout[8]=int(id==Id::JudgmentSpear);return true;}
        if(key<0||key>=8||!Warlord::normal(id))return false;
        int from=slotOf(id),to=c.order[key];
        if(from<0)return false;
        if(from<8){std::swap(c.order[binding(from)],c.order[key]);return true;}
        // Materialize the preset once, before changing any slot.
        if(!c.layout[0]){
            auto all=c.layout;
            for(int j=0;j<Warlord::slotCount;j++)if(j!=8)all[j]=int(catalogId(j))+1;
            c.layout=all;
        }
        std::swap(c.layout[from],c.layout[to]);
        std::swap(c.levels[from],c.levels[to]);
        std::swap(c.runes[from],c.runes[to]);
        std::swap(c.gems[from],c.gems[to]);
        std::swap(tree[page()][from],tree[page()][to]);
        return true;
    }
    bool extended()const{
        auto& c=profile();
        if(c.layout[0]||c.layout[8])return true;
        for(int i=9;i<Warlord::slotCount;i++){
            auto& branch=tree[page()][i];
            if(c.levels[i]!=1||c.gems[i]||c.runes[i]!=Rune::None||branch[0]||branch[1]||branch[2])return true;
        }
        return false;
    }
    void toggleNell(){
        if(!extended()){nell=!nell;return;}
        bindSkill(ability(6)==Id::Nell?Id::ShieldShock:Id::Nell,binding(6));
    }
    double identityCooldown()const{return (blue?16.:28.)*(profile().identityGem?.84:1.);}
    int binding(int skill)const{
        for(int j=0;j<8;j++)if(profile().order[j]==skill)return j;
        return skill;
    }
    int evo(int i)const{return profile().ark.evolution[i];}
    int trait(int i)const{return profile().ark.enlightenment[i];}
    Book book()const{return {{50*evo(0),50*evo(1),50*evo(3),50*evo(5)}};}
    bool lance(int i)const{return !blue&&ability(i)<=Id::BurstCannon;}
    double seal(Seal id,double base)const{return profile().bonus(id,base);}
    bool rune(int i,Rune id)const{return i>=0&&i<8&&profile().runes[i]==id;}
    double critChance(int i)const{return clamp01(book().critical()+(lance(i)?.15*trait(0):0)+.04*evo(8)+.12*evo(13));}
    double critPower(int i)const{return 2.+(lance(i)?trait(1)/6.:0)+.16*evo(14);}
    double dodgeCooldown()const{return (5.-.2*trait(4))*(1.-book().cooldown());}
    double riseCooldown()const{return 30.*(1.-book().cooldown());}
    bool nellSkill()const{return equipped(Id::Nell)>=0;}
    double nellReduction()const{
        constexpr int dr[]={0,10,11,12,13,15,17,19,21,23,25,25,25};
        int i=equipped(Id::Nell);
        return i<0?0.:node(i,1)==0?.41:dr[profile().levels[i]]*.01;
    }
    double speed()const{return 1.;}
    int shieldPower()const{return hpUnits((blue?111+18*trait(0):92)+2*evo(4));}
    bool barrier()const{return nellSkill();}
    bool counter(int i)const{return ability(i)==Id::Bash||ability(i)==Id::DashUpperFire;}
    bool chargeable(int i)const{return ability(i)==Id::SpearShot||ability(i)==Id::BurstCannon||ability(i)==Id::ChargedStinger;}
    int tree[3][Warlord::slotCount][3]={{},{{},{},{},{},{},{},{2,1,1}},{{2,1,0},{0,2,1},{2,0,0},{0,0,0},{2,2,0},{1,2,0},{2,1,1},{1,2,0}}};
    void resetPage(){
        Setup original;
        profiles[page()]=original.profiles[page()];
        if(!blue)nell=false;
        for(int j=0;j<Warlord::slotCount;j++)for(int k=0;k<3;k++)tree[page()][j][k]=original.tree[page()][j][k];
    }
    int node(int i,int tier)const{return i<8?choice(i,tier):-1;}
    int choice(int i,int tier) const {
        constexpr int unlock[]={4,7,10};
        return i>=0&&i!=8&&i<Warlord::slotCount&&profile().levels[i]>=unlock[tier]?tree[page()][i][tier]:-1;
    }
    int cost(int i) const {
        constexpr int costs[]={51,74,92,141,89,94,96,126};
        if(i<0||i>=8)return 0;
        int mp=costs[i];
        if(profile().layout[0]){
            constexpr int practice[]={45,65,94,74,126,92,51,141,92,51,74,141,80,126,89,94,96};
            mp=practice[int(ability(i))];
            for(int j=0;j<8;j++)if(Warlord::presets[page()][j]==ability(i))mp=costs[j];
        }
        double m=manaUnits(mp)*(node(i,0)==1?.65:1.);
        m*=1.-.10*evo(6)-.06*evo(7)-.1*evo(12);
        if(ability(i)==Id::Nell&&node(i,0)==1)m*=.33/.65;
        if(rune(i,Rune::Focus))m*=.60;
        return int(std::lround(m));
    }
    void applyCoordination(int i,Skill& v)const{
        if(i==9)return;
        double evolution=1.+.05*evo(7)+.05*evo(8)+.10*evo(9)+.05*evo(10)+.04*evo(14);
        if(i<8){
            evolution+=.05*evo(7)+.05*evo(12)+.08*evo(15);
            v.cd*=1.-.07*evo(6)-.07*evo(12);
            v.cd*=1.-.04*evo(10);
            v.cd*=1.-.03*evo(16);
            v.cd*=1.-seal(Seal::ManaStream,.08);
            if(rune(i,Rune::Gale)){v.wind/=1.14;v.recovery/=1.14;}
            double stagger=(rune(i,Rune::Overwhelm)?1.3:rune(i,Rune::EpicOverwhelm)?1.2:1.)*(1.+seal(Seal::VitalPoint,.30));
            v.poise=int(std::lround(v.poise*stagger));
            v.dmg=int(std::lround(v.dmg*std::pow(1.08,profile().levels[i]-10)));
        }
        if(i==8)v.cd*=1.-seal(Seal::Awakening,.44);
        v.dmg=int(std::lround(v.dmg*evolution));
    }
    double dealt(int i,bool head,bool shielding,bool staggered,int hp)const{
        double factor=(1.+seal(Seal::Grudge,.18))*(1.+seal(Seal::CursedDoll,.14));
        if(head)factor*=1.+seal(Seal::MasterBrawler,.20);
        if(shielding)factor*=1.+seal(Seal::Barricade,.14)+.04*evo(11);
        if(hp>=MaxHP*8/10)factor*=1.+seal(Seal::Stabilized,.14);
        if(chargeable(i))factor*=1.+seal(Seal::SuperCharge,.18)+.03*trait(2);
        if(i<8){
            if(blue)factor*=1.+.03*trait(1);
            if(spec(i).type==Shape::Circle)factor*=1.+seal(Seal::HitMaster,.14);
            factor*=1.+seal(Seal::ManaEfficiency,.12);
        }
        if(staggered)factor*=1.+.02*evo(2)+.05*evo(17);
        return factor;
    }
    Skill spec(int i) const {
        if(i<0||i>9)return {};
        Skill v=blue?blueKit[i]:redKit[i];
        // Practice balance uses the ability, independent of its current key.
        if(i<8){
            constexpr Skill normalSkills[]={
                {5,.13,.17,480,18,Shape::Line,4.4,.56},
                {9,.24,.23,880,30,Shape::Fan,3.78,.85},
                redKit[5],redKit[1],redKit[7],redKit[2],redKit[0],redKit[3],
                blueKit[2],blueKit[0],blueKit[1],blueKit[3],
                {24,.28,.26,680,25,Shape::Line,7.5,.75},
                blueKit[7],blueKit[4],blueKit[5],blueKit[6]
            };
            v=normalSkills[int(ability(i))];
            if(!blue&&ability(i)==Id::Bash)v=redKit[4];
            if(ability(i)==Id::Nell)v.cd=node(i,0)==2?32.:40.;
        }else if(i==8&&ability(8)==Id::JudgmentSpear)v={180,.74,.48,3850,88,Shape::Circle,8,0};
        if(i<8){
            // T3 level 8 cooldown gems on the eight active skills, three damage gems.
            v.cd*=((profile().gems[i]&2)?.84:1.)*(1.-book().cooldown());
            double coeff=guide?.95:blue?.115:.155;
            if(!lance(i))coeff*=1.+book().normalBonus();
            v.dmg=int(std::lround(v.dmg*coeff*((profile().gems[i]&1)?1.24:1.)));
            v.poise=int(std::lround(v.poise*(1.+book().staggerBonus())));
        }
        if(i==8)v.cd*=1.-book().cooldown();
        applyCoordination(i,v);
        if(i>=8)return v;
        if(ability(i)==Id::Nell)return v;
        if(node(i,0)==0)v.wind*=.88;
        if(node(i,0)==2)v.cd*=.9;
        if(node(i,1)==1)v.poise+=13;
        if(node(i,1)==2){v.reach*=1.18;v.width*=1.14;}
        if(node(i,2)==1)v.recovery*=.76;
        if(node(i,2)==0)v.dmg=int(v.dmg*1.06);
        return v;
    }

};
struct Input {
    V mouse;
    int pressed=-1,item=-1;
    bool special=false,interact=false,sidereal=false;
    bool move=false, basic=false, hold=false, guard=false, jump=false, stop=false;
};
struct Throw {
    Item type{};
    V from,to;
    double left=0;
    static constexpr double flight=.38;
};
// A second actor with its own clock. The warning and swept collision use the same ray.
struct GhostRush {
    V from{},dir{};
    double age=0,wind=0,length=0;
    bool interruptible=false,spent=false;
    static constexpr double speed=21.,window=.80,halfWidth=1.15,body=1.09;
    bool live()const{return wind>0;}
    bool moving()const{return live()&&age>=wind;}
    bool blue()const{return live()&&interruptible&&age>=wind-window&&age<wind;}
    double distance()const{return std::clamp((age-wind)*speed,0.,length);}
    V pos()const{return from+dir*distance();}
    Zone lane()const{return {Shape::Line,pos(),dir,length-distance(),halfWidth};}
    bool accepts(V player,const Zone& weapon)const{
        return blue()&&(player-from).unit().dot(dir)>=.5&&weapon.hits(from,body);
    }
    void spawn(V point,V forward,bool canCounter){
        *this={};from=point;dir=forward.unit();interruptible=canCounter;
        wind=canCounter?2.12:1.14;
        length=std::max(0.,-2.*from.dot(dir));
    }
    bool advance(double dt,V player){
        V old=pos();age+=dt;
        if(!moving()||spent)return false;
        Zone crossed{Shape::Line,old,dir,(pos()-old).len(),halfWidth};
        spent=crossed.hits(player,HeroRadius);
        return spent;
    }
};
struct SpiritPhase {
    bool active=false;
    int plates=0,parries=0,grabs=0,sideRuns=0,summons=0;
    double time=0,nextSummon=2.5,nextCrossing=20.,hold=0;
    double gauge=0,sword=0;
    V caught;
    Zone cut;
    GhostRush rush;
    static constexpr double limit=180.;
    void enter(){*this={};active=true;plates=8;gauge=40;}
    double scale()const{return 1.-.10*plates;}
    bool grabDue(BossHP hp)const{
        constexpr int thresholds[]={90,50,20};
        return grabs<3&&hp<=GhostHP*thresholds[grabs]/100;
    }
    void summon(V hero,double radius){
        // An advancing phantom faces centre. The shorter tell cuts across the arena off centre.
        if(time>=nextCrossing){
            V d=polar((.23+.37*sideRuns)*Pi);
            double offset=(sideRuns%2?1.:-1.)*3.35;
            rush.spawn(d.side()*offset-d*std::sqrt(radius*radius-offset*offset),d,false);
            nextCrossing+=sideRuns++?10.:13.;
        }else{
            constexpr double turns[]={.29,-.39,.54,-.24,.38,-.49,.21,-.35};
            V side=hero.len()>.01?hero.unit():V{0,-1};
            int slot=summons++%8;
            rush.spawn(side.rot(Pi*turns[slot])*(radius-1.26),side.rot(Pi*turns[slot])*(-1),true);
            nextSummon=time+7.1+(slot%3)*.26;
        }
    }
};
} // namespace Forge
