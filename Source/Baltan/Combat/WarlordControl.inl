    void interrupt(){cast=queued=-1;charging=false;volleys=0;riposte=0;castLeft=charge=queuedTime=0;}
    static HitSchool school(Move m){
        switch(m){
        case Move::Flare:case Move::Mark:case Move::Twist:case Move::Rain:
        case Move::Spokes:case Move::Afterspin:case Move::Cross:case Move::Rebound:
            return HitSchool::Magic;
        default:return HitSchool::Physical;
        }
    }
    static HitReaction reaction(Move m){
        if(m==Move::Hook)return HitReaction::Grab;
        if(m==Move::Mark||m==Move::Volley||m==Move::Rain||m==Move::Scissor)return HitReaction::Flinch;
        return HitReaction::Launch;
    }
    Protection protection()const{
        if(guard||ward>0||protectedByGuardian()||cast==8||evade>0||rising>0)return Protection::Push;
        if(cast>=0&&cast<8&&(setup.chargeable(cast)||setup.ability(cast)==Id::DashUpperFire||setup.ability(cast)==Id::LeapAttack||setup.ability(cast)==Id::ShieldCharge||setup.ability(cast)==Id::ShieldBash||setup.ability(cast)==Id::LightningBlast))return Protection::Flinch;
        return Protection::None;
    }
    bool grounded()const{return down>0&&push<=0;}
    bool canStand()const{return grounded()&&riseCd<=0;}
    void cleanse(){if(debuff.cleanse())emit(FX::Cleanse,hero);}
    void raiseBarrier(){
        int slot=setup.equipped(Id::Nell);
        int middle=setup.node(slot,1);
        nellTime=middle==2?12.:6.;
        if(middle==1)cleanse();
        if(setup.node(slot,2)==1){barrierTime=6.;barrierHP=hpUnits(3200);}
        else if(setup.node(slot,2)==0)leadership=6.;
        if(setup.node(slot,0)==0)lightStep=8.;
        emit(FX::Block,hero);
    }
    void applyDamage(int damage){
        int absorbed=std::min(barrierHP,damage);
        barrierHP-=absorbed;damage-=absorbed;
        if(guard&&damage>0){
            int efficiency=setup.shieldPower();
            int used=std::min(int(meter*efficiency),damage);
            if(setup.blue)vengeance=6.;
            meter=std::max(0.,meter-double(used)/efficiency);
            absorbed+=used;damage-=used;
            if(meter<.1)guard=false;
        }
        if(absorbed)emit(FX::Guard,hero,absorbed);
        if(damage<=0)return;
        ++taken;hp=std::max(0,hp-damage);hitFlash=.35;emit(FX::Hurt,hero,damage);
        if(hp==0)lose(Reason::Damage);
    }
    void hurt(int damage,double knock,V dir){impact(move,damage,knock,dir);}
    void impact(Move source,int damage,double knock,V dir){
        if(frozen>0){emit(FX::Evade,hero);return;}
        if(spirit.hold>0)return;
        lastHit=source;
        const auto kind=reaction(source);
        const bool grab=kind==HitReaction::Grab;
        const auto immunity=protection(); // A hit that breaks Z still cannot knock the player down.
        if(riposte>0&&!grab&&source!=Move::Counter){
            riposte=0;meter=std::min(100.,meter+28.);
            emit(FX::Block,hero);cast=setup.equipped(Id::CounterSpear);if(cast<0)return;boost=1.;resolve(true);return;
        }
        if(grab){guard=false;ward=0;meter=0;damage=6300;}
        const double gear=setup.seal(Seal::HeavyArmor,.50)+.01*setup.evo(4);
        // Convert the previous post-mitigation hit table to raw damage at reference armor.
        double raw=hpUnits(damage)*3.4;
        if(setup.seal(Seal::Grudge,.18)>0)raw*=1.2;
        if(setup.rune(cast,Rune::IronWall))raw*=.84;
        if(!grab&&protectedByGuardian())raw*=.60;
        if(fortified>0)raw*=.76;
        if(ward>0)raw*=.35;
        if(nellTime>0)raw*=1.-setup.nellReduction();
        applyDamage(defense.received(raw,school(source),gear));
        if(state!=State::Active)return;
        if(grab&&spirit.active){
            interrupt();target=hero;spirit.caught=hero;spirit.hold=.70;
            evade=rising=push=down=0;return;
        }
        if(!grab&&evade<=0&&rising<=0){
            if(source==Move::Rain||source==Move::Wheel)debuff.apply(false);
            if(source==Move::Volley||source==Move::Flare)debuff.apply(true);
        }
        if(!grab&&(immunity==Protection::Push||(kind==HitReaction::Flinch&&immunity==Protection::Flinch)))return;
        if(kind==HitReaction::Flinch){
            if(down>0||push>0)return;
            interrupt();stun=.34;target=hero;return;
        }
        interrupt();evade=rising=stun=0;push=.28;forced=dir.unit()*(knock/push);
        down=1.50;target=hero;
    }
    Zone weapon(int i) const {
        auto s=setup.spec(i);return {s.type,hero,aim,s.reach,s.width};
    }
    void damageArmor(int level){
        if(!armor||level<=0)return;
        armorDamage+=level+(corrosion>0?1:0);
        if(armorDamage>=3){
            armor=false;
            emit(FX::Shatter,boss);
        }
    }
    void hitBoss(double raw,double poise,bool head){
        if(state!=State::Active||move==Move::ToCenter||move==Move::Collapse)return;
        if(move==Move::Break){
            stagger+=poise;
            if(stagger>=need()){
                begin(Move::Collapse,2.6);emit(FX::Shatter,boss);
            }
            return;
        }
        // Physical defence is one unit at baseline. A 20% defence reduction
        // changes the damage ratio from 1/(1+1) to 1/(1+0.8).
        double scale=(armor?.08:1.)*(darkness>0?2./1.8:1.);
        if(spirit.active)scale*=spirit.scale();
        bool entering=phase==2&&health>GhostHP&&!spirit.active;
        BossHP floorHP=phase==0?MaxBoss*2/3:phase==1?MaxBoss/3:entering?GhostHP:0;
        BossHP hit=std::min(health-floorHP,BossHP(Book::damage(raw*scale))*PartyDealers);
        if(hit<=0)return;
        health-=hit;flash=.115;
        emit(head?FX::Head:FX::Hit,boss,int((hit+PartyDealers-1)/PartyDealers));
        if(health<=0){state=State::Won;emit(FX::Victory,boss);return;}
        if(entering&&health==GhostHP){startSpirit();return;}
        if(spirit.active)return;
        if(health==floorHP){armor=false;begin(Move::ToCenter,1.2);return;}
        if(move!=Move::Stunned&&!armor){
            poiseDamage=std::min(MaxPoise,poiseDamage+poise);
            if(poiseDamage>=MaxPoise&&move!=Move::Leap&&move!=Move::Rush){
                begin(Move::Stunned,2.7);
                emit(FX::Parry,boss,1);
            }
        }
    }
    void useItem(int slot,V cursor){
        if(slot<0||slot>=4||itemCd[slot]>0||remaining(slot)<=0)return;
        Item item=setup.belt.at(slot);
        switch(item){
        case Item::Major:case Item::Elemental:{
            if(hp==MaxHP)return;
            int heal=std::min(MaxHP-hp,MaxHP*(item==Item::Major?45:60)/100);
            if(setup.seal(Seal::CursedDoll,.14)>0)heal=std::min(MaxHP-hp,MaxHP*(item==Item::Major?45:60)*75/10000);
            hp+=heal;emit(FX::Heal,hero,heal);break;}
        case Item::Atropine:
            if(hp<=MaxHP/4)return;
            hp-=MaxHP/4;fury=10.;emit(FX::Drink,hero,int(item));break;
        case Item::TimeStop:
            interrupt();evade=0;target=hero;frozen=3.;emit(FX::Drink,hero,int(item));break;
        default:
            airborne[slot==0?0:1]={item,hero,(hero+(cursor-hero).cap(18.)).cap(radius-.15),Throw::flight};
            break;
        }
        ++consumed[slot];itemCd[slot]=info(item).cooldown;
    }
    bool inFlames()const{return burn>0&&(boss-flames).len()<=3.+BossRadius;}
    void updateThrows(double dt){
        if(burn>0){
            int ticks=int(std::ceil(2*burn));
            burn=std::max(0.,burn-dt);
            if(ticks>int(std::ceil(2*burn))&&(boss-flames).len()<=3.+BossRadius)
                hitBoss(74,1,false);
        }
        for(auto& shot:airborne){
            if(shot.left<=0)continue;
            shot.left-=dt;
            if(shot.left>0)continue;
            auto item=shot.type;
            emit(FX::Grenade,shot.to,int(item));
            if(item==Item::FlameGrenade){flames=shot.to;burn=10.;}
            if((boss-shot.to).len()>3.+BossRadius||move==Move::ToCenter||move==Move::Collapse)continue;
            if(item==Item::Corrosive)corrosion=20.;
            if(item==Item::Destruction){damageArmor(3);hitBoss(520,14,false);}
            if(item==Item::FlameGrenade)hitBoss(390,32,false);
            if(item==Item::DarkGrenade){darkness=20.;hitBoss(710,12,false);}
        }
    }
    void resolve(bool retaliation=false){
        int i=cast;action=i;cast=-1;
        Skill s=setup.spec(i);recovery=s.recovery;
        Id id=setup.ability(i);
        if(id==Id::CounterSpear&&!retaliation){
            riposte=1.2;emit(FX::Block,hero);return;
        }
        if(id==Id::DashUpperFire){
            s.dmg/=3;s.poise/=3;
            if(volleys>0){--volleys;cast=i;castLeft=.129;recovery=0;}
        }
        if(setup.rune(i,Rune::Cleanse))cleanse();
        if(id==Id::Nell){raiseBarrier();return;}
        if(id==Id::Guardian)meter=100;
        Zone z=weapon(i);
        emit(FX::Cast,hero,i,z);
        bool parried=counterSpirit(i,z);
        if(!z.hits(boss,BossRadius)||move==Move::ToCenter||move==Move::Collapse){
            if(!parried)emit(FX::Miss,hero);
            return;
        }
        if(i==9)mp=std::min(double(MaxMP),mp+manaUnits(36));
        if(setup.rune(i,Rune::Bleed))bleeding=6.;
        bool shout=id==Id::ShoutOfHatred||(!setup.blue&&id==Id::Bash);
        if(setup.rune(i,Rune::Wealth)&&!shout)meter=std::min(100.,meter+4.);
        if(setup.node(i,2)==1)meter=std::min(100.,meter+5);
        if(shout){meter=std::min(100.,meter+(setup.blue?43:18)*(1.+setup.book().gaugeBonus())*(setup.rune(i,Rune::Wealth)?1.4:1.));taunt=setup.blue?7.:10.;}
        if(id==Id::ShieldShock)fortified=10.;
        if(id==Id::FireBullet&&++bulletSequence%3==0)cool[i]=0;
        if(setup.counter(i) && blue() && front()){
            ++counters;begin(Move::Stunned,3.35);emit(FX::Parry,boss);
            meter=std::min(100.,meter+24);
        }
        double poise=s.poise*(setup.chargeable(i)?boost:1.);
        if(move==Move::Break){hitBoss(0,poise,false);return;}
        if(setup.guide){
            if(id==Id::FireBullet)damageArmor(setup.node(i,1)==1?2:1);
            if(id==Id::DashUpperFire&&volleys==0)damageArmor(1);
        }else if(id==Id::BurstCannon||id==Id::LightningBlast)damageArmor(2);
        else if(id==Id::ChargedStinger||id==Id::ShieldCharge)damageArmor(1);
        if(setup.seal(Seal::Drops,.1)>0&&orbCooldown<=0){
            orbTime=10.;orbCooldown=22.-100.*setup.seal(Seal::Drops,0.);
            emit(FX::Power,hero,1);
        }
        bool head=front() && s.type!=Shape::Circle;
        double mult=(head?1.23:1.)*(move==Move::Stunned?1.35:1.)*(taunt>0?1.12:1.);
        if(setup.node(i,1)==0)mult*=head?1.07:1.035;
        mult*=setup.dealt(i,head,guard||ward>0||protectedByGuardian(),move==Move::Stunned,hp);
        if(guard)mult*=(setup.blue?1.14:1.10)+.02*setup.trait(2);
        if(setup.blue&&vengeance>0)mult*=1.+.02*setup.trait(3);
        if(vengeance>0)mult*=1.14;
        if(fury>0)mult*=1.30;
        if(orbTime>0)mult*=1.10;
        if(empower>0 && !setup.blue && setup.chargeable(i)){mult*=1.58+.04*setup.trait(3);empower=0;}
        if(i==9){combo=(elapsed-prevBasic<1.25?(combo+1)%3:0);prevBasic=elapsed;if(combo==2)mult*=1.7;}
        ++landed;heads+=head;
        if(!guard)meter=std::min(100.,meter+1.75*(1.+setup.book().gaugeBonus()));
        critProgress+=setup.critChance(i);
        if(critProgress>=1.){critProgress-=1.;mult*=setup.critPower(i);}
        hitBoss(s.dmg*mult*boost,poise,head);
    }
    int nearby() const {
        if(state!=State::Active||armor||stun>0||frozen>0||evade>0||move==Move::Collapse)return -1;
        for(int j=0;j<2;j++)if(pillar[j]&&(hero-post[j]).len()<=2.)return j;
        return -1;
    }

