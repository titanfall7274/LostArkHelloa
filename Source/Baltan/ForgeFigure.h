#pragma once
#include "ForgeMesh.h"
#include "Serialization/MemoryReader.h"

// Rigid plate groups baked from the Blender scene. Rest coordinates are in metres.
namespace Forge {
struct Figure {
    UProceduralMeshComponent* joints[6]={};
    UProceduralMeshComponent* silhouette[6]={};
    int jointCount=5;
    bool ready=false,spectral=false;
    TStrongObjectPtr<UMaterialInterface> ironMail,soul,hit,blue;
    UMaterialInterface* previous=nullptr;
    template<typename Factory>
    void load(const FString& stem,Factory make){
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*(FPaths::ProjectContentDir()/TEXT("Figures")/(stem+TEXT(".mesh")))))return;
        FMemoryReader ar(bytes);
        ironMail.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/Hide.Hide")));
        hit.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/Hit.Hit")));
        blue.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/Frost.Frost")));
        soul.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/Phantom.Phantom")));
        jointCount=stem==TEXT("Valtan")?6:5;
        for(int j=0;j<jointCount;j++){
            auto* part=make();
            part->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/Mail.Mail")));
            joints[j]=part;
            for(int slot=0;slot<2;slot++){
                int32 n=0,k=0;ar<<n<<k;
                if(n<0||n>150000||k<0||k>900000||k%3!=0||ar.TotalSize()-ar.Tell()<n*28+k*4)return;
                if(!n)continue;
                Batch b;
                for(int i=0;i<n;i++){
                    float p[6];uint8 rgb[4];
                    ar.Serialize(p,24);ar.Serialize(rgb,4);
                    b.pts.Add(P(p[0],p[1],p[2])*100);
                    b.normals.Add(P(p[3],p[4],p[5]));
                    b.cols.Add(FColor(rgb[0],rgb[1],rgb[2]));
                }
                b.idx.SetNumUninitialized(k);ar.Serialize(b.idx.GetData(),4*k);
                for(int32 v:b.idx)if(v<0||v>=n)return;
                b.submit(part,slot);
            }
            if(stem==TEXT("Vanguard")){
                auto* proxy=make();
                proxy->SetCastShadow(false);
                proxy->SetRenderInMainPass(false);
                proxy->SetRenderInDepthPass(false);
                proxy->SetCustomDepthStencilValue(2);
                if(auto* section=part->GetProcMeshSection(0))proxy->SetProcMeshSection(0,*section);
                silhouette[j]=proxy;
            }
        }
        ready=ar.AtEnd()&&!ar.IsError();
        UE_LOG(LogTemp,Display,TEXT("FIGURE %s ready %d"),*stem,ready);
    }
    void visibilityPass(P eye,bool enabled){
        // Project the actual animated armour onto the same camera rays in
        // front of the boss. TargetOutline restores its depth for occlusion.
        for(int j=0;j<jointCount;j++){
            auto* proxy=silhouette[j];
            if(!proxy)continue;
            proxy->SetRenderCustomDepth(enabled);
            if(!enabled)continue;
            const auto& pose=joints[j]->GetComponentTransform();
            proxy->SetWorldTransform(FTransform(pose.GetRotation(),
                eye+(pose.GetLocation()-eye)*.72,pose.GetScale3D()*.72));
        }
    }
    void pose(bool enemy,const Raid& r,double t,double stride,double endTime){
        V dir=enemy?r.face:r.aim;
        P root=w(enemy?r.boss:r.hero);
        if(enemy){
            spectral=r.ghost();
            auto* skin=r.blue()?blue.Get():r.flash>.047?hit.Get():spectral?soul.Get():ironMail.Get();
            if(skin!=previous){
                previous=skin;
                for(int j=0;j<jointCount;j++)joints[j]->SetMaterial(0,skin);
            }
        }
        double unit=enemy?.658:.229;
        double phase=t*(enemy?8:14);
        double lift=(spectral?.107+.079*std::sin(t*3.6):0.)+std::abs(std::cos(phase))*stride*.084+.029*std::sin(t*2.82);
        double down=enemy?(r.move==Move::Stunned?std::min({1.,r.progress()*9,r.left*4}):0.):0.;
        if(enemy&&r.state==State::Won)down=clamp01(endTime*2);
        if(!enemy&&r.state==State::Lost){
            if(r.reason==Reason::Fall)root.Z-=std::min(15.,endTime*endTime*9);
            else down=clamp01(endTime*3);
        }
        if(!enemy&&r.evade>0)root.Z+=.47*std::sin(r.evade*Pi/.32);
        if(enemy&&r.move==Move::ToCenter)root.Z+=std::sin(Pi*r.progress())*3.12;
        if(enemy && r.move==Move::Leap){
            root+=w((r.marked-r.boss)*r.progress());
            root.Z+=std::sin(Pi*r.progress())*3.22;
        }
        if(!enemy && ((r.setup.blue&&!r.setup.guide&&r.cast==1)||(!r.setup.blue&&!r.setup.nell&&r.cast==6)))
            root.Z+=std::sin(r.castLeft/r.setup.spec(r.cast).wind*Pi)*.84;
        double wind=0,swing=0;
        if(enemy){
            if(r.move==Move::Cleave||r.move==Move::Counter||r.move==Move::Quake||r.move==Move::Break)
                wind=std::sin(r.progress()*Pi*.56);
            if(r.move==Move::Return||r.move==Move::Flare)swing=std::pow(1.-r.progress(),2);
            if(r.move==Move::Rush)wind=.41;
            if(int(r.move)>=15)wind=.8*std::sin(Pi*r.progress());
            if(r.move==Move::Wheel||r.move==Move::Blast)dir=dir.rot(r.progress()*2*Pi);
            // Keep the shoulder coiled until impact. Drive the blade through the
            // target in the last part of the windup, then recover out of the arc.
            if(r.move==Move::Cleave||r.move==Move::Counter||r.move==Move::Quake||
               r.move==Move::Hook||r.move==Move::Wheel||r.move==Move::Volley||r.move==Move::Blast){
                double reach=clamp01(1.-r.left/.195);
                double snap=reach*reach*(3.-2.*reach);
                wind=std::sin(Pi*.5*clamp01(1.5*r.progress()))*(1.-snap);
                swing=snap;
            }
            if(r.move==Move::Return){
                double u=clamp01(r.progress()*1.25);
                dir=dir.rot(u*u*(3.-2.*u)*Pi);
                wind=std::sin(r.progress()*Pi);
                swing=std::max(swing,clamp01(1.-r.left/.21));
            }
            if(r.move==Move::Hunt)swing=clamp01(1.-(r.duration-r.left)/.26);
            if(r.move==Move::Leap){wind=std::sin(Pi*r.progress());swing=clamp01(1.-r.left/.24);}
            if(r.move==Move::Break)wind=.72+.19*std::sin(t*7);
            if(r.move==Move::Stunned)wind=0;
        }else{
            wind=r.charging?clamp01(r.charge):0.;
            swing=clamp01(r.recovery*2.8);
        }
        auto rootRot=w(dir).Rotation().Quaternion();
        if(!enemy){
            const double fallen=r.rising>0?r.rising/.40:r.down>0?std::min(clamp01((.28-r.push)/.24),clamp01(r.down/.24)):0.;
            const double arc=r.push>0?std::sin(Pi*r.push/(r.push>.28?.52:.28)):0.;
            const double roll=r.rising>0?24*std::sin(Pi*r.rising/.4):0.;
            rootRot=rootRot*FRotator(83*fallen-17*r.stun/.34,0,roll).Quaternion();
            root+=up(.39*fallen+.43*arc+(r.spirit.hold>0?1.34:0.));
        }
        FQuat torso=FQuat::Identity;
        P chestOffset(0,0,0);
        for(int j=0;j<5;j++){
            int side=j%2?1:-1;
            bool leg=j==1||j==2,arm=j>=3;
            double step=stride*side*std::sin(phase);
            P anchor=P(0,0,enemy?2.68:3.05),offset=up(lift-down*.77);
            double pitch=-down*52-5*stride,yaw=0,roll=0;
            if(!enemy){pitch-=r.guard?12:6;yaw=-14;}
            else {
                pitch-=15.;
                if(!leg)yaw+=j==0?-16.:5.;
                if(j==3){pitch+=4.*std::sin(1.9*t)+9.;roll+=10.;yaw+=29.;offset+=P(-.16,.036,.08);}
                if(j==4){roll-=27.+wind*13;pitch+=13.-wind*18+swing*16;offset+=P(.22,-.09,-.12);}
                if(r.move==Move::ToCenter){
                    pitch-=std::sin(r.progress()*Pi)*27.;
                    if(arm)roll+=side*38.*std::sin(r.progress()*Pi);
                }
                if(r.move==Move::Aim||r.move==Move::Rush){
                    pitch-=r.move==Move::Aim?r.progress()*19.:20.;
                    if(arm)roll+=side*23;
                }
            }
            if(leg){
                pitch=step*22-down*26;
                offset=up(std::max(0.,step*.22)-down*.17);
            }else if(arm){
                anchor=P(0,side*1.39,enemy?4.74:4.94);
                if(!enemy)offset.X+=down*1.04;
                pitch+=-step*15;
                if(j==3){
                    if(enemy){
                        roll+=wind*67-swing*24;
                        pitch+=wind*43-swing*32;
                        yaw+=wind*31-swing*71;
                    }else{
                        offset.X+=swing*1.36-wind*.61;
                        pitch+=wind*8-swing*5;
                        yaw=-swing*8+12*(1-swing);
                        offset.Y+=.34;
                        if(r.action==3||r.action==5||r.action==10)offset.X-=swing*1.94;
                    }
                }else if(!enemy && (r.guard||r.ward>0||r.riposte>0||((r.action==4||r.action==1)&&swing>0))) {
                    offset+=P(.88+swing*.69,.35,.49);pitch+=14;yaw=32;
                }else if(!enemy){offset.Y-=.25;yaw=-26;pitch+=9;
                }
            }else{
                yaw+=-wind*21+swing*24;
                pitch+=enemy?(r.flash*42+6*wind-17*swing+2.*std::sin(t*2.2)):(r.hitFlash*27-8*swing);
            }
            FQuat local=FRotator(pitch,yaw,roll).Quaternion();
            if(j==0){
                torso=local;
                chestOffset=anchor-torso.RotateVector(anchor)+offset;
            }
            // Bind each arm at the shoulder socket after the full chest transform,
            // including knee drops, winding up a strike, and hit recovery.
            if(arm&&enemy){
                P socket=torso.RotateVector(anchor)+chestOffset;
                offset=socket-anchor+(offset-up(lift-down*.77));
            }
            P shift=(anchor-local.RotateVector(anchor)+offset)*unit;
            joints[j]->SetWorldLocationAndRotation((root+rootRot.RotateVector(shift))*100,rootRot*local);
            if(!j&&enemy&&jointCount==6){
                joints[5]->SetVisibility(r.armor);
                if(r.armor)joints[5]->SetWorldTransform(joints[0]->GetComponentTransform());
            }
        }
    }
};
}
