#pragma once
#include "ArkPassive.h"

namespace Forge {
// Keep original row IDs for the hotbar. Reserve IDs use a separate range.
struct BookGemList {
    static constexpr int rows=8;
    static constexpr int idFor(int i,int bit){return i<9?bit*10+i:32*bit+i;}
    static constexpr int skill(int id){return id<32?id%10:id%32;}
    static constexpr int effect(int id){return id<32?id/10:id/32;}
    std::array<int,35> ids{};
    int count=0,equipped=0;

    static bool active(const Coordination& c,int id){
        return id==28?c.identityGem!=0:(c.gems[skill(id)]&effect(id))!=0;
    }
    explicit BookGemList(const Coordination& c,int filter=-1,bool equippedFirst=true,unsigned matches=~0u,bool includeReserve=false){
        for(bool equippedPass:{equippedFirst,!equippedFirst}){
            auto add=[&](int id){
                if((filter>=0&&filter!=skill(id))||!(matches&(1u<<skill(id))))return;
                if(active(c,id)!=equippedPass)return;
                ids[count++]=id;
                if(equippedPass)++equipped;
            };
            for(int bit:{1,2})for(int i:c.order)add(i+10*bit);
            add(28);
            if(includeReserve||filter>=9)
                for(int i=9;i<Warlord::slotCount;i++)for(int bit:{1,2})add(idFor(i,bit));
        }
    }
    int pages()const{return std::max(1,(count+rows-1)/rows);}
};
}
