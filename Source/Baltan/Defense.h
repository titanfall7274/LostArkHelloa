#pragma once
#include <algorithm>
#include <cmath>

namespace Forge {
enum class HitSchool { Physical, Magic };
enum class HitReaction { Flinch, Launch, Grab };
enum class Protection { None, Flinch, Push };
struct Defense {
    // Class multipliers are separate from gear so the same attack can be reused.
    double physical=13000.,magical=13000.,classArmor=1.2;
    double mitigation(HitSchool school,double gearBonus=0)const{
        double gear=school==HitSchool::Physical?physical:magical;
        double defense=std::max(0.,gear*classArmor*(1.+gearBonus));
        return defense/(6500.+defense);
    }
    int received(double raw,HitSchool school,double bonus=0)const{
        return int(std::lround(std::max(0.,raw)*(1.-mitigation(school,bonus))));
    }
};
struct Afflictions {
    double slow=0,wound=0;
    bool woundNewest=false;
    void apply(bool isWound){
        woundNewest=isWound;
        if(isWound)wound=6.;else slow=5.;
    }
    bool cleanse(){
        if(!slow&&!wound)return false;
        if(wound&&(woundNewest||!slow))wound=0;else slow=0;
        return true;
    }
};
}
