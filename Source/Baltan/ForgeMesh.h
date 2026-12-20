#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Encounter.h"
namespace Forge {
using P=FVector;
using Ink=uint32;
inline P w(V p,double z=0){return {p.y,p.x,z};}
inline P up(double z){return {0,0,z};}
inline P radial(double r,double a,double z=0){return w(polar(a)*r,z);}
constexpr Ink Gold=0xeeb369,Steel=0x758297,Iron=0x353b4a,Dark=0x181c27,
Bone=0xffefc6,Flame=0xff4a15,Ice=0x55eaff,Red=0x9f2931;
inline FLinearColor ink(Ink c,double alpha=1){
    FLinearColor f=FLinearColor::FromSRGBColor(FColor(c>>16,(c>>8)&255,c&255));
    f.A=alpha;return f;
}
struct Batch {
    TArray<P> pts,normals;
    TArray<FColor> cols;
    TArray<int32> idx;
    double clipRadius=0;
    // Clip only the telegraphs against an inscribed 96-gon, in the same plane as the arena.
    void clip(P a,P b,P c,P d,Ink col,double alpha,bool triangle){
        double radius=clipRadius;clipRadius=0;
        TArray<P,TInlineAllocator<32>> in{a,b,c},out;
        if(!triangle)in.Add(d);
        for(int k=0;k<96 && !in.IsEmpty();k++){
            P normal=radial(1,k*Pi/48);
            P prev=in.Last();
            double pd=(prev|normal)-radius;
            out.Reset();
            for(P point:in){
                double dist=(point|normal)-radius;
                if((pd>0)!=(dist>0))out.Add(prev+(point-prev)*(pd/(pd-dist)));
                if(dist<=0)out.Add(point);
                prev=point;pd=dist;
            }
            Swap(in,out);
        }
        for(int j=2;j<in.Num();j++)face(in[0],in[j-1],in[j],in[j],col,alpha,true);
        clipRadius=radius;
    }
    void face(P a,P b,P c,P d,Ink color,double alpha=1,bool triangle=false){
        if(clipRadius>0 && std::max({a.SizeSquared2D(),b.SizeSquared2D(),c.SizeSquared2D(),d.SizeSquared2D()})>clipRadius*clipRadius){
            clip(a,b,c,d,color,alpha,triangle);return;
        }
        P n=((c-a)^(b-a)).GetSafeNormal();
        int i=pts.Num();FColor tint=ink(color,alpha).ToFColor(false);
        for(P v:{a,b,c}){pts.Add(v*100);normals.Add(n);cols.Add(tint);}
        idx.Append({i,i+1,i+2});
        if(!triangle){
            pts.Add(d*100);normals.Add(n);cols.Add(tint);
            idx.Append({i,i+2,i+3});
        }
    }
    void tri(P a,P b,P c,Ink color,double alpha=1){face(a,b,c,c,color,alpha,true);}
    void tube(P a,P b,double ra,double rb,Ink color,int sides=8,double alpha=1){
        P n=(b-a).GetSafeNormal();
        if(n.IsNearlyZero())return;
        P u=((std::abs(n.Z)>.9?P(1,0,0):up(1))^n).GetSafeNormal(),v=n^u;
        P prev=u;
        for(int i=1;i<=sides;i++){
            double angle=2*Pi*i/sides;
            P t=u*std::cos(angle)+v*std::sin(angle);
            if(rb>0){
                face(a+prev*ra,b+prev*rb,b+t*rb,a+t*ra,color,alpha);
                tri(b,b+t*rb,b+prev*rb,color,alpha);
            }else tri(a+prev*ra,b,a+t*ra,color,alpha);
            tri(a,a+prev*ra,a+t*ra,color,alpha);prev=t;
        }
    }
    void line(P a,P b,double size,Ink c,int n=6){tube(a,b,size,size,c,n);}
    void gem(P o,double r,double z,Ink c,int n=6){
        tube(o-up(z),o,r*.04,r,c,n);tube(o,o+up(z),r,0,c,n);
    }
    void arc(P o,double r,double wide,Ink color,double a=0,double span=2*Pi,int n=64,double alpha=1){
        for(int i=0;i<n;i++){
            double l=a+span*i/n,h=a+span*(i+1)/n;
            face(o+radial(r-wide,l),o+radial(r,l),o+radial(r,h),o+radial(r-wide,h),color,alpha);
        }
    }
    void submit(UProceduralMeshComponent* mesh,int section){
        if(pts.IsEmpty()){mesh->ClearMeshSection(section);return;}
        TArray<FVector2D> uv;
        if(section==5)for(int j=0;j<pts.Num();j++)uv.Add(FVector2D((j%4==1||j%4==2)?1:0,j%4>=2?1:0));
        if(section==3)for(P p:pts){
            // The medallion keeps its world size. Only the surrounding stone
            // occupies extra space, with the same UVs after either collapse.
            constexpr double center=531., textureEdge=1300., arenaEdge=Arena::outer*100.;
            double dist=p.Size2D();
            double mapped=std::min(dist,center)+std::max(0.,dist-center)*(textureEdge-center)/(arenaEdge-center);
            double scale=(mapped/std::max(.001,dist))*(1.+.068*(1.-clamp01((mapped-530.)/613.)));
            uv.Add(FVector2D(.5+p.Y*scale/(2*textureEdge),.5-p.X*scale/(2*textureEdge)));
        }
        mesh->CreateMeshSection(section,pts,idx,normals,uv,cols,TArray<FProcMeshTangent>(),false);
        pts.Reset();idx.Reset();normals.Reset();cols.Reset();
    }
};
struct Art {
    Batch stone,light,air,paving,veil,haze,rift;
    void wisp(P center,double width,double height,Ink tint){
        P u=P(0,width*.5,0),v=P(.3597,0,.3473)*height;
        haze.face(center-u+v,center+u+v,center+u-v,center-u-v,tint);
    }
    void flush(UProceduralMeshComponent* mesh){
        stone.submit(mesh,0);light.submit(mesh,1);air.submit(mesh,2);if(!paving.pts.IsEmpty())paving.submit(mesh,3);
        if(!veil.pts.IsEmpty())veil.submit(mesh,4);
        haze.submit(mesh,5);if(!rift.pts.IsEmpty())rift.submit(mesh,6);
    }

#include "Presentation/Arena/Masonry.inl"

