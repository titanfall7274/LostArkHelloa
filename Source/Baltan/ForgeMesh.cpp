#include "ForgeMesh.h"
namespace Forge {
void Art::knight(const Raid& r,double t,double stride){
    P f=w(r.aim),s=up(1)^f,o=w(r.hero);
    if(r.evade>0)o+=up(std::sin(Pi*r.evade/.32)*.49);
    if(r.reason==Reason::Fall)o-=up(2);
    double step=std::sin(t*14)*stride;
    double thrust=r.recovery>0?.44*std::sin(Pi*clamp01(r.recovery/.45)):0;
    auto at=[&](double x,double y,double z){return o+f*x+s*y+up(z);};
    Ink armor=r.hitFlash>.25?0xff7962:0xc0d9ea;
    for(double k:{-1.,1.}){
        P ankle=at(k*.19+step*.29*k,.22*k,.17+std::max(0.,k*stride*std::cos(t*14))*.19);
        P knee=at(.14+k*.16,.25*k,.61);
        stone.tube(ankle-f*.06,ankle+f*.25,.15,.115,Dark,7);
        stone.tube(ankle,knee,.129,.184,armor);
        stone.tube(knee,at(0,.19*k,1.01),.17,.19,Iron);
        stone.gem(knee+f*.09,.149,.23,Gold);
        P shoulder=at(0,k*.42,1.48),hand=at(k>0?.39+thrust:.5,k*.54,1.15);
        stone.line(shoulder,hand,.162,Steel);
        stone.tube(shoulder-up(.13),shoulder+up(.065),.316,.286,armor);
        stone.tube(shoulder+up(.065),shoulder+up(.257),.307,.084,Gold);
        stone.line(shoulder+s*k*.22,shoulder+s*k*.29+up(.27),.059,Bone);
        stone.gem(hand,.14,.18,Iron);
    }
    for(int j=0;j<6;j++){
        double a=(j-3)/6.,b=a+1./6;
        auto tail=[&](double v){return at(-.48-.54*stride+std::sin(t*4+v*8)*.075,v*1.18,.21+std::abs(v)*.38);};
        P l=at(-.23,a*.74,1.57),h=at(-.23,b*.74,1.57);
        stone.face(l,h,tail(b),tail(a),j%2?0x175e93:0x114a74);
        if(j==0||j==5)stone.line(l,tail(a),.022,Gold);
    }
    stone.tube(at(0,0,.86),at(0,0,1.56),.268,.42,armor);
    stone.line(at(0,0,.94),at(0,0,1.07),.33,Gold);
    stone.line(at(0,0,1.52),at(0,0,1.71),.265,0x146792);
    stone.tube(at(.06,0,1.64),at(.06,0,1.98),.205,.237,armor);
    stone.tube(at(.06,0,1.98),at(.06,0,2.13),.238,.061,Bone);
    stone.line(at(.09,0,1.84),at(.09,0,1.92),.248,Dark);
    light.line(at(.31,-.099,1.88),at(.31,.099,1.88),.037,Ice);
    stone.tube(at(.09,0,2.08),at(-.49,0,2.27),.104,.031,0x2389cd);
    // Kite shield with a deep central ridge.
    P c=at(r.guard?.73:.5,r.guard?-.21:-.54,1.06);
    P h=s*.466;
    P pts[]={c+up(.87),c+h+up(.55),c+h*.87-up(.29),c-up(.88),c-h*.87-up(.29),c-h+up(.55)};
    for(int i=0;i<6;i++){
        P a=pts[i],b=pts[(i+1)%6];
        stone.tri(a,b,c+f*.22,i%2?0x276290:0x22486c);
        stone.line(a,b,.048,Gold);stone.line(a-f*.11,b-f*.11,.063,armor);
    }
    light.line(c+f*.24-up(.38),c+f*.24+up(.46),.034,Ice);
    light.line(c+f*.24-s*.22,c+f*.24+s*.22,.04,Ice);
    // Armoured cannon with an underslung blade.
    P grip=at(.22+thrust,.59,1.15);
    auto barrel=[&](double a){return grip+f*a+up(a*(r.charging?.02:.126));};
    stone.line(barrel(-.82),barrel(1.98),.098,Iron);
    stone.tube(barrel(.26),barrel(1.65),.226,.16,armor);
    for(double x:{.27,.54,1.35,1.61})stone.line(barrel(x),barrel(x+.085),x<1?.235:.187,Gold);
    light.line(barrel(1.7),barrel(1.87),.135,r.charging?Flame:Ice);
    stone.tube(barrel(1.85),barrel(2.71),.143,0,Bone,5);
    light.tube(barrel(.78)+up(.212),barrel(2.68),.043,0,Ice,4);
    if(r.guard||r.ward>0){
        air.tube(o+up(.12),o+up(1.9),.95,1.07,Ice,24,.11);
        light.arc(o+up(.19),.98,.037,Ice);
        light.arc(o+up(1.79),1.06,.026,Ice,t,2.1,20);
    }
}
void Art::zone(const Zone& z,Ink col,double opacity,double fill,double height){
    P o=w(z.o,height),f=w(z.face),s=w(z.face.side());
    if(z.type==Shape::Line){
        P l=s*z.width,e=f*z.range;
        air.face(o-l,o+l,o+l+e,o-l+e,col,opacity);
        air.face(o-l,o+l,o+l+e*fill,o-l+e*fill,col,.09);
        for(double k:{-1.,1.})light.line(o+l*k,o+l*k+e,.028,col,4);
        light.line(o-l,o+l,.028,col,4);
        light.line(o-l+e,o+l+e,.034,col,4);
    }else{
        double a=z.type==Shape::Fan?std::atan2(z.face.y,z.face.x)-z.width:0;
        double span=z.type==Shape::Fan?z.width*2:Pi*2;
        double inner=z.type==Shape::Fan?.01:z.width;
        air.arc(o,z.range,z.range-inner,col,a,span,80,opacity);
        double p=inner+(z.range-inner)*fill;
        air.arc(o,p,p-inner,col,a,span,80,.059);
        light.arc(o,z.range,.051,col,a,span,80);
        if(inner>.03)light.arc(o,inner+.04,.04,col,a,span,80);
        if(z.type==Shape::Fan)for(double k:{a,a+span})light.line(o,o+radial(z.range,k),.032,col,4);
    }
}
void Art::effects(const Raid& r,double t){
    auto shadow=[&](V at,double width,double amt){
        for(int j=1;j<=12;j++)air.arc(w(at,.025+.0006*j),width*std::sqrt(j/12.),width*std::sqrt(j/12.),0x010610,0,2*Pi,28,.101*amt);
    };
    shadow(r.boss,2.44,r.move==Move::Leap?.25:1.);
    shadow(r.hero,.93,.93);
    const auto& apparition=r.spirit.rush;
    if(apparition.live()&&!apparition.spent){
        const Ink signal=apparition.blue()?0x55d8ff:0xc72f42;
        zone(apparition.lane(),signal,.17,clamp01(apparition.age/apparition.wind),.074);
        const P center=w(apparition.pos(),.098);
        const double angle=std::atan2(apparition.dir.y,apparition.dir.x);
        light.arc(center,1.57,.09,signal,angle-Pi/3,2*Pi/3,36);
        for(int j=0;j<6;j++){
            double h=std::fmod(j*.85+t*1.8,2.5);
            wisp(center+radial(.73,2.39*j+t,h+.11),.64,1.05,apparition.blue()?0x2377d5:0x198e83);
        }
    }
    if(r.spirit.sword>0)zone(r.spirit.cut,0xd79f41,.13,1.-r.spirit.sword/1.65,.085);
    for(int j=0;j<2;j++)if(r.pillar[j])shadow(r.post[j],1.58,.86);
    P o=w(r.boss,.063);
    double a=std::atan2(r.face.y,r.face.x);
    bool ghost=r.ghost();
    Ink front=r.blue()?0x4ddaff:0xaac6cb;
    // White head arc and the opposite blue arc sit directly above the floor.
    light.arc(o,MeleeStop,.106,front,a-Pi*.28,Pi*.56,44);
    light.arc(o,MeleeStop,.106,0x386da1,a+Pi*.72,Pi*.56,44);
    light.tri(o+radial(2.38,a),o+radial(2.04,a-.103),o+radial(2.04,a+.103),front);
    light.tri(o+radial(2.31,a+Pi),o+radial(2.04,a+Pi-.108),o+radial(2.04,a+Pi+.108),0x386da1);
    if(r.move==Move::Rush){
        for(int j=0;j<22;j++){
            double pos=j/22.;
            P trail=o-w(r.face)*pos*4.+radial(1.1,a+Pi*(j%2?.5:-.5),.43);
            wisp(trail,1.07-pos*.58,1.3-pos*.83,0x196c61);
        }
    }
    if(ghost||r.blue()){
        for(int j=0;j<9;j++){
            double wind=2.39*j+.71*t,h=std::fmod(j*1.473+t*1.14,3.49);
            wisp(o+radial(1.29+.33*std::sin(j+t*4),wind,h+.54),1.39,2.07,r.blue()?0x1885fa:0x128878);
        }
    }
    // Ground mist traces the broken slabs, with cinders rising in the eddies.
    for(int j=0;j<32;j++){
        double base=j*2.39996;
        double d=4.26+std::fmod(j*5.68,r.radius-4.81);
        double age=std::fmod(.166*t+.612*j,1.);
        P center=radial(d,base+.061*std::sin(.37*t+j),.16);
        wisp(center,2.82+.56*std::sin(t*.54+j),.72+.17*std::cos(j*.77+t),0x1b373e);
        P mote=center+radial(.37*age,base+age*3.,1.37*age);
        double size=.017*std::sin(Pi*age);
        light.tube(mote,mote+up(.067),size,0,0x479a92,4);
    }
    for(int j=0;j<14;j++){
        double phi=j*2.39+.01*t;
        double height=std::fmod(t*.61+1.371*j,2.78);
        wisp(radial(r.radius-.61+.38*std::sin(j),phi,height-.38),1.74,2.14,0x185f5d);
    }
    if(r.move==Move::Collapse||r.move==Move::Break){
        double u=r.progress();
        for(int j=0;j<24;j++){
            double phi=j*Pi/12+t*.27;
            P loc=radial(r.move==Move::Break?2.56:r.nextRadius(),phi,.48+.18*std::sin(6*t+j*2.28));
            wisp(loc,1.51,1.68+2.31*u,r.move==Move::Break?0x068888:0x9e3544);
        }
    }
    const auto danger=r.warnings();
    if(r.threatened(danger)){
        light.arc(w(r.hero,.112),HeroRadius,.052,0xd82231,0,Pi*2,36);
    }else air.arc(w(r.hero,.103),HeroRadius,.029,Ice,0,Pi*2,24,.36);
    if((r.target-r.hero).len()>.3)light.arc(w(r.target,.094),.31+.12*std::sin(t*9),.042,Ice);
    air.clipRadius=light.clipRadius=r.radius-.025;
    for(const auto& z:danger)zone(z,r.blue()?0x3983ac:0xbf2137,.137+r.progress()*.114,r.progress());
    if(r.charging){
        double amount=clamp01(r.charge/r.chargeTime());
        P center=w(r.hero,.97),gun=center+w(r.aim)*1.36;
        wisp(gun,1.47+amount,1.33+amount,amount>.9?0xffb533:0xb53914);
        wisp(center,2.64*amount,2.92*amount,0xbc3412);
        for(int j=0;j<14;j++){
            double phase=std::fmod(t*2.1+j*.327,1.);
            P trail=radial(1.43*(1.-phase),t*2.+j*2.41,.32*std::sin(j+t));
            light.tube(gun+trail,gun+trail*.71,.027*amount,0,0xff9637,3);
        }
    }
    if(r.aegis>0){
        P p=w(r.sanctum,.093);
        double fade=std::min(1.,r.aegis);
        for(int j=0;j<12;j++){
            double phi=Pi*j/6+.08*t;
            air.arc(p,9.93,.21,0xeab851,phi,.485,12,.46*fade);
            air.arc(p,9.64,.058,0xf6d17a,phi,.485,12,.66*fade);
            P b=p+radial(9.77,phi);
            wisp(b+up(.68),.91,1.86,0xbc9847);
            for(int n=0;n<3;n++)
                air.arc(p+up(n*.32),10.-n*.14,.14,0xffc250,phi,.494,11,.19*fade);
        }
        if(r.protectedByGuardian()){
            for(int j=0;j<5;j++){
                double theta=j*Pi*.4+t;
                light.arc(w(r.hero,.113),1.04,.028,0xe9cb77,theta,1.09,11);
            }
        }
    }
    if(r.riposte>0||r.empower>0||r.fortified>0){
        P center=w(r.hero,.124);
        Ink hue=r.riposte>0?0xea8e42:r.empower>0?0xefbb4f:0x70c6ec;
        for(int j=0;j<3;j++){
            double angle=t*2.5+j*2.094;
            light.arc(center+up(.38*j),.82+.071*j,.029,hue,angle,1.87,23);
            wisp(center+radial(.93,angle,.36*j),.79,1.19,hue);
        }
    }
    air.clipRadius=light.clipRadius=0;
    if(r.move==Move::Break||r.blue()||r.move==Move::Stunned){
        for(int j=0;j<3;j++)
            light.arc(o+up(.15+.16*j),2.13+j*.23,.052,r.blue()?Ice:Gold,t*2+j*2.1,2.35,18);
    }
    for(int i=0;i<54;i++){
        double h=std::fmod(t*.83+i*.891,2.67);
        P shard=o+radial(1.81+.34*std::sin(i+t*4),i*2.41+.22*t,h+.19);
        light.tube(shard,shard+up(.13),.026*(1.-h/2.68),0,0x36c5ae,3);
    }
    for(int i=0;i<174;i++){
        double a1=i*14.34,d=std::fmod(i*2.541,22.)+.5,h=std::fmod(i*.997+t*(i%4*.24+.53),8.)-1.9;
        P p=radial(d,a1,h)+P(std::sin(t+i),std::cos(t*.7+i),0);
        light.tube(p,p+up(.072+.14*(i%3)),.019,0,i%2?0x439c96:0x4888a1,3);
    }
}
}
