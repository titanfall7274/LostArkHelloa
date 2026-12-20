#pragma once
#include <array>

namespace Forge {
enum class Item { Destruction, Elemental, FlameGrenade, Atropine, TimeStop, Corrosive, Major, DarkGrenade };
struct ItemSpec {
    const wchar_t* name;
    const wchar_t* effect;
    int uses;
    double cooldown;
};
inline constexpr ItemSpec Items[]={
    {L"파괴 폭탄",L"부위 파괴 Lv.3  ·  커서 위치에 투척",5,30},
    {L"정령의 회복약",L"최대 생명력의 60% 회복",7,10},
    {L"화염 수류탄",L"10초간 화염 지대  ·  0.5초마다 피해",3,30},
    {L"아드로핀 물약",L"HP 25% 소모  ·  10초간 공격력 +30%, 공이속 +20%",3,60},
    {L"시간 정지 물약",L"3초간 행동 정지 및 무적  ·  낙사와 전멸기 제외",3,30},
    {L"부식 폭탄",L"20초간 대상이 받는 부위 파괴 +1레벨",5,30},
    {L"고급 회복약",L"최대 생명력의 45% 회복",5,10},
    {L"암흑 수류탄",L"20초간 대상의 방어력 20% 감소",3,30}
};
constexpr const ItemSpec& info(Item item){return Items[static_cast<int>(item)];}
struct Belt {
    bool support=false,timeStop=false;
    constexpr Item at(int slot) const {
        constexpr Item dealer[]={Item::Destruction,Item::Elemental,Item::FlameGrenade,Item::Atropine};
        constexpr Item assist[]={Item::Corrosive,Item::Major,Item::DarkGrenade,Item::TimeStop};
        if(support)return assist[slot];
        return slot==3&&timeStop?Item::TimeStop:dealer[slot];
    }
};
constexpr int ChatSlots=6;
struct Reaction {const wchar_t* key;const wchar_t* message;int sprite;};
inline constexpr Reaction Reactions[ChatSlots]={
    {L"F1",L"놀자에요!",7},{L"5",L"털썩…",2},{L"6",L"감사콩!",6},
    {L"7",L"쉿!",3},{L"8",L"살려줘요!",4},{L"9",L"굳!",5}
};
struct QuickChat {
    int index=-1;
    double life=0;
    static constexpr double duration=2.4;
    void show(int slot){
        if(slot<0||slot>=ChatSlots)return;
        index=slot;life=duration;
    }
    void tick(double dt){
        life-=dt;
        if(life<=0){index=-1;life=0;}
    }
};
}