    void shield(P o,double t,bool wall){
        Ink tint=wall?0x4b9aff:0x41cffa;
        auto v=[&](double a,double b){return o+radial(1.17*std::cos(b),a,1.23+1.45*std::sin(b));};
        for(int j=-3;j<6;j++)for(int i=0;i<28;i++){
            double a=i*Pi/14+t*.48,b=(i+1)*Pi/14+t*.48;
            double u=j*Pi/12,v1=u+Pi/12;
            air.face(v(a,u),v(b,u),v(b,v1),v(a,v1),tint,.046+.027*std::cos(i*7+j*4+6*t));
            if((i+j*2)%14==0)light.line(v(a,u),v(a,v1),.011,tint,4);
        }
        for(int i=0;i<3;i++)light.arc(o+up(.19),1.02-i*.087,.032,tint,t*2+i*2.09,1.86,24);
    }
    void gunlance(const Event& e,double a){
        const Zone& z=e.area;
        int move=e.value;
        P f=w(z.face),right=w(z.face.side()),origin=w(z.o,.92);
        bool blast=move==3||move==10;
        bool piercing=move==7||move==0;
        bool holy=move==8;
        double duration=holy?1.:move==10?.75:move==3?.52:move==6?.56:.34;
        if(a>=duration)return;
        double t=a/duration,k=1.-t;
        if(move==4||move==2||move==1){
            double turn=std::atan2(z.face.y,z.face.x);
            Ink color=move==4?0x72c8fc:move==1?0xf69739:0xffd15d;
            P p=origin+f*1.63;
            wisp(p,2.7*k,2.8,color);
            for(int j=0;j<4;j++){
                double radius=z.range*(1-k*k*.69)-.14*j;
                if(radius<.15)continue;
                P center=origin+up(.18*(j-2)+.38*t);
                air.arc(center,radius,.35,color,turn-z.width,z.width*2,32,k*.36);
                light.arc(center,radius,.039*k,color,turn-z.width,z.width*2,32);
            }
        }
        if(holy||move==6){
            P base=w(z.o,.09);
            Ink tint=holy?0xf9c65e:0x329adb;
            for(int j=0;j<4;j++){
                double radius=z.range*(1.-k*k*k)*(.74+.08*j);
                if(radius>.07){
                    air.arc(base,radius,.27,tint,0,Pi*2,72,.27*k);
                    light.arc(base,radius,.033,tint,0,Pi*2,72);
                }
            }
            for(int j=0;j<(holy?18:12);j++){
                double phi=j*2.4;
                P p=base+radial(z.range*.7,phi);
                P q=p+up(k*(holy?5.:1.68));
                if(!holy)stone.tube(p-up(.12),q+radial(.41,phi),.22*k,0,0x344051,5);
                else air.tube(p,q,.19*k,.042,tint,5,.47*k);
                wisp(p+up(.26),1.37*k,2.6*k,tint);
            }
            wisp(origin,4.8*k,7.3*k,tint);
        }
        if(blast||piercing||move==5){
            int volleys=move==10?6:move==3?4:1;
            P muzzle=origin+f*1.4+right*.38;
            for(int j=0;j<volleys;j++){
                double u=(a-j*(duration*.12))/(duration*(volleys==1?1.:.43));
                if(u<0||u>=1)continue;
                double fall=1-u,pulse=std::sin(Pi*u),span=move==10?2.16:move==3?1.43:move==5?.75:.65;
                P dir=w(z.face.rot(move==3?(j-1.5)*.146:0.));
                P end=origin+dir*z.range;
                P hit=muzzle+(end-muzzle)*clamp01(u*3.2);
                Ink tone=move==7?0xf04327:0xfc781e;
                wisp(muzzle,span*4*fall,span*4*fall,0xffb23d);
                wisp(hit,span*5*pulse,span*4*pulse,tone);
                wisp(hit,span*2*pulse,span*2*pulse,0xffe9b2);
                for(int h=0;h<(piercing?10:19);h++){
                    double b=h*2.39+.73*j;
                    P side=up(std::sin(b))+right*std::cos(b);
                    P p=muzzle+side*(.24*span);
                    P tip=hit+side*(span*(piercing?.3:1.32)*(.5+.4*std::sin(b+u*12.)));
                    light.tube(p+(tip-p)*u,tip,span*(piercing?.026:.041)*fall,0,h%3?tone:0xffcb72,3);
                    P smoke=hit+side*(u*span)+up(.16+u*.79);
                    if(h%3==0)air.tube(smoke,smoke+up(.49),.33*fall,.2*fall,0x29181d,5,.17*fall);
                }
                light.tube(muzzle+(hit-muzzle)*u,hit,.085*fall,.025,0xffedc4,6);
                air.tube(muzzle,hit,.24*span*fall,.19*fall,tone,7,.26*fall);
                if(blast)for(int h=0;h<16;h++){
                    P b=right*std::cos(h*Pi/8)+up(std::sin(h*Pi/8));
                    P c=right*std::cos((h+1)*Pi/8)+up(std::sin((h+1)*Pi/8));
                    light.line(hit+b*span*pulse,hit+c*span*pulse,.029*fall,0xff9234,3);
                }
            }
        }
    }
    void skill(const Event& e,double age,bool blue){
        if(!blue&&e.value!=9){gunlance(e,age);return;}
        const Zone& z=e.area;
        int i=e.value;
        double life=i==8?.89:i==9?.16:i==4?.52:.36;
        if(age>=life)return;
        double u=age/life,k=1-u,s=1.-k*k*k;
        P o=w(z.o,.17),f=w(z.face),d=w(z.face.side());
        Ink tint=blue||i==0||i==4?0x49c3fd:i==9?0xffe3b4:0xff782a;
        Ink core=blue?0xb7feff:0xffdf9a;
        if(z.type==Shape::Line){
            P a=o+up(.93)+d*.38;
            for(int j=-3;j<=3;j++){
                double offset=j*z.width*.223;
                P end=a+f*z.range*(.98-.043*std::abs(j))+d*offset+up(.35*offset*std::sin(j));
                light.tube(a+f*(u*2.2),end,.006,(j==0?.143:.044)*k,j==0?core:tint,5);
                air.tube(a,end,.19*k,.035,tint,7,.14*k);
            }
            if(i!=9)for(int j=0;j<22;j++){
                P b=a+f*(.4+(j%4)*.48+u*3.);
                P v=f+d*std::sin(2.43*j)+up(std::cos(j*2.43));
                light.tube(b+v*s*.62,b+v*s,.029*k,0,tint,4);
            }
        }else if(z.type==Shape::Fan){
            double a=std::atan2(z.face.y,z.face.x)-z.width;
            for(int j=0;j<3;j++){
                double r=z.range*(.62+.38*s-.087*j);
                air.arc(o+up(.52+j*.08),r,.44,tint,a,z.width*2,42,k*.29);
                light.arc(o+up(.52+j*.08),r,.077*k,j?core:tint,a,z.width*2,42);
            }
            for(int j=0;j<23;j++){
                P v=radial(z.range*(.69+(j%5)*.071),a+z.width*2*j/22,.52+std::sin(j*4)*.34);
                light.tube(o+up(.78)+v*u,o+up(.65)+v,.035*k,0,tint,4);
            }
        }else{
            double r=z.range*(.26+s*.74);
            for(int j=0;j<3;j++){
                light.arc(o+up(j*.04),r-.19*j,.079*k,tint,j*2.09+age*3,2.03,28);
                air.arc(o+up(j*.04),r-.19*j,.45,tint,j*2.09+age*3,2.03,28,k*.24);
            }
            if(i==5||i==1)for(int j=0;j<34;j++){
                P v=radial(r*(.62+.08*(j%5)),j*2.4);
                P tip=o+v*1.104+up(k*(.63+.21*(j%5)));
                stone.tube(o+v-up(.21),tip,.22*k,0,0x424559,5);
                light.line(o+v,tip,.037*k,tint,3);
            }
            if(i==3||i==8)for(int j=0;j<(i==8?15:7);j++){
                double power=std::max(0.,1.-std::abs(u*1.7-.17*(j%5)));
                if(power<.03)continue;
                P p=o+radial(z.range*(.22+j%5*.175),j*2.4);
                light.arc(p,.49,.06*power,tint);
                P prev=p;
                for(int n=1;n<=10;n++){
                    P next=p+up(n*1.01)+radial((blue?.49:.142),std::floor(age*21)+j*3.51+n*12.94);
                    light.line(prev,next,.068*power,core,5);
                    air.tube(prev,next,.18*power,.23*power,tint,6,.24*power);
                    prev=next;
                }
                for(int h=0;h<9;h++)
                    light.tube(p,p+radial(s*.88,h*.698,k*(1+.22*(h%4))),.08*power,0,tint,4);
            }
        }
    }
    void knight(const Raid& r,double t,double stride);
    void zone(const Zone& z,Ink col,double opacity,double fill,double height=.08);
    void effects(const Raid& r,double t);
};
}
