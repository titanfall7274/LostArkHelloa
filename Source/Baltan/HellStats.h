#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace Forge {
// Community estimates, including a separate reserve for the ghost. See README.
using BossHP=std::int64_t;
constexpr BossHP MaxBoss=8'100'000'000LL, GhostHP=1'865'000'000LL;
constexpr int Limit=12*60, MaxHP=100000, MaxMP=3267, PartyDealers=6;
constexpr int hpUnits(int basisPoints){return MaxHP*basisPoints/10000;}
constexpr int manaUnits(int cost){return (cost*MaxMP+600)/1200;}

struct Book {
    std::array<int,4> points;
    double critical()const{return points[0]*.00035790;}
    double normalBonus()const{return points[1]*.0015736;}
    double gaugeBonus()const{return points[1]*.001;}
    double swift()const{return points[2]*.00017179;}
    double cooldown()const{return points[2]*.00021474;}
    double staggerBonus()const{return points[3]*.0002857;}
    // The conversion from a local skill coefficient to damage is solo tuning.
    static constexpr int strength=100000,weaponPower=21660;
    static double attack(){return std::sqrt(double(strength)*weaponPower/6.);}
    static int damage(double coefficient){return int(std::lround(coefficient*attack()/6.));}
};
struct Hotbar {
    static int reaction(double x,double y){
        double dx=x-82;
        return dx>=0&&dx<234&&y>=0&&y<36&&std::fmod(dx,39.)<36?int(dx/39):-1;
    }
    static int item(double x,double y){
        double dx=x-91;
        return dx>=0&&dx<180&&y>=45&&y<86&&std::fmod(dx,45.)<41?int(dx/45):-1;
    }
};
}
