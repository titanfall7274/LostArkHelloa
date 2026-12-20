    // Tangent-aligned dressed stones. Each prism has chipped corners, a separate
    // bevel, and a darker foot so wall courses remain legible in the oblique view.
    void block(P center,double a,double depth,double wide,double high,Ink tint,double cut=.11,double lean=0){
        P u=radial(depth*.5,a),v=radial(wide*.5,a+Pi*.5);
        const P corner[]={u+v*(1-cut),u*(1-cut)+v,-u*(1-cut)+v,-u+v*(1-cut),-u-v*(1-cut),-u*(1-cut)-v,u*(1-cut)-v,u-v*(1-cut)};
        double lip=std::min(.062,high*.22);
        P foot=center-up(high*.5),head=center+up(high*.5)+u*lean;
        for(int n=0;n<8;n++){
            P p=corner[n],q=corner[(n+1)%8];
            stone.face(foot+p,head+p-up(lip),head+q-up(lip),foot+q,tint);
            stone.face(head+p-up(lip),head+p*.927,head+q*.927,head+q-up(lip),tint);
            stone.tri(head,head+q*.927,head+p*.927,tint);
        }
    }
    void chain(P start,P end,double sag,double weight){
        P axis=end-start,side=(axis^up(1)).GetSafeNormal();
        int count=FMath::Clamp(FMath::RoundToInt(axis.Size()/(.67*weight)),3,36);
        auto at=[&](double t){return start+axis*t-up(sag*4*t*(1-t));};
        for(int i=0;i<count;i++){
            P cross=(i%2?up(1):side)*(.208*weight);
            auto link=[&](double t){return at((i+.5+.738*std::sin(t))/count)+cross*std::cos(t);};
            for(int j=0;j<10;j++)stone.line(link(j*Pi/5),link((j+1)*Pi/5),.087*weight,i%3?0x38404a:0x525a61,5);
        }
    }
    void citadel(double radius){
        FRandomStream random(3721);
        constexpr int n=12;
        for(int i=0;i<n;i++){
            double a=(i+.5)*2*Pi/n;
            double far=Arena::outer+3.7+1.43*std::sin(3*a);
            double height=std::sin(a)<-.24?-1.1:3.5+std::sin(i*3.81)*1.85;
            P spire=radial(far,a);
            // Suspended bastions stay in place when the playable stone falls away.
            stone.tube(spire-up(21),spire+up(height),1.69,1.07,0x24202c,8);
            for(int k=0;k<3;k++){
                double top=height-2.28*k;
                block(spire+up(top),a,2.32,2.28,.48,0x353340,.32);
                block(spire+up(top-.27),a,2.69,2.64,.13,0x655963,.25);
            }
            for(int j=-1;j<=1;j++){
                P v=spire-radial(1.,a)+radial(.58*j,a+Pi*.5);
                block(v+up(height-5.2),a,.35,.28,11.2,0x3e3845);
                P slit=v-radial(.182,a);
                light.line(slit-up(12),slit+up(height-.45),j?.034:.078,0x883949,4);
                wisp(slit-up(1),2.68,6.65,0xa93a4c);
                stone.tube(v+up(height+.19),v+up(height+(j?1.35:3.31)),j?.27:.53,0,0x312835,6);
            }
            P anchor=radial(radius-.04,a,-.48);
            chain(anchor,spire-up(1.32),1.24,1.26);
            if(i%2==0)chain(spire-up(2.53),radial(27,a+.52,-3.4),3.6,.84);
            for(int j=0;j<18;j++){
                double d=random.FRandRange(radius+2.7,34.8),h=random.FRandRange(-15.,-2.);
                double t=a+random.FRandRange(-.26,.26),size=random.FRandRange(.12,1.38);
                P p=radial(d,t,h);
                stone.tube(p-up(size*1.96),p+radial(size*.33,t,size*.2),size*.51,size,0x364049,5);
                stone.tube(p+radial(size*.33,t,size*.2),p+radial(size*.55,t,size*.77),size,size*.61,0x475164,5);
            }
        }
        // Recessed concentric wall, projecting buttresses and pitch-black niches.
        if(radius<=Arena::inner)return;
        const bool broken=radius<Arena::outer;
        const int blocks=broken?48:60;
        for(int i=0;i<blocks;i++){
            double a=i*2*Pi/blocks;
            if(broken && std::cos(a)<-.21)continue;
            double h=std::sin(a)<-.27?.07:(broken?.78:2.12);
            double d=radius+.75;
            int tiers=h>1?5:3;
            for(int k=0;k<tiers;k++){
                double turn=a+(k%2)*.024;
                block(radial(d,turn,h-k*.49-.34),turn,1.43,1.87,.47,(i+k)%3?0x3b4146:0x43474b,.087);
            }
            for(double z:{h,h-.21,h-1.62})
                block(radial(d,a,z),a,1.69,1.91,.151,0x555660,.07);
            if(i%2!=0||std::sin(a)<-.27)continue;
            double top=h+(i%4?.28:1.31);
            block(radial(d-.07,a,top*.5-1.08),a,1.61,.76,top+2.21,0x272a31,.21);
            for(int j:{-1,1}){
                P side=radial(.35*j,a+Pi*.5);
                block(radial(d-.87,a,top*.5-.41)+side,a,.32,.19,top+.78,0x596065);
            }
            for(double z:{top,top-.29,.45})
                block(radial(d-.06,a,z),a,1.96,1.24,.21,0x45474f,.14);
            stone.tube(radial(d,a,top+.08),radial(d-.32,a,top+1.28),.49,0,0x333740,5);
            if(i%4==0)chain(radial(d,a,top-.02),radial(d,a+Pi/6,top-.52),1.21,.6);
        }
    }
    void floor(double radius){
        FRandomStream rng(917);
        auto rand=[&](double a,double b){return rng.FRandRange(a,b);};
        // Four transparent layers, using the platform radius and two opacities per layer.
        auto mist=[&](double h,double inner,double outer){
            auto rgb=FLinearColor(radius/20.,inner,outer).ToFColorSRGB();
            Ink encoded=(uint32(rgb.R)<<16)|(uint32(rgb.G)<<8)|uint32(rgb.B);
            veil.face(P(-42,-42,h),P(42,-42,h),P(42,42,h),P(-42,42,h),encoded);
        };
        mist(-7.1,.79,1.);mist(-3.02,.53,.86);mist(.39,.275,.59);mist(1.74,.113,.34);
        light.tube(up(-19),up(-18),125,125,0x101d22,60);
        citadel(radius);
        stone.tube(up(-2.5),up(-.27),radius-.45,radius,Dark,96);
        for(int i=0;i<96;i++){
            auto point=[&](double r,int k,double z){return radial(r,Pi*(i+k)/48,z);};
            double h=rand(-3.5,-1.2);
            stone.face(point(radius,0,0),point(radius,1,0),point(radius-.16,1,h),point(radius-.16,0,h),i%2?Iron:Steel);
            light.line(point(radius,0,-.29),point(radius,1,-.29),.038,0x214345);
        }
        // Every fracture belongs to the masonry. Shared seams stay in place
        // through both collapses, with the light source below the broken lip.
        Ink shades[]={0x797b7b,0x818485,0x767878,0x74777a,0x757e82,0x646a70,0x737c7a};
        rift.tube(up(-.25),up(-.159),radius-.045,radius-.045,0x09202a,144);
        constexpr double hub=5.31;
        // A single carved medallion. Split into annuli to keep UVs radial.
        for(int ring=0;ring<12;ring++){
            double r0=hub*ring/12.,r1=hub*(ring+1)/12.;
            paving.arc(up(.006),r1,r1-r0,0x727b80,0,2*Pi,160);
        }
        for(double r:{2.52,3.74,5.17,5.28}){
            stone.arc(up(.012),r,.025,0x918772,0,2*Pi,160);
            stone.arc(up(.013),r-.027,.021,0x252934,0,2*Pi,160);
        }
        // Angular variation on both ends of each wedge makes an uneven
        // running bond. Angular samples are shared by the adjacent voussoirs.
        constexpr double boundaries[]={hub,7.73,Arena::inner,Arena::middle,Arena::outer};
        constexpr int count[]={19,23,27,33};
        for(int row=0;row<4;row++){
            double inner=boundaries[row],outer=boundaries[row+1];
            if(outer>radius+.001)break;
            int n=count[row];
            auto seam=[&](int i,double t){
                // The closing seam is 2*pi, not zero, while interpolating.
                double a=2.*Pi*i/n;
                double offset=.17*std::sin(a*7+row*4.1)+.081*std::sin(a*5+row);
                return a+row*.451+(offset+(t-.5)*.223*std::sin(a*9+.3+row))*2.*Pi/n;
            };
            auto joint=[](double r,double a){
                if(r<=5.32||r>9.)return r;
                return r+.147*std::sin(8*a+1.3)+.11*std::sin(13*a+.21);
            };
            for(int i=0;i<n;i++){
                FRandomStream shape(10790+row*4521+i*96);
                auto noise=[&](double a,double b){return shape.FRandRange(a,b);};
                auto at=[&](double u,double v){
                    double a=seam(i,v)*(1.-u)+seam(i+1,v)*u;
                    checkSlow(seam(i+1,v)>seam(i,v) && seam(i+1,v)-seam(i,v)<Pi*.25);
                    return radial(joint(inner,a)*(1.-v)+joint(outer,a)*v,a);
                };
                P mid=at(.5,.5);
                double height=noise(-.031,.008),slope=noise(.003,.014);
                P tilt=radial(slope,noise(-Pi,Pi));
                double gap=noise(.014,.042)+(i%7==2?.046:0.);
                Ink col=shades[shape.RandRange(0,6)];
                TArray<P,TInlineAllocator<40>> rim;
                for(int side=0;side<4;side++){
                    int steps=side%2?8:6;
                    double start=noise(.02,.114),end=1.-noise(.017,.113);
                    for(int j=0;j<=steps;j++){
                        double t=start+(end-start)*j/steps;
                        double u=side==0?0.:side==1?t:side==2?1.:1.-t;
                        double v=side==0?t:side==1?1.:side==2?1.-t:0.;
                        P p=at(u,v);
                        double notch=shape.FRand()<.094?noise(.043,.132):0.;
                        p+=(mid-p).GetSafeNormal2D()*(gap+notch+noise(.0,.026));
                        p.Z=height+((p-mid)|tilt)+noise(-.012,.005)-notch*.25;
                        rim.Add(p);
                    }
                }
                mid.Z=height+.009;
                auto shoulder=[&](P p){return p+(mid-p)*.067;};
                for(int j=0;j<rim.Num();j++){
                    P p=rim[j],q=rim[(j+1)%rim.Num()];
                    P l=shoulder(p),m=shoulder(q);
                    P b=p-up(.061),c=q-up(.061);
                    paving.tri(l,m,mid,col);
                    paving.face(l,b,c,m,col);
                    stone.face(b,p-up(.31),q-up(.31),c,0x26343b);
                    if(shape.FRand()<.105){
                        for(int k=0;k<4;k++){
                            double size=noise(.019,.091);
                            P chip=(l+m)*.5+radial(noise(.014,.225),noise(0.,Pi*2));
                            if(chip.Size2D()+size<radius)
                                stone.gem(chip,size,size*.43,k%2?0x58646b:0x465057,5);
                        }
                    }
                }
            }
        }
        // Rubble clusters follow the current broken edge after each collapse.
        for(int j=0;j<32;j++){
            double a=rand(0,Pi*2),d=radius-rand(.04,1.43),size=rand(.09,.38);
            for(int k=0;k<10;k++){
                double span=size*rand(.44,1.23)/(1.+.32*k);
                P chip=radial(d,a)+radial(rand(.03,.8),rand(0,Pi*2));
                if(chip.Size()+span>=radius)continue;
                // Stay under the telegraph plane at 8 cm, even on the tallest fragments.
                double height=std::min(.137,span*.94);
                block(chip,a+rand(-.87,.87),span*1.9,span*1.22,height,
                      shades[(j+k)%7],rand(.26,.76),rand(-.34,.34));
            }
        }
        for(int j=0;j<137;j++){
            double d=rand(radius-.17,radius+.63),a=rand(0,Pi*2),h=rand(.104,.4);
            P center=radial(d,a,-.268);
            stone.tube(center-up(h*2.7),center+radial(.18,a,h*1.23),h*1.75,h*.82,shades[j%7],5);
            if(j%4==0)stone.tube(center+up(.17),center+radial(h*1.43,a+.35,h*1.73),h,h*.48,0x455667,5);
        }
        // Detached wall blocks hang by the remaining chains after each break.
        if(radius<Arena::outer)for(int j=0;j<48;j++){
            double a=Pi*j/24;
            if(radius>Arena::inner && std::cos(a)>-.24)continue;
            P b=radial(radius+.16,a,-2.58+rand(-.43,.23));
            block(b,a+rand(-.04,.04),1.12,.139*radius,4.3,0x404954,.17,rand(-.42,.24));
            P in=radial(radius+.17,a,-.47);
            rift.face(in-radial(.012,a+Pi*.5),in+radial(.032,a+Pi*.5),in+up(-4.2)+radial(.024,a+Pi*.5),in+up(-4.2),Ice);
        }

    }
    void obelisk(V pos,double t){
        P p=w(pos);
        auto tier=[&](double z,double h,double x,double y,Ink col){stone.tube(p+up(z),p+up(z+h),x,y,col,6);};
        tier(0,.19,1.08,.96,Iron);tier(.19,.12,.96,.94,Steel);
        tier(.31,.35,.94,.64,Steel);tier(.66,2.33,.61,.45,Dark);
        for(int i=0;i<6;i++){
            P d=radial(1,i*Pi/3);
            stone.tube(p+d*.57+up(.46),p+d*.41+up(3.1),.22,.13,0x6b635e,5);
            light.tube(p+d*.61+up(.9),p+d*.45+up(2.68),.19,0,0x3cc3ba,5);
        }
        tier(2.69,.26,.51,.82,0x676c6b);tier(2.95,.24,.82,.64,Iron);
        light.gem(p+up(3.65+std::sin(t*2)*.12),.28,.64,0x4fc9b6,9);
        for(int j=0;j<8;j++){
            double a=j*Pi/4;
            P v=radial(.61,a);
            stone.tube(p+v+up(3.1),p+v*.82+up(3.53),.136,.082,0x676c6b);
            stone.tube(p+v*.82+up(3.53),p+v*.69+up(4.08),.082,0,Steel);
            light.line(p+v+up(3.18),p+v*.85+up(3.36),.035,0x3cc3ba);
        }
        for(double z:{.72,1.02,2.29,2.67})stone.line(p+up(z),p+up(z+.087),.758-z*.048,0x676c6b,12);
        light.arc(p+up(.055),1.25,.05,0x3fc6b4,t,4.9,44);
    }
