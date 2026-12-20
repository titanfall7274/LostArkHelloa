#pragma once
namespace Forge::Warlord {
enum class Id {
    SharpLance, RisingSpear, FireBullet, DashUpperFire, ChargedStinger, CounterSpear, SpearShot, BurstCannon, ShieldBash, Bash, LeapAttack, LightningBlast, HookChain, ShieldCharge, ShoutOfHatred, ShieldShock, Nell, ShieldDash, FullBarrelCannon, Guardian, OathOfProtection, JudgmentSpear, Justice, DefensiveStance, BattlefieldShield, AssaultStance, Spear, Count
};
constexpr Id presets[][9]={
    {Id::SpearShot,Id::DashUpperFire,Id::CounterSpear,Id::BurstCannon,Id::Bash,Id::FireBullet,Id::ShieldShock,Id::ChargedStinger,Id::Guardian},
    {Id::Bash,Id::LeapAttack,Id::ShieldBash,Id::LightningBlast,Id::ShoutOfHatred,Id::ShieldShock,Id::Nell,Id::ShieldCharge,Id::Guardian},
    {Id::Bash,Id::DashUpperFire,Id::CounterSpear,Id::ShieldBash,Id::ShoutOfHatred,Id::FireBullet,Id::Nell,Id::ShieldCharge,Id::Guardian}
};

constexpr int normalCount=int(Id::Nell)+1;
constexpr int slotCount=normalCount+1; // 0..7 hotbar, 8 awakening, 9..17 unbound
constexpr bool awakening(Id id){return id==Id::Guardian||id==Id::JudgmentSpear;}
constexpr bool normal(Id id){return int(id)>=0&&int(id)<normalCount;}
}