private:
    void advanceTimers(double dt){
        for(auto& c:cool)c=std::max(0.,c-dt);
        for(double* v:{&dodge,&ward,&corrosion,&darkness,&taunt,&evade,&stun,&flash,&hitFlash,&queuedTime})
            *v=std::max(0.,*v-dt);
        for(double* v:{&orbTime,&orbCooldown,&fury,&frozen,&specialCd,&empower,&vengeance,&riposte,&fortified,&aegis})*v=std::max(0.,*v-dt);
        for(auto& c:itemCd)c=std::max(0.,c-dt);
        if(bleeding>0){
            const double last=bleeding;
            bleeding=std::max(0.,bleeding-dt);
            if(std::ceil(last)>std::ceil(bleeding))hitBoss(30,0,false);
        }
        updateThrows(dt);
        if(state!=State::Active)return;
        recovery=std::max(0.,recovery-dt*attackSpeed());
        mp=std::min(double(MaxMP),mp+dt*53.*MaxMP/1200.*(1.+setup.seal(Seal::ManaEfficiency,.2)+setup.seal(Seal::ManaStream,.15)));
        for(double* v:{&riseCd,&rising,&nellTime,&leadership,&lightStep,&barrierTime,&debuff.slow})*v=std::max(0.,*v-dt);
        if(barrierTime==0)barrierHP=0;
        if(debuff.wound>0){
            double old=debuff.wound;
            debuff.wound=std::max(0.,old-dt);
            if(!frozen&&std::ceil(old)>std::ceil(debuff.wound)){
                applyDamage(hpUnits(180));if(state!=State::Active)return;
            }
        }
    }

    bool updateForcedMovement(const Input& in,double dt){
        if(spirit.hold>0){
            spirit.hold=std::max(0.,spirit.hold-dt);
            double pull=clamp01((.70-spirit.hold)*3.);
            hero=target=spirit.caught*(1.-pull)+(boss+face*2.45)*pull;
            if(spirit.hold==0){push=.52;down=1.5;forced=face*(12./push);emit(FX::Rush,hero);}
            return true;
        }
        if(frozen>0)return true;
        if(guard){meter=std::max(0.,meter-dt*(setup.blue?1.65:3));if(meter<=0)guard=false;}
        if(push>0){hero=hero+forced*std::min(push,dt);push=std::max(0.,push-dt);target=hero;return true;}
        if(grounded()){
            if(in.jump&&canStand()){
                down=0;rising=.40;riseCd=setup.riseCooldown();
                V toward=in.mouse-hero;
                aim=toward.len()>.01?toward.unit():aim;
                forced=aim*(3.1/.40);emit(FX::Evade,hero);
            }else{
                down=std::max(0.,down-dt);return true;
            }
        }
        if(rising>0){
            hero=(hero+forced*std::min(dt,rising)).cap(radius-.34);target=hero;return true;
        }
        return stun>0;
    }

    void useAbilities(const Input& in){
        if(in.sidereal&&spirit.active&&spirit.gauge>=100&&!spirit.sword){
            V d=(in.mouse-hero).unit();if(d.len()<.1)d=aim;
            spirit.cut={Shape::Line,hero-d*1.4,d,23.,2.05};
            spirit.gauge=0;spirit.sword=1.65;emit(FX::Sword,hero);
        }
        if(in.interact && meter<100){
            int j=nearby();
            if(j>=0){pillar[j]=false;meter=std::min(100.,meter+40.);
                emit(FX::Shatter,post[j]);emit(FX::Guard,hero,40);}
        }
        useItem(in.item,in.mouse);
        if(frozen>0)return;
        if(in.guard && (guard||meter>2)){guard=!guard;emit(guard?FX::GuardOn:FX::GuardOff,hero);}
        if(in.special && !specialCd && (!setup.blue||meter>=40)){
            if(setup.blue){meter-=40;specialCd=setup.identityCooldown();ward=4.;vengeance=8.;}
            else{
                meter=std::min(100.,meter+40.);guard=true;specialCd=setup.identityCooldown();empower=8.;
                ward=6.;dodge=0;
                if((hero-boss).len()<8.){taunt=10.;if(move==Move::Hunt)face=(hero-boss).unit();}
            }
            emit(FX::Power,hero);
        }
        if(in.jump && dodge<=0){
            interrupt();aim=(in.mouse-hero).unit();dodge=setup.dodgeCooldown();evade=.32;guard=false;
            recovery=.34;forced=aim*(-3.35/.32);emit(FX::Evade,hero);
        }
    }

    void continueCharge(const Input& in,double dt){
        aim=(in.mouse-hero).unit();charge+=dt;
        if(!in.hold||charge>=chargeTime()){
            double fraction=clamp01(charge/chargeTime());
            boost=fraction>=.9?1.42:fraction>=.46?1.0:.64;
            charging=false;castLeft=setup.spec(cast).wind;
        }
    }

    void continueCast(double dt){
        Id id=setup.ability(cast);
        if(id==Id::LeapAttack||(id==Id::DashUpperFire&&volleys==2)||(!setup.blue&&id==Id::ShieldShock)||id==Id::ShieldCharge||id==Id::ChargedStinger){
            double length=id==Id::ShieldShock?dashLength:id==Id::ShieldCharge?5.15:id==Id::ChargedStinger?1.62:id==Id::LeapAttack?4.5:2.43;
            double step=std::min(dt*attackSpeed(),castLeft)*length/setup.spec(cast).wind;
            V v=boss-hero;
            if(v.dot(aim)>.75*v.len())step=std::min(step,std::max(0.,v.len()-1.96));
            hero=(hero+aim*step).cap(radius-.34);target=hero;
        }
        castLeft-=dt*attackSpeed();if(castLeft<=0)resolve();
    }

    void beginCast(int i,const Input& in){
        queued=-1;if(mp<setup.cost(i)){emit(FX::Dry,hero);return;}
        mp-=setup.cost(i);aim=(in.mouse-hero).unit();cast=i;boost=1.;
        charge=0;charging=setup.chargeable(i);castLeft=setup.spec(i).wind;cool[i]=setup.spec(i).cd;
        if((setup.rune(i,Rune::QuickRecharge)||setup.rune(i,Rune::EpicQuick))&&++quickCounter%5==0)
            for(double& timer:cool)timer*=setup.rune(i,Rune::EpicQuick)?.92:.88;
        volleys=setup.ability(i)==Id::DashUpperFire?2:0;
        if(setup.ability(i)==Id::ShieldShock)dashLength=std::min(5.5,(in.mouse-hero).len());
        if(charging||i==8)emit(FX::Prime,hero,i);
        target=hero;if(setup.ability(i)==Id::Guardian){
            aegis=10;sanctum=hero;meter=100;
        }
    }

    void advanceAction(const Input& in,double dt){
        if(evade>0){hero=(hero+forced*std::min(dt,evade)).cap(radius-.34);target=hero;return;}
        if(riposte>0)return;
        if(in.move)target=in.mouse.cap(radius-.34);
        if(in.stop)target=hero;
        if(in.pressed>=0&&in.pressed<9){queued=in.pressed;queuedTime=.24;}
        if(queuedTime<=0)queued=-1;
        if(charging){continueCharge(in,dt);return;}
        if(cast>=0){continueCast(dt);return;}
        if(recovery>0)return;
        int i=queued>=0?queued:(in.basic?9:-1);
        if(i>=0 && cool[i]<=0){beginCast(i,in);return;}
        V step=target-hero;
        if(step.len()>.01){aim=step.unit();hero=hero+step.cap(dt*(guard?2.7:6.35)*setup.speed()*attackSpeed()*(debuff.slow>0?.55:1.)*(lightStep>0?1.246:1.));}
    }

public:
    void control(const Input& in,double dt){
        advanceTimers(dt);
        if(state!=State::Active||updateForcedMovement(in,dt))return;
        useAbilities(in);
        if(frozen<=0)advanceAction(in,dt);
    }
    double dashLength=0;
    double attackSpeed()const{return std::min(1.4,1.+setup.book().swift()+setup.seal(Seal::SpiritAbsorption,.12)+(fury>0?.2:0.)+(leadership>0?.25:0.));}
    double chargeTime()const{return (setup.ability(cast)==Id::SpearShot?.55:setup.ability(cast)==Id::ChargedStinger?.91:1.03)/((setup.seal(Seal::SuperCharge,.18)>0?1.4:1.)*(setup.rune(cast,Rune::Gale)?1.14:1.)*attackSpeed());}
