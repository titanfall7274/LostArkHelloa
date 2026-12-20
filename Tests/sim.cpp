#include "../Source/Baltan/Encounter.h"
#include "../Source/Baltan/SkillPreview.h"
#include <cassert>
#include <cstdio>
using namespace Forge;
const double dt=1./120;
void edgeChecks(){
    struct Fixture : BladeSource {
        double angle=-.58,range=6.1;
        BladeContact bladeAt(const Raid& r)override{
            return {r.face.rot(angle),range};
        }
    } edge;
    for(double distance:{3.,6.41,6.43}){
        Raid r;r.start();r.begin(Move::Cleave,1.22);
        r.hero=r.target=r.boss+r.face*distance;
        edge.angle=-.58;
        while(!r.sampled)r.enemy(dt,&edge);
        assert(r.hp==MaxHP&&r.threatened(r.warnings()));
        edge.angle=.48; // one large step should sweep everything in between
        r.enemy(dt,&edge);
        int expected=distance<6.42?1:0;
        assert(r.taken==expected&&!r.threatened(r.warnings()));
        edge.angle=-.58;
        while(r.move==Move::Cleave)r.enemy(dt,&edge);
        assert(r.taken==expected&&r.move==Move::Return&&!r.edgeHit&&!r.sampled);
    }
    for(Move move:{Move::Cleave,Move::Return,Move::Wheel}){
        for(double radius:{2.3,4.,10.}){
            Raid r;r.start();r.begin(move,move==Move::Return?.79:1.22);
            r.hero=r.target=r.boss+r.face*(move==Move::Return?-radius:radius);
            bool danger=r.threatened(r.warnings());
            while(r.move==move)r.enemy(dt);
            assert(r.taken==int(danger));
        }
    }
    puts("swept edge, reach, one-hit and wheel safe eye checks passed");
}
void arenaChecks(){
    Raid r;
    for(int phase=0;phase<3;phase++){
        const double edge=Arena::edge(phase);
        for(int i=0;i<24;i++){
            const V dir=polar(i*Pi/12.);
            r.start();r.phase=phase;r.radius=edge;r.boss=dir*(-4);
            r.hero=r.target={};r.begin(Move::Stunned,10);
            Input walk;walk.move=true;walk.mouse=dir*60;
            for(int t=0;t<360;t++)r.tick(walk,dt);
            assert(r.state==State::Active && std::abs(r.target.len()-(edge-.34))<1.e-6);
            // Input stops within a centimetre of the target, including at the rim.
            assert((r.hero-r.target).len()<=.01 && r.hero.len()+HeroRadius<edge);
            r.face=dir;r.begin(Move::Aim,1);
            assert(std::abs((r.origin+r.face*r.rushLength()).len()-(edge-1.6))<1.e-6);
            r.begin(Move::Cross,1);assert(r.threatened(r.warnings()));
            r.begin(Move::Flare,1);assert(r.threatened(r.warnings()));
            r.begin(Move::Cleave,1);assert(!r.threatened(r.warnings()));
            r.hurt(3900,4,dir);
            for(int t=0;t<20;t++)r.tick({},dt);
            assert(r.reason==Reason::Fall);
        }
        if(phase==2)continue;
        for(double offset:{-.01,.01}){
            r.start();r.phase=phase;r.radius=edge;
            r.hero=r.target={r.nextRadius()-HeroRadius+offset,0};
            r.begin(Move::Collapse,.001);bool danger=r.threatened(r.warnings());
            r.tick({},dt);
            assert(r.radius==Arena::edge(phase+1) && danger==(offset>0));
            assert((r.reason==Reason::Fall)==danger);
        }
    }
    for(int i=0;i<2;i++){
        r.start();r.face=(r.post[i]-r.boss).unit();
        r.hero=r.target=r.boss+r.face.side()*4;
        r.begin(Move::Rush,r.rushLength()/23.);
        for(int t=0;t<180&&r.move==Move::Rush;t++)r.tick({},dt);
        assert(!r.armor && !r.pillar[i] && r.pillar[1-i] && r.move==Move::Stunned);
    }
    puts("arena movement, charge, knockback, pillar and collapse checks passed");
}
void checks(){
    Raid test;test.start();
    assert(test.health==8'100'000'000LL&&Limit==720);
    test.phase=2;test.health=GhostHP+1;assert(!test.ghost());
    --test.health;assert(test.ghost());test.start();
    test.boss=test.origin={};test.face={1,0};
    auto danger=[&](){return test.threatened(test.warnings());};
    test.begin(Move::Aim,1);
    test.hero={4,1.75};assert(danger());
    test.hero={4,1.77};assert(!danger());
    test.begin(Move::Rush,1);test.boss={5,0};
    test.hero={2,0};assert(!danger());
    test.hero={8,0};assert(danger()&&!test.rushContact(test.areas().front()));
    test.hero={5,1.75};assert(danger()&&test.rushContact(test.areas().front()));
    test.rushHit=true;assert(!danger());
    test.begin(Move::Collapse,1);
    test.hero={Arena::middle-HeroRadius-.01,0};assert(!danger());
    test.hero={Arena::middle-HeroRadius+.01,0};assert(danger());
    test.begin(Move::Stunned,1);assert(!danger());
    test.begin(Move::Wheel,1);
    test.hero=test.boss;assert(!danger());
    test.hero=test.boss+V{3,0};assert(danger());
    test.state=State::Lost;assert(!danger());
    Zone fan{Shape::Fan,{},{1,0},5,Pi/4};
    assert(fan.hits({5.31,0},.32)&&!fan.hits({5.33,0},.32));
    assert(fan.hits({2,2.4},.32)&&!fan.hits({2,2.5},.32));
    assert(!fan.hits({-1,0},.32));
    Zone rect{Shape::Line,{},{0,1},8,1};
    assert(!rect.hits({1.3,8.3},.32)&&rect.hits({1.3,8.01},.32));
    Zone donut{Shape::Circle,{},{},10,4};
    assert(!donut.hits({3.67,0},.32)&&donut.hits({3.69,0},.32));
    Raid r;r.setup.profile().engravings[0]=r.setup.profile().engravings[2]=Seal::None;r.start();r.guard=true;r.hurt(3900,4,{1,0});assert(r.hp==MaxHP&&r.push==0);
    r.hurt(3900,4,{1,0});assert(r.hp<MaxHP&&!r.guard&&!r.push);
    r.start();r.hero={Arena::outer-.2,0};r.hurt(3900,4,{1,0});
    for(int i=0;i<20;++i)r.tick({},dt);
    assert(r.reason==Reason::Fall);
    r.start();r.begin(Move::Break,1);r.tick({},1);assert(r.reason==Reason::BreakFail);
    r.start();r.elapsed=Limit-.001;r.tick({},dt);assert(r.reason==Reason::Enrage);
    r.start();r.begin(Move::Counter,.6);r.hero=r.boss+r.face*2;r.aim=r.face*(-1);r.cast=4;r.resolve();assert(r.counters==1);
    r.start();r.begin(Move::Counter,.6);r.hero=r.boss-r.face*2;r.aim=r.face;r.cast=4;r.resolve();assert(r.counters==0);
    r.start();r.begin(Move::Collapse,.001);r.hero={Arena::middle-.2,0};r.tick({},dt);assert(r.reason==Reason::Fall);
    r.start();for(int i=0;i<6000;++i)r.tick({},dt);assert(r.reason==Reason::Damage);
    r.start();r.meter=10;r.guard=true;r.hurt(3900,4,{0,-1});
    assert(r.hp==hpUnits(7020) && r.push==0 && !r.guard);
    r.start();r.ward=1;r.hurt(3900,4,{0,-1});
    assert(r.hp==hpUnits(8635) && r.push==0);
    r.start();Input jump;jump.jump=true;jump.mouse=r.boss;r.tick(jump,dt);
    r.hurt(3900,4,{0,-1});assert(r.hp==hpUnits(6100) && r.hero.y<-4.5 && !r.push);
    for(int i=0;i<39;i++)r.tick({},dt);
    r.hurt(3900,4,{0,-1});assert(r.hp==hpUnits(2200) && r.push>0);
    r.start();Input use;use.item=1;r.hp=hpUnits(1000);r.tick(use,dt);r.tick(use,dt);
    assert(r.hp==hpUnits(7000) && r.remaining(1)==6);
    r.start();r.begin(Move::Counter,.9);r.hero=r.boss+r.face*2;r.aim=r.face*(-1);r.cast=4;r.resolve();assert(!r.counters);
    r.start();r.armor=false;r.health=MaxBoss*2/3+1;r.cast=8;r.resolve();
    assert(r.move==Move::ToCenter && r.health==MaxBoss*2/3);
    for(int i=0;i<150;i++)r.tick({},dt);
    assert(r.move==Move::Break && r.boss.len()<.001);
    r.hero={0,-2};r.cast=5;r.resolve();r.cast=8;r.resolve();
    assert(r.move==Move::Collapse && r.health==MaxBoss*2/3);
    for(int i=0;i<314;i++)r.tick({},dt);
    assert(r.phase==1 && r.radius==Arena::middle && r.move==Move::Stunned);
    r.start();r.hero={0,-10};r.begin(Move::Quake,.001);r.tick({},dt);
    assert(r.hp==MaxHP && r.move==Move::Flare);
    for(int i=0;i<131;i++)r.tick({},dt);
    assert(r.hp==hpUnits(6100));
    r.start();r.begin(Move::Cross,.001);r.hero=r.target=r.boss;r.tick({},dt);
    assert(r.hp==hpUnits(6100) && r.taken==1);
    r.start();Input g;g.interact=true;r.hero=r.target=r.post[0];r.meter=1;
    r.tick(g,dt);assert(r.pillar[0]&&r.meter==1);
    r.armor=false;r.tick(g,dt);r.tick(g,dt);assert(!r.pillar[0]&&r.meter==41);
    for(int i:{0,3,7}){
        r.start();Input q;q.pressed=i;q.mouse=r.boss;q.hold=true;r.tick(q,dt);assert(r.charging);
        q.pressed=-1;for(int j=0;j<215;++j)r.tick(q,dt);
        assert(!r.charging&&r.boost>1.41&&r.action==i);
    }
    r.start();r.hero={0,0};r.cast=2;r.resolve();assert(r.riposte>0);
    r.hurt(3900,4,{0,-1});assert(r.hp==MaxHP&&r.riposte==0&&r.health<MaxBoss);
    r.start();r.setup.nell=true;r.cast=6;r.resolve();assert(r.nellTime>3);r.setup.nell=false;
    r.start();r.hero=r.boss+r.face*2;r.aim=r.face*(-1);r.cast=6;r.resolve();assert(r.fortified>0&&!r.ward);
    r.start();r.hero=r.boss+r.face*2;r.aim=r.face*(-1);r.cast=1;r.volleys=2;r.begin(Move::Counter,.87);
    for(int j=0;j<40;j++) r.tick({},dt);
    assert(r.counters==1&&r.landed==3);
    for(double dist:{9.99,10.01}){
        r.start();r.hero=r.target={0,0};Input key;key.pressed=8;r.tick(key,dt);assert(r.aegis==10&&r.meter==100);
        r.interrupt(); // Isolate the field from casting immunity.
        r.hero={dist,0};r.hurt(3900,4,{1,0});
        if(dist<10)assert(r.hp==hpUnits(7660)&&r.push==0);
        else assert(r.hp==hpUnits(6100)&&r.push>0);
    }
    r.start();r.setup.nell=false;r.hero=r.target={0,0};
    Input cancel;cancel.pressed=3;cancel.hold=true;r.tick(cancel,dt);
    assert(r.charging);cancel.jump=true;cancel.pressed=-1;r.tick(cancel,dt);
    assert(r.evade>0&&!r.charging&&r.cast<0);
    r.start();r.hero={0,0};r.aim={0,1};for(int j=0;j<3;j++){
        r.cast=5;r.cool[5]=4;r.resolve();assert((r.cool[5]==0)==(j==2));
    }
    puts("boundary checks passed");
}
#include "../Source/Baltan/Playback.h"
int play(int page){
    Raid r;r.setup.select(page);r.start();
    Move m=r.move;
    for(int t=0;t<Limit*120 && r.state==State::Active;t++){
        r.tick(pilot(r),dt);
        if(m!=r.move){
            printf("%.2fs move %d, hp %d boss %lld meter %.1f pos %.2f,%.2f\n",r.elapsed,int(r.move),r.hp,(long long)r.health,r.meter,r.hero.x,r.hero.y);
            m=r.move;
        }
        r.events.clear();
    }
    printf("result %d reason %d, hp %d boss %lld counters %d time %.3f\n",int(r.state),int(r.reason),r.hp,(long long)r.health,r.counters,r.elapsed);
    printf("ghost counters %d plates %d grabs %d time %.2f\n",r.spirit.parries,r.spirit.plates,r.spirit.grabs,r.spirit.time);
    return r.state==State::Won?0:1;
}
void coordinationChecks(){
    auto near=[](double actual,double expected){assert(std::abs(actual-expected)<1.e-7);};
    Setup red;
    near(red.book().critical(),1400*.00035790);
    near(red.critChance(3),1400*.00035790+.15);
    near(red.critPower(3),2.82);
    near(red.spec(3).cd,12.*.84*(1.-600*.00021474));
    near(red.spec(8).cd,180.*(1.-600*.00021474));
    near(Book::attack(),19000.);
    Setup blue;blue.blue=true;
    near(blue.book().normalBonus(),2.3604);
    near(blue.book().gaugeBonus(),1.5);
    near(blue.critChance(3),.17895);
    SkillPreview preview;preview.begin(red,10);assert(!preview.active());
    Raid raid;raid.start();raid.armor=false;raid.begin(Move::Hunt,60.);
    raid.hero=raid.boss+raid.face*2;raid.aim=raid.face*(-1);
    raid.cast=3;raid.resolve();
    auto hit=MaxBoss-raid.health;
    assert(hit>0&&hit==BossHP(raid.events.back().value)*PartyDealers);
    raid.cast=3;raid.resolve();
    auto crit=MaxBoss-raid.health-hit;
    assert(std::abs(crit-hit*red.critPower(3))<2*PartyDealers);
    assert(raid.attackSpeed()>1.10&&raid.attackSpeed()<1.11);
    raid.useItem(3,{});assert(raid.attackSpeed()>1.30&&raid.attackSpeed()<1.31);
    raid.start();raid.hp=MaxHP/4;raid.useItem(3,{});assert(!raid.fury&&raid.remaining(3)==3);
    puts("combat stats and legacy isolation passed");
}
void beltChecks(){
    QuickChat chat;
    for(int n=0;n<6;n++){
        assert(Hotbar::reaction(82+39*n,35)==n);
        chat.show(n);assert(chat.index==n);chat.tick(2.41);assert(chat.index==-1);
    }
    for(int n=0;n<4;n++)assert(Hotbar::item(91+45*n,65)==n);
    assert(Hotbar::item(91,44)==-1&&Hotbar::reaction(82,36)==-1);
    for(int p=0;p<3;p++){Setup setup;setup.select(p);assert(setup.profile().valid());}
    Raid demo;demo.start();demo.setup.profile().engravings[2]=Seal::None;
    Input hyper;hyper.pressed=10;demo.tick(hyper,dt);assert(demo.cast<0&&demo.mp==MaxMP);
    demo.useItem(0,demo.boss);demo.updateThrows(.37);assert(demo.armor);
    demo.updateThrows(.02);assert(!demo.armor&&demo.remaining(0)==4);
    demo.useItem(2,demo.boss);demo.updateThrows(.4);assert(demo.inFlames());
    auto before=demo.health;demo.updateThrows(.5);assert(demo.health<before);
    demo.setup.belt.support=true;demo.start();demo.hp=MaxHP/10;
    demo.useItem(1,{});assert(demo.hp==MaxHP*55/100&&demo.remaining(1)==4);
    demo.useItem(0,demo.boss);demo.useItem(2,demo.boss);demo.updateThrows(.4);
    assert(demo.corrosion>19&&demo.darkness>19);demo.damageArmor(2);assert(!demo.armor);
    demo.start();demo.useItem(0,{-14,-2});demo.updateThrows(.4);assert(!demo.corrosion);
    demo.armor=false;demo.hitBoss(200,300,false);assert(demo.poiseRemaining()<.5);
    demo.hitBoss(200,300,false);assert(demo.move==Move::Stunned&&demo.poiseRemaining()==0);
    assert(demo.setup.spec(3).cd<redKit[3].cd*.84);
    demo.setup.blue=true;int boosted=demo.setup.spec(3).dmg;
    demo.setup.profile().ark.recommend(0,true,true);assert(boosted>demo.setup.spec(3).dmg*3);
    assert(demo.setup.spec(3).poise>blueKit[3].poise);
    puts("Hell stats, belts, chat, stagger and hidden HP checks passed");
}

void defenseChecks(){
    Defense knight,light;light.classArmor=1.;
    assert(knight.received(34000,HitSchool::Physical)==10000);
    assert(light.received(34000,HitSchool::Physical)>10000);
    knight.magical=0;assert(knight.received(34000,HitSchool::Magic)==34000);

    Raid r;r.setup.select(2);r.start();
    r.debuff.apply(false);r.debuff.apply(true);r.cast=6;r.resolve();
    assert(r.debuff.slow&&!r.debuff.wound&&r.nellTime==6&&r.barrierHP==hpUnits(3200));
    r.guard=true;
    double before=r.meter;
    r.applyDamage(hpUnits(2900));
    assert(r.hp==MaxHP&&r.barrierHP==hpUnits(300)&&r.meter==before);
    r.applyDamage(hpUnits(1100));
    assert(r.hp==MaxHP&&r.barrierHP==0&&r.meter<before);
    r.guard=false;r.applyDamage(790);assert(r.hp==MaxHP-790);
    r.start();r.impact(Move::Mark,100,0,{1,0});
    assert(r.stun>0&&!r.down);
    r.start();r.cast=1;r.impact(Move::Mark,100,0,{1,0});
    assert(!r.stun&&r.cast==1&&r.hp<MaxHP);
    r.impact(Move::Cleave,100,1,{1,0});
    assert(r.down>0&&r.push>0&&r.cast<0&&!r.canStand());
    for(int t=0;t<34;t++)r.control({},dt);
    assert(r.canStand());
    Input space;space.jump=true;space.mouse=r.hero+V{1.,0.};
    r.dodge=2.;double origin=r.hero.x;
    r.control(space,dt);assert(r.riseCd>10&&r.dodge<2.&&r.rising>0&&r.hero.x>origin);
    r.impact(Move::Cleave,100,1,{1,0});assert(!r.down);
    for(int t=0;t<260;t++)r.control({},dt);
    r.control(space,dt);assert(r.dodge>0&&r.riseCd>0&&r.evade>0);
    int hp=r.hp;r.impact(Move::Cleave,100,1,{1,0});assert(hp>r.hp&&!r.down);
    for(int t=0;t<45;t++)r.control({},dt);
    r.impact(Move::Cleave,100,1,{1,0});
    for(int t=0;t<35;t++)r.control(space,dt);
    assert(r.grounded()&&!r.canStand());
    puts("armor, cleanse, shields, flinch, knockdown and independent Space checks passed");
}
void spiritChecks(){
    Raid r;r.setup.select(2);r.start();r.phase=2;r.radius=Arena::edge(2);
    r.armor=false;r.health=GhostHP+1;r.hitBoss(20,0,false);
    assert(r.spirit.active&&r.health==GhostHP&&r.spirit.plates==8&&r.remainingTime()==180);
    r.boss={};r.begin(Move::Hunt,5);r.hero=r.target={4,0};r.aim={1,0};
    auto& echo=r.spirit.rush;
    echo.spawn({7,0},{-1,0},true);
    assert(!echo.accepts(r.hero,r.weapon(0)));
    echo.age=1.6;
    assert(echo.blue()&&!echo.accepts({8,0},r.weapon(0)));
    r.cast=0;r.resolve();
    assert(!echo.live()&&r.spirit.plates==7&&r.spirit.gauge==60);
    assert(!r.counterSpirit(0,r.weapon(0)));
    echo.spawn({7,0},{-1,0},false);assert(!echo.blue());
    assert(echo.advance(echo.wind+.26,r.hero)&&!echo.advance(dt,r.hero));
    echo={};r.spirit.gauge=100;
    Input sword;sword.sidereal=true;sword.mouse=r.boss;
    r.control(sword,dt);assert(!r.spirit.gauge&&r.spirit.sword>0);
    auto hp=r.health;r.updateSpirit(1.12);assert(hp>r.health);
    hp=r.health;r.updateSpirit(.55);assert(hp>r.health&&!r.spirit.sword);
    r.guard=true;r.ward=3.;r.face={1,0};r.impact(Move::Hook,100,1,{1,0});
    assert(r.spirit.hold>0&&!r.guard&&!r.ward&&!r.meter);
    for(int i=0;i<170&&r.state==State::Active;i++)r.tick({},dt);
    assert(r.state==State::Lost);
    r.start();
    assert(r.health==MaxBoss&&r.hp==MaxHP&&!r.spirit.active&&r.phase==0&&r.armor&&r.move==Move::Aim);
    assert(!r.riseCd&&!r.dodge&&!r.barrierHP&&!r.debuff.wound&&r.setup.guide);
    r.spirit.enter();r.spirit.time=179.999;r.tick({},dt);assert(r.reason==Reason::Enrage);
    puts("spirit counters, double strike, grab, reset and timer checks passed");
}
int main(){
    defenseChecks();
    spiritChecks();
    coordinationChecks();
    beltChecks();
    edgeChecks();
    arenaChecks();
    checks();
    for(int build=0;build<3;build++){
        Raid original;
        original.setup.blue=build==1;
        original.setup.nell=build==2;
        original.setup.profile().engravings[0]=Seal::None;
        original.setup.tree[build==1][3][1]=2;
        original.mp=503;original.cool[3]=8.5;
        SkillPreview preview;
        for(int i=0;i<=SkillPreview::Identity;i++){
            if(i==9||i==10)continue;
            preview.begin(original.setup,i);
            for(int j=0;j<330;j++)preview.tick();
            auto& r=preview.arena;
            bool wardOnly=(i==6&&r.setup.barrier())||(i==SkillPreview::Identity&&build==1);
            int expectedLoss=wardOnly?hpUnits(i==6?(build==1?0:2301):1365):0;
            if(r.hp!=MaxHP-expectedLoss)fprintf(stderr,"preview build=%d skill=%d hp=%d expected loss=%d\n",build,i,r.hp,expectedLoss);
            assert(r.hp==MaxHP-expectedLoss&&r.state==State::Active);
            if(r.setup.counter(i))assert(r.counters==1);
            if(i>=SkillPreview::Stance||(i==6&&r.setup.barrier()))assert(r.ward>0||r.nellTime>0||r.guard);
            else assert(r.health<MaxBoss);
            if(i==8)assert(r.protectedByGuardian());
            assert(original.mp==503&&original.cool[3]==8.5&&original.health==MaxBoss);
        }
    }
    puts("skill preview checks passed");
    for(bool blue:{false,true}){
        Raid r;r.setup.blue=blue;r.start();
        for(int i=0;i<8;i++){
            auto& tree=r.setup.tree[blue][i];
            int cost=r.setup.cost(i);
            tree[0]=1;assert(r.setup.cost(i)<cost);
            tree[0]=2;assert(r.setup.spec(i).cd<(blue?blueKit[i]:redKit[i]).cd);
            if(i!=6){auto dmg=r.setup.spec(i).dmg;int old=r.setup.spec(i).poise;tree[1]=1;assert(r.setup.spec(i).poise>old);
                tree[2]=1;assert(r.setup.spec(i).dmg<dmg);}
        }
        Input key;r.mp=0;key.pressed=3;r.tick(key,dt);assert(r.cast==-1&&r.cool[3]==0);
        Raid idle=r;idle.tick(Input{},dt);
        key={};key.item=1;r.tick(key,dt);
        assert(r.mp==idle.mp && r.mp>0 && r.remaining(1)==7 && !r.itemCd[1]);
        key.item=3;r.tick(key,dt);assert(r.fury==10 && r.remaining(3)==2&&r.hp==MaxHP*3/4);
        r.setup.belt.timeStop=true;r.start();
        r.tick(key,dt);r.hurt(5500,4,{});assert(r.hp==MaxHP && r.frozen>2);
        r.start();key={};key.special=true;r.tick(key,dt);assert(r.meter==(blue?28:100)&&(blue?r.ward:r.empower)>0);
        for(int m=15;m<=24;m++){
            r.start();r.begin(Move(m),.05);assert(!r.areas().empty());
            for(int i=0;i<8;i++)r.tick({},dt);
            assert(r.move!=Move(m));
        }
    }
    int red=play(0),blue=play(1),guide=play(2);return red||blue||guide;
}
