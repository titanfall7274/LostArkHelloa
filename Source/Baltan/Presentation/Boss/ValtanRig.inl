    bool loadSkin(){
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*(FPaths::ProjectContentDir()/TEXT("Figures/Valtan.skin"))))return false;
        if(bytes.Num()<8||FMemory::Memcmp(bytes.GetData(),"VSK1",4))return false;
        FMemoryReader ar(bytes);
        int32 count;
        ar.Seek(4);ar<<count;
        if(count<=0||8+25LL*count!=bytes.Num())return false;
        for(int slot=0;slot<2;slot++){
            auto* section=nodes[Chest].part->GetProcMeshSection(slot);
            if(!section)return false;
            auto& s=surfaces[slot];
            for(auto& v:section->ProcVertexBuffer){
                s.positions.Add(v.Position);
                s.normals.Add(v.Normal);
            }
        }
        for(int i=0;i<count;i++){
            uint8 slot;ar<<slot;
            if(slot>1)return false;
            auto& s=surfaces[slot];
            auto& v=s.weights.AddDefaulted_GetRef();
            ar<<v.index;ar.Serialize(v.joint,4);ar.Serialize(v.weight,16);
            if(!s.positions.IsValidIndex(v.index))return false;
            v.point=s.positions[v.index];
            v.normal=s.normals[v.index];
            double sum=0;
            for(int k=0;k<4;k++){
                if(v.joint[k]>=Count||!std::isfinite(v.weight[k])||v.weight[k]<0)return false;
                sum+=v.weight[k];
            }
            if(std::abs(sum-1.)>1e-5)return false;
        }
        UE_LOG(LogTemp,Display,TEXT("VALTAN skin vertices=%d"),count);
        return !ar.IsError();
    }
    void deform(){
        // Rebase the final IK transforms into the moving chest component. The
        // same bind coordinates drive skin, embedded scars and luminous veins.
        FQuat rotation[Count];
        P offset[Count];
        const FQuat inv=shownRot[Chest].Inverse();
        for(int j=0;j<Count;j++){
            rotation[j]=inv*shownRot[j];
            offset[j]=100.*(inv.RotateVector(shownPos[j]-shownPos[Chest])+
                rotation[j].RotateVector(nodes[Chest].rest-nodes[j].rest));
        }
        for(int slot=0;slot<2;slot++){
            auto& s=surfaces[slot];
            for(const auto& v:s.weights){
                P pos=P::ZeroVector,normal=P::ZeroVector;
                for(int k=0;k<4&&v.weight[k]>0;k++){
                    const int j=v.joint[k];
                    pos+=(rotation[j].RotateVector(v.point)+offset[j])*v.weight[k];
                    normal+=rotation[j].RotateVector(v.normal)*v.weight[k];
                }
                s.positions[v.index]=pos;
                s.normals[v.index]=normal.GetSafeNormal();
            }
            nodes[Chest].part->UpdateMeshSection(slot,s.positions,s.normals,{},{},{});
        }
    }
    bool ready=false;
    TStrongObjectPtr<UMaterialInterface> skin,spirit,flash,frost,ember;
    UMaterialInterface* current=nullptr;
    struct Sample {P inner,outer;double time;};
    TArray<Sample> trail;
    double last=-1.;
    Move prior=Move::Hunt;
    FQuat facing=FQuat::Identity;
    P footfall=P::ZeroVector,tip=P::ZeroVector;
    // The exporter emits the two sides of the cutting edge in order. Sample
    // by arc length so neither the short return hook nor the horns steal a trail.
    static constexpr int EdgeSamples=7;
    P localEdge[EdgeSamples]{},bladeEdge[EdgeSamples]{},mouth,scapula,impactOrigin=P::ZeroVector;
    bool bindBladeEdge(const TArray<P>& rim){
        if(rim.Num()<2*EdgeSamples || rim.Num()%2)return false;
        TArray<double> distance;
        distance.Add(0.);
        for(int i=2;i<rim.Num();i+=2)
            distance.Add(distance.Last()+(rim[i]-rim[i-2]).Size());
        if(distance.Last()<1.)return false;
        int j=0;
        for(int i=0;i<EdgeSamples;++i){
            double d=distance.Last()*i/(EdgeSamples-1);
            while(j+1<distance.Num()&&distance[j]+distance[j+1]<2*d)++j;
            localEdge[i]=(rim[2*j]+rim[2*j+1])*.005;
        }
        return true;
    }
    double effort=0.,land=-1.,roar=0.;
    StrikePose release,held;
    double recoverAt=-1.,recoverDuration=.393,rollAngle=0.;
    // Keep momentum at contact, then bring the weapon into the next guard.
    // Ease the target before solving the elbow, so reach stays bounded.
    void recover(StrikePose& a,const Raid& r,bool cut){
        if(cut)recoverAt=-1.;
        else if(prior!=r.move){
            release=held;
            recoverAt=r.elapsed;
            recoverDuration=r.move==Move::Return?.341:prior==Move::Return?.46:.393;
        }
        if(recoverAt>=0.){
            double f=StrikePose::ease((r.elapsed-recoverAt)/recoverDuration);
            for(auto field:{&StrikePose::reach,&StrikePose::side,&StrikePose::height,
                            &StrikePose::azimuth,&StrikePose::elevation,&StrikePose::bank,
                            &StrikePose::twist,&StrikePose::lean,&StrikePose::fist,&StrikePose::elbow,
                            &StrikePose::shift,&StrikePose::drive,&StrikePose::plant,&StrikePose::hipYaw,
                            &StrikePose::spread,&StrikePose::bend,&StrikePose::sit,&StrikePose::chin,
                            &StrikePose::headYaw,&StrikePose::brace}){
                a.*field=FMath::Lerp(release.*field,a.*field,f);
            }
        }
        held=a;
    }
    // Align the palm with the forearm in the plane normal to the haft. The wrist
    // can pronate without banking the cutting edge or sliding along the handle.
    void gripAxe(P grip,FQuat blade,double dt,bool cut){
        const P socket=nodes[Axe].rest-nodes[HandR].rest;
        const P pole(-.74,1.31,-.75);
        const double lastRoll=rollAngle;
        auto wrist=[&](){return blade*FQuat(P(1,0,0),rollAngle);};
        auto place=[&](){
            auto hand=wrist();
            limb(UpperR,grip-hand.RotateVector(socket),pole,hand);
        };
        for(int i=0;i<2;i++){
            place();
            P towards=blade.UnrotateVector(nodes[ArmR].at-grip);
            double want=std::clamp(std::atan2(-towards.Y,std::max(.045,towards.Z)),-1.56,1.56);
            rollAngle=cut?want:std::clamp(want,lastRoll-dt*7.2,lastRoll+dt*7.2);
        }
        place();
        fk(Axe);nodes[Axe].rot=blade;
    }
    static FQuat q(double pitch,double yaw=0,double roll=0){return FRotator(pitch,yaw,roll).Quaternion();}
    template<class Factory>
    void load(Factory make){
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*(FPaths::ProjectContentDir()/TEXT("Figures/Valtan.rig"))))return;
        FMemoryReader ar(bytes);
        if(bytes.Num()<8||FMemory::Memcmp(bytes.GetData(),"VLT2",4)!=0)return;
        ar.Seek(4);int32 n;ar<<n;if(n!=Count)return;
        static const char* jointNames[]={"Pelvis","Chest","Head","Brow-1","Brow1","Jaw","Upper-1","Forearm-1","Hand-1",
            "Upper1","Forearm1","Hand1","Mantle","Lames","Harness","Skirt-1","Skirt1","Thigh-1","Shin-1","Foot-1",
            "Thigh1","Shin1","Foot1","Axe","Heel0","Heel1","Heel2","Heel3","Heel4","MantleR","LamesR"};
        static_assert(std::size(jointNames)==Count);
        skin.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/ValtanAlloy.ValtanAlloy")));
        spirit.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/ValtanSpirit.ValtanSpirit")));
        flash.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/ValtanWound.ValtanWound")));
        frost.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/ValtanCounter.ValtanCounter")));
        ember.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Forge/ValtanEmber.ValtanEmber")));
        if(!skin||!spirit||!flash||!frost||!ember)return;
        int triangles=0;
        for(int j=0;j<Count;j++){
            Joint& b=nodes[j];
            char name[17]={};float pivot[3]={};
            ar.Serialize(name,16);ar<<b.parent;ar.Serialize(pivot,12);
            if(ar.IsError()||strcmp(name,jointNames[j])||b.parent>=j||b.parent<(j?0:-1))return;
            b.rest=P(pivot[0],pivot[1],pivot[2]);
            b.part=make();b.part->SetMaterial(1,ember.Get());
            b.part->SetCustomDepthStencilValue(1);
            for(int slot=0;slot<2;slot++){
                int32 verts=0,indices=0;ar<<verts<<indices;
                if(ar.IsError()||verts<0||verts>250000||indices<0||indices>1200000||indices%3||
                    ar.TotalSize()-ar.Tell()<verts*28+indices*4)return;
                if(!verts){if(indices||j==Axe)return;continue;}
                Batch batch;
                TArray<P> rim;
                TArray<FVector2D> xy,zm;
                xy.Reserve(verts);zm.Reserve(verts);
                batch.pts.Reserve(verts);batch.normals.Reserve(verts);batch.cols.Reserve(verts);
                for(int i=0;i<verts;i++){
                    float v[6];uint8 rgb[4];
                    ar.Serialize(v,24);ar.Serialize(rgb,4);
                    batch.pts.Add((P(v[0],v[1],v[2])-b.rest)*100);
                    if(j==Axe && slot==1 && rgb[3]==240)rim.Add(batch.pts.Last());
                    batch.normals.Add(P(v[3],v[4],v[5]));
                    // Rest-space coordinates keep the etched detail fixed to every moving piece.
                    xy.Emplace(v[0],v[1]);zm.Emplace(v[2],rgb[3]/255.);
                    batch.cols.Add(FColor(rgb[0],rgb[1],rgb[2]));
                }
                if(j==Axe && slot==1 && !bindBladeEdge(rim))return;
                batch.idx.SetNumUninitialized(indices);ar.Serialize(batch.idx.GetData(),indices*4);
                for(auto v:batch.idx)if(v<0||v>=verts)return;
                b.part->CreateMeshSection(slot,batch.pts,batch.idx,batch.normals,xy,zm,
                    TArray<FVector2D>(),TArray<FVector2D>(),batch.cols,TArray<FProcMeshTangent>(),false);
                triangles+=indices/3;
            }
        }
        ready=ar.AtEnd()&&!ar.IsError()&&loadSkin();
        UE_LOG(LogTemp,Display,TEXT("VALTAN rig ready=%d bones=%d triangles=%d"),ready?1:0,int(Count),triangles);
    }
    void fk(int id,FQuat rotation=FQuat::Identity,P offset=P::ZeroVector){
        Joint& bone=nodes[id];const auto& parent=nodes[bone.parent];
        bone.at=parent.carry(bone.rest+offset);bone.rot=parent.rot*rotation;
    }
    // Analytic elbow / knee solution. Clamp before solving, so the links never stretch.
    void limb(int id,P goal,P pole,FQuat endRotation){
        fk(id);
        Joint& a=nodes[id];Joint& b=nodes[id+1];Joint& c=nodes[id+2];
        P v1=b.rest-a.rest,v2=c.rest-b.rest,axis=goal-a.at;
        double l=v1.Size(),m=v2.Size(),d=std::clamp(axis.Size(),std::abs(l-m)+.035,l+m-.035);
        axis.Normalize();
        P side=pole-axis*P::DotProduct(axis,pole);
        if(!side.Normalize())side=P::CrossProduct(axis,P(0,1,0)).GetSafeNormal();
        double along=(d*d+l*l-m*m)/(2*d);
        b.at=a.at+axis*along+side*std::sqrt(std::max(0.,l*l-along*along));
        c.at=a.at+axis*d;
        a.rot=FQuat::FindBetweenNormals(v1.GetSafeNormal(),(b.at-a.at).GetSafeNormal());
        b.rot=FQuat::FindBetweenNormals(v2.GetSafeNormal(),(c.at-b.at).GetSafeNormal());
        c.rot=endRotation;
    }
