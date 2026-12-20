#pragma once
#include <algorithm>
#include <array>
#include <string>
#include "WarlordLoadout.h"

namespace Forge {
// The Hell book has no leap track. The first six ranks are the only combat stat source.
struct ArkPage {
    std::array<int,18> evolution{};
    std::array<int,5> enlightenment{};
    static constexpr int caps[]={40,30,20};
    static constexpr int budgets[]={90,72};
    static constexpr int evoLimits[]={30,30,30,30,30,30,2,2,2,3,2,3,2,2,2,2,2,2};
    static constexpr int classLimits[]={1,3,3,5,5};
    static constexpr int cost(int tab,int i){return tab==0?(i<6?1:10):(i==0?24:i<3?8:2);}
    static constexpr int limit(int tab,int i){return tab==0?evoLimits[i]:classLimits[i];}
    int rank(int tab,int i)const{return tab==0?evolution[i]:enlightenment[i];}
    int spent(int tab,int tier=-1)const{
        int total=0;
        for(int i=0;i<(tab==0?18:5);++i)
            if(tier<0||i/6==tier)total+=rank(tab,i)*cost(tab,i);
        return total;
    }
    bool valid()const{
        for(int tab=0;tab<2;tab++){
            for(int i=0;i<(tab?5:18);++i)if(rank(tab,i)<0||rank(tab,i)>limit(tab,i))return false;
            if(spent(tab)>budgets[tab])return false;
        }
        for(int t=0;t<3;t++){
            if(spent(0,t)>caps[t])return false;
            if(t&&spent(0,t)&&spent(0,t-1)<20)return false;
        }
        const auto& p=enlightenment;
        if(p[1]&&!p[0])return false;
        if((p[2]||p[3])&&p[1]<3)return false;
        return !p[4]||p[2]>0;
    }
    bool change(int tab,int i,int delta){
        if(tab<0||tab>1||i<0||i>=(tab?5:18))return false;
        int& n=tab?enlightenment[i]:evolution[i];
        int old=n;
        for(int j=0;j<std::abs(delta);++j){
            int dir=delta>0?1:-1;n+=dir;
            if(!valid()){n-=dir;break;}
        }
        return n!=old;
    }
    void recommend(int tab,bool blue,bool stagger=false){
        if(tab==0){
            if(stagger)evolution={0,0,0,30,0,10,2,0,0,0,1,0,2};
            else if(blue)evolution={10,30,0,0,0,0,2,0,0,0,1,0,2};
            else evolution={28,0,0,12,0,0,0,2,0,1,0,0,0,0,2};
        }else enlightenment=stagger?std::array<int,5>{1,3,1,5,3}:std::array<int,5>{1,3,3,0,0};
    }
};

enum class Seal { Grudge, SuperCharge, MasterBrawler, Barricade, CursedDoll, Awakening,
                  VitalPoint, SpiritAbsorption, Stabilized, HeavyArmor, ManaEfficiency, HitMaster, Drops, ManaStream, None };
enum class Rune { None, Gale, Overwhelm, Focus, Wealth, IronWall, QuickRecharge, Bleed, Cleanse, EpicQuick, EpicOverwhelm, Count };
constexpr int SealCount=int(Seal::None),RuneCount=int(Rune::Count);
struct Coordination {
    ArkPage ark;
    std::array<int,8> order{0,1,2,3,4,5,6,7};
    static constexpr int slotsCount=Warlord::slotCount;
    std::array<int,slotsCount> layout{}; // 0 = preset, otherwise normal skill ID + 1. Index 8 selects awakening.
    std::array<int,slotsCount> levels{10,10,10,12,10,10,10,11,1,1,1,1,1,1,1,1,1,1};
    std::array<int,slotsCount> gems{}; // 1 damage, 2 cooldown
    int identityGem=0;
    std::array<Rune,slotsCount> runes{};
    std::array<Seal,5> engravings{Seal::None,Seal::None,Seal::None,Seal::None,Seal::None};
    std::array<int,5> stones{};
    static constexpr int points[]={0,0,1,2,4,8,12,20,28,36,48,54,60};
    static constexpr int skillBudget=404,gemLimit=11,stoneBudget=6;
    static constexpr int runeSlots[]={0,2,2,2,1,2,2,1,1,1,1};
    static Coordination standard(bool blue){
        Coordination c;
        c.ark.recommend(0,blue);c.ark.recommend(1,blue);
        std::fill_n(c.gems.begin(),8,2);c.gems[blue?1:0]=c.gems[3]=c.gems[7]=3;
        using enum Seal;
        c.engravings=blue?std::array{Grudge,Barricade,Stabilized,ManaEfficiency,HitMaster}
                         :std::array{Grudge,Barricade,CursedDoll,SuperCharge,MasterBrawler};
        c.stones=blue?std::array{3,3,0,0,0}:std::array{0,0,0,2,4};
        c.runes={Rune::Overwhelm,Rune::Gale,Rune::Overwhelm,Rune::Gale,Rune::Wealth,
                 Rune::Bleed,Rune::Focus,Rune::Focus};
        return c;
    }
    static Coordination hell(){
        Coordination c;
        c.ark.recommend(0,true,true);c.ark.recommend(1,true,true);
        c.levels={10,10,11,10,10,12,10,10,1,1,1,1,1,1,1,1,1,1};
        c.order={0,3,5,1,6,4,7,2};
        c.gems={2,2,3,2,2,3,2,2};c.identityGem=1;
        using enum Rune;
        c.runes={Overwhelm,Gale,EpicOverwhelm,Overwhelm,EpicQuick,Cleanse,QuickRecharge,Gale};
        c.engravings={Seal::Awakening,Seal::Drops,Seal::VitalPoint,Seal::SpiritAbsorption,Seal::ManaStream};
        c.stones={0,4,2,0,0};
        return c;
    }
    int skillUsed()const{int n=0;for(int i:levels)n+=points[i];return n;}
    int gemUsed()const{int n=identityGem;for(int mask:gems)n+=(mask&1)+(mask>>1);return n;}
    int stoneUsed()const{int n=0;for(int s:stones)n+=s;return n;}
    int index(Seal id)const{
        for(int i=0;i<5;i++)if(engravings[i]==id)return i;
        return -1;
    }
    bool valid()const{
        if(identityGem<0||identityGem>1||!ark.valid())return false;
        if(layout[8]<0||layout[8]>1||levels[8]!=1||gems[8]||runes[8]!=Rune::None)return false;
        for(int i=0;i<slotsCount;i++){
            if(i==8)continue;
            if(layout[0]){
                if(layout[i]<1||layout[i]>Warlord::normalCount||
                   std::count(layout.begin(),layout.end(),layout[i])!=1+int(layout[8]==layout[i]))return false;
            }else if(layout[i])return false;
            if(i<8&&(order[i]<0||order[i]>=8||std::count(order.begin(),order.end(),i)!=1))return false;
            if(levels[i]<1||levels[i]>12||gems[i]<0||gems[i]>3)return false;
            int r=int(runes[i]);
            if(r<0||r>=RuneCount)return false;
            if(r&&std::count(runes.begin(),runes.end(),runes[i])>runeSlots[r])return false;
        }
        int active=0;
        for(int i=0;i<5;i++){
            Seal id=engravings[i];
            if(int(id)<0||int(id)>SealCount||stones[i]<0||stones[i]>4)return false;
            if(id==Seal::None?stones[i]!=0:index(id)!=i)return false;
            if(stones[i])active++;
        }
        return active<=2&&skillUsed()<=skillBudget&&gemUsed()<=gemLimit&&stoneUsed()<=stoneBudget;
    }
    bool level(int slot,int step){
        if(slot<0||slot>=slotsCount||slot==8)return false;
        int old=levels[slot];
        levels[slot]=std::clamp(old+step,1,12);
        if(skillUsed()>skillBudget)levels[slot]=old;
        return old!=levels[slot];
    }
    bool gem(int slot,int bit){
        if(slot<0||slot>=slotsCount||(bit!=1&&bit!=2))return false;
        if(slot==8){if(!identityGem&&gemUsed()>=gemLimit)return false;identityGem^=1;return true;}
        if(!(gems[slot]&bit)&&gemUsed()>=gemLimit)return false;
        gems[slot]^=bit;return true;
    }
    bool rune(int slot,Rune id){
        if(slot<0||slot>=slotsCount||slot==8)return false;
        Rune old=runes[slot];runes[slot]=id;
        if(!valid()){runes[slot]=old;return false;}
        return true;
    }
    bool equip(int slot,Seal id){
        if(id!=Seal::None&&index(id)>=0)return false;
        engravings[slot]=id;stones[slot]=0;return true;
    }
    bool stone(int slot,int step){
        int old=stones[slot];stones[slot]+=step;
        if(!valid()){stones[slot]=old;return false;}
        return true;
    }
    double bonus(Seal id,double base)const{
        constexpr double extra[]={0,.03,.0375,.0525,.06};
        int i=index(id);
        return i<0?0:base+extra[stones[i]];
    }
    template<class Visitor> void fields(Visitor visit){
        for(int& v:ark.evolution)visit(v);
        for(int& v:ark.enlightenment)visit(v);
        visit(identityGem);
        for(int& v:order)visit(v);
        for(int i=0;i<8;i++)visit(levels[i]);
        for(int i=0;i<8;i++)visit(gems[i]);
        for(int i=0;i<8;i++){int v=int(runes[i]);visit(v);runes[i]=Rune(v);}
        for(auto& e:engravings){int v=int(e);visit(v);e=Seal(v);}
        for(int& v:stones)visit(v);
    }
};
}
