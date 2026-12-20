#include "../Source/Baltan/SkillCode.h"
#include "../Source/Baltan/BookGemList.h"
#include <cassert>
#include <cstdio>
using namespace Forge;
static void checkGuide(){
    Setup s;s.select(2);
    auto& c=s.profile();
    assert(c.valid()&&c.ark.spent(0)==90&&c.ark.spent(1)==72);
    assert(c.skillUsed()==402&&c.stoneUsed()==6&&c.gemUsed()==11);
    assert(s.book().points[2]==1500&&s.book().points[3]==500);
    int tripods[]={321,111,231,132,322,331,231,311};
    for(int k=0;k<8;k++){
        int i=c.order[k];
        assert(s.binding(i)==k&&s.node(i,0)*100+s.node(i,1)*10+s.node(i,2)+111==tripods[k]);
        assert(c.levels[i]==(k==2?12:k==7?11:10));
        assert(c.gems[i]==(k==2||k==7?3:2));
    }
    assert(c.identityGem&&s.identityCooldown()<16.);
    assert(c.engravings[1]==Seal::Drops&&c.stones[1]==4&&c.engravings[2]==Seal::VitalPoint&&c.stones[2]==2);
    assert(!c.stone(4,1)&&!c.stone(1,1)&&!c.equip(3,Seal::Drops));
    assert(!c.gem(0,1)&&!c.level(0,1)&&!c.rune(1,Rune::Overwhelm));
    assert(!c.ark.change(0,0,1)&&!c.ark.change(1,0,-1));
    auto cd=s.spec(0).cd;
    assert(c.gem(0,2)&&s.spec(0).cd>cd);
    auto stagger=s.spec(0).poise;
    assert(c.rune(0,Rune::None)&&s.spec(0).poise<stagger);
    auto dmg=s.spec(5).dmg;
    assert(c.gem(5,1)&&s.spec(5).dmg<dmg);
    assert(c.level(5,-3)&&s.node(5,2)==-1&&s.node(5,1)>=0);
    auto wind=s.spec(1).wind;
    assert(c.rune(1,Rune::None)&&s.spec(1).wind>wind);
    auto old=s.spec(8).cd;
    assert(c.equip(0,Seal::None)&&s.spec(8).cd>old);
    s.resetPage();
    Raid raid;raid.setup=s;raid.start();
    raid.hero=raid.boss+raid.face*2.;raid.aim=raid.face*(-1);
    raid.cast=2;raid.resolve();assert(raid.riposte>0);
    raid.hurt(1000,1,{});assert(raid.hp==MaxHP&&raid.health<MaxBoss);
    raid.start();raid.stun=.2;raid.debuff.apply(true);
    Input cmd;cmd.pressed=5;raid.tick(cmd,1./120.);assert(raid.cast<0&&raid.stun>0);
    raid.stun=0;raid.tick(cmd,1./120.);assert(raid.cast==5);
    for(int i=0;i<30;++i)raid.tick({},1./120.);
    assert(!raid.debuff.wound);
}
static void checkBookControls(){
    Setup s;s.select(2);
    auto& c=s.profile();
    BookGemList all(c),unequipped(c,-1,false),identity(c,8);
    assert(all.count==17&&all.pages()==3&&all.equipped==11);
    assert(identity.count==1&&identity.ids[0]==28&&identity.equipped==1);
    for(int i=0;i<all.count;i++){
        assert(BookGemList::active(c,all.ids[i])==(i<11));
        assert(BookGemList::active(c,unequipped.ids[i])==(i>=6));
        for(int j=0;j<i;j++)assert(all.ids[i]!=all.ids[j]);
    }
    assert(c.gem(8,2)&&!BookGemList(c,8).equipped);
    assert(c.gem(0,1)&&!c.gem(8,2)&&BookGemList(c,0).equipped==2);
    assert(c.ark.change(0,5,-1)&&c.ark.change(0,5,1));
    assert(c.ark.change(0,5,-10)&&c.ark.change(0,0,10));
    assert(s.book().points[0]==500&&!c.ark.change(0,0,1));
    Setup copy;
    assert(SkillCode::apply(copy,SkillCode::encode(s)));
    assert(copy.book().points[0]==500&&BookGemList(copy.profile(),0).equipped==2);
    assert(c.ark.change(0,0,-10)&&c.ark.change(0,3,-10));
    assert(!c.ark.change(0,3,-1)&&c.ark.spent(0,0)==20);
}
static void checkCodec(){
    Setup source;source.belt={true,true};source.nell=true;
    for(int page=0;page<3;page++){
        source.select(page);
        auto code=SkillCode::encode(source);
        Setup other;
        assert(SkillCode::apply(other,code)&&other.page()==page&&SkillCode::encode(other)==code);
        auto snap=SkillCode::save(other);
        for(size_t i=0;i<code.size();i++){
            auto bad=code;bad[i]=bad[i]=='X'?'Z':'X';
            assert(!SkillCode::apply(other,bad)&&SkillCode::save(other)==snap);
        }
        assert(!SkillCode::apply(other,std::string(128,'A')));
        assert(!SkillCode::apply(other,code.substr(1)));
        assert(!SkillCode::apply(other,code+"1"));
    }
    assert(source.profile().equip(3,Seal::HeavyArmor));
    std::swap(source.profile().order[0],source.profile().order[7]);
    Setup loaded;auto saved=SkillCode::save(source);
    assert(SkillCode::load(loaded,saved)&&SkillCode::save(loaded)==saved&&loaded.belt.support&&loaded.nell);
    assert(!SkillCode::load(loaded,saved.substr(0,44))&&SkillCode::save(loaded)==saved);
    std::string legacy="1"+std::string(48,'0')+"11112700000093000000500170000000000";
    assert(SkillCode::load(loaded,legacy)&&loaded.page()==1&&loaded.belt.timeStop&&loaded.nell);
    assert(loaded.profiles[0].valid()&&loaded.profiles[1].valid()&&loaded.profile().ark.spent(0,0)==40);
}
static void checkWarlordBook(){
    using Id=Warlord::Id;
    Setup s;s.select(2);
    auto& c=s.profile();
    const auto original=SkillCode::encode(s);
    assert(original=="WLD1-20000U0A20001020000013153103516472AABAACAA2232232221A298615C67D042002100212000002201202111205K");
    assert(!s.bindSkill(Id::ShieldDash,0)&&!s.bindSkill(Id::Spear,3));
    assert(!s.bindSkill(Id::Guardian,0)&&!s.bindSkill(Id::Bash,8));
    assert(!s.bindSkill(Id::Bash,-1)&&!s.bindSkill(Id::Bash,9));
    int sharp=s.slotOf(Id::SharpLance);
    assert(sharp>=9&&c.level(sharp,2)&&!c.level(sharp,1));
    assert(c.level(0,-1)&&c.level(sharp,1)&&c.skillUsed()==394);
    s.tree[2][sharp][0]=2;
    assert(c.gem(0,2)&&c.gem(sharp,1)&&c.rune(sharp,Rune::Focus));
    assert(s.choice(sharp,0)==2&&s.node(9,0)==-1);
    BookGemList list(c,-1,true,~0u,true),filter(c,sharp);
    assert(list.count==35&&list.equipped==11&&filter.count==2&&filter.equipped==1);
    for(int i=0;i<list.count;i++){
        assert(BookGemList::active(c,list.ids[i])==(i<11));
        for(int j=0;j<i;j++)assert(list.ids[i]!=list.ids[j]);
    }
    assert(s.bindSkill(Id::SharpLance,0)&&s.ability(0)==Id::SharpLance);
    assert(c.levels[0]==4&&c.gems[0]==1&&s.node(0,0)==2&&s.rune(0,Rune::Focus));
    assert(!s.counter(0)&&!s.counter(9)&&!s.chargeable(9));
    assert(s.bindSkill(Id::SharpLance,7)&&s.binding(0)==7&&c.valid());
    assert(s.bindSkill(Id::JudgmentSpear,8)&&s.spec(8).dmg>redKit[8].dmg);
    Setup restored;
    auto code=SkillCode::encode(s),file=SkillCode::save(s);
    assert(code.size()<=150&&file.starts_with("CFB3"));
    assert(SkillCode::apply(restored,code)&&SkillCode::encode(restored)==code);
    assert(SkillCode::load(restored,file)&&SkillCode::save(restored)==file);
    assert(restored.bindSkill(Id::Bash,7)&&restored.counter(0)&&restored.profile().levels[0]==9);
    assert(SkillCode::apply(restored,original)&&SkillCode::encode(restored)==original);
    assert(SkillCode::save(restored).starts_with("CFB2"));
    c.layout[0]=c.layout[1];
    assert(!SkillCode::apply(restored,SkillCode::encode(s))&&SkillCode::encode(restored)==original);
    for(int page=0;page<3;page++){
        Setup build;build.select(page);
        for(int n=0;n<Warlord::normalCount;n++){
            assert(build.bindSkill(Id(n),0)&&build.profile().valid());
            int i=build.profile().order[0];
            assert(build.ability(i)==Id(n)&&build.spec(i).cd>0&&build.cost(i)>0);
            assert(build.counter(i)==(Id(n)==Id::DashUpperFire||Id(n)==Id::Bash));
            assert(SkillCode::apply(restored,SkillCode::encode(build)));
            assert(restored.ability(i)==Id(n));
        }
    }
}
int main(){
    checkGuide();checkBookControls();checkCodec();checkWarlordBook();
    Setup preset;preset.select(2);
    printf("Hell 2 code %s\n",SkillCode::encode(preset).c_str());
    puts("Ark book, skill codes, budgets, effects and migration passed");
}
