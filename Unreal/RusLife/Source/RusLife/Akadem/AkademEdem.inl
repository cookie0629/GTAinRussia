// Surveyed plans from OpenStreetMap, © OpenStreetMap contributors, ODbL.
// Local origins and angles refer to AkademDistrict's tangent plane in metres.
// Storey heights and the distribution of windows are visual approximations.
static void MallWall(const FCampusLot& Lot, double Width, int32 Towers)
{
    constexpr uint32 Panel=0xe4ce99, Joint=0xac966e;
    Lot.Box(0,0,10.55,{Width,.32,14.9},Panel,520);
    Lot.Box(0,.08,17.92,{Width+.16,.56,.25},Cream,550);
    // Stone cladding over the continuous band of shops at street level.
    for(int32 I=1; I<11; ++I)
        Lot.Box(0,.17,3.1+1.33*I,{Width,.075,.043},Joint,260);
    const int32 N=FMath::CeilToInt(Width/3.5);
    for (int32 I=0; I<=N; ++I)
        Lot.Box(Width*(double(I)/N-.5),.173,10.55,{.031,.035,14.8},Joint,155);
    Lot.Glazing(0,.1,.12,Width,3.1,1);
    for (int32 I=0; I<Towers; ++I)
    {
        const double U=(I==0 ? -.295 : .225)*Width;
        Lot.Box(U,.38,9.55,{7.9,.81,19.1},Panel,550);
        Lot.Glazing(U,.82,.2,5.75,17.5,6);
        Lot.Box(U,.82,18.12,{6.22,.26,.49},Metal);
    }
}

static void EdemLobby(const FCampusLot& Lot, double Span)
{
    // Recessed blue glazing, angled jambs and the red roofline wordmark.
    Lot.Box(0,-2.04,9,{Span,4,18},0x294666,560,true);
    Lot.Box(0,.08,9.36,{Span,.21,17.85},0x356596,560);
    for(int I=-3;I<=3;++I)
    {
        const double X=I*Span/7;
        Lot.Box(X,.21,10.6,{Span/7-.08,.08,14.25},I%2 ? 0x386d98 : 0x497ba9,450);
        Lot.Box(X+Span/14,.27,10.5,{.074,.11,14.6},Metal,350);
        Lot.Box(X,.26,2.47,{Span/7-.08,.14,1.54},0x294555);
    }
    for(int I=1;I<=4;++I) Lot.Box(0,.268,3.4+3.55*I,{Span,.13,.085},Metal,340);
    for(double S : {-1.,1.})
    {
        Lot.Box((Span/2-.45)*S,.22,10.54,{1.56,.85,14.42},0xe4ce99,540);
        Lot.Box((Span/2-.55)*S,1.69,1.72,{.25,.25,3.44},Stone,240,true);
    }
    for(int I=-2;I<=2; ++I)
    {
        Lot.Box(I*1.5,.28,1.56,{1.47,.12,3.12},0x1a3547);
        Lot.Box(I*1.5+.73,.4,1.57,{.074,.11,3.12},0x93a7b9);
        Lot.Box(I*1.5+.48,.43,1.16,{.042,.16,.88},Cream,130);
    }
    Lot.Box(0,1.26,3.42,{Span+1,2.68,.18},Metal,450);
    Lot.Box(0,2.62,3.43,{Span+1,.11,.14},0xc3d1d0);
    Lot.Box(0,.12,17.96,{Span+.5,.78,.28},Metal,450);
    Lot.Scene.Sign(Lot.At(0,.65),17.65,Lot.Yaw+90,5.3,TEXT("ЭДЕМ"),0xdd202e);
    Lot.Surface(0,3.4,Span+.6,7.3,Stone,.006);
    for(int I=-4; I<=4; ++I)
        if(FMath::Abs(I)>1) Lot.Scene.Add(Lot.At(1.5*I,4.4),.38,{.19,.19,.76},0,Metal,EShape::Post,true,120);
}

static void BuildEdem(FStreet& Scene,TArray<FPlot>& Plots)
{
    // Way 135652449, Кутателадзе 4/4. Both diagonal entrances are mapped.
    const FCampusLot Lot{Scene,{2643.9,284.6},53.2};
    Plots.Add(FPlot{Lot.At(-30,-19),86});
    Plots.Add(FPlot{Lot.At(14,48),85});
    Plots.Add(FPlot{Lot.At(56,-47),36});
    constexpr uint32 Sand=0xe4ce99;
    auto Mass=[&](double A,double B,double C,double D)
    {
        Lot.Box((A+B)/2,(C+D)/2,8.95,{B-A,D-C,17.9},Sand,620,true);
        Lot.Box((A+B)/2,(C+D)/2,17.97,{B-A,D-C,.19},Metal,670);
    };
    Mass(-77.7,39.8,-46.4,-.15);
    Mass(6.95,50.6,-34.9,81.5);
    Mass(27.85,37.9,81.5,94);
    Mass(39.8,45,-40.8,-34.9);
    Mass(-.6,7,-.15,6.5);
    auto Wall=[&](double X,double Y,double Angle,double Width,int32 Towers)
    {
        MallWall({Scene,Lot.At(X,Y),Lot.Yaw+Angle},Width,Towers);
    };
    Wall(-18.95,-46.4,180,117.5,2);
    Wall(50.6,23.3,-90,116.4,2);
    Wall(-42.55,0,0,69.9,1);
    Wall(6.95,48,90,67,1);
    Wall(-77.7,-23.2,90,46.4,0);
    Wall(28.8,81.5,0,43.6,0);
    const FCampusLot Outside{Scene,Lot.At(45.2,-40.65),Lot.Yaw-133.2};
    const FCampusLot Court{Scene,Lot.At(-.25,7.3),Lot.Yaw+44.7};
    EdemLobby(Outside,15.85);
    EdemLobby(Court,20.64);
    // Two paved approaches meet at the corner between the main roads.
    Outside.Surface(0,6.2,21.,13.,Paving,.0035);
    Outside.Surface(0,12.,7.2,13.,Stone,.005);
    for(double S:{-1.,1.})
    {
        Outside.Surface(S*3.2,12.,.2,13.,Paving,.006);
        Outside.Planter(S*7.8,7.7);
        Outside.Bench(S*7.2,5.9);
        for (int I=0; I<3; ++I)
            Scene.Add(Outside.At(S*(2.8+1.7*I),3.6),.44,FVector(.88),0,0xb21c2b,EShape::Round,false,140);
    }
    Outside.Box(0,2.81,3.56,{11.8,.29,.76},0x243750,295);
    Scene.Sign(Outside.At(0,3.02),3.59,Outside.Yaw+90,.94,TEXT("ТОРГОВЫЙ ЦЕНТР"));
    const FCampusLot East{Scene,Lot.At(50.6,23.3),Lot.Yaw-90};
    East.Box(0,.43,10.23,{19.,.55,3.43},0x243750,375);
    East.Box(0,.75,8.55,{19.,.13,.24},0xb21c2b,375);
    Scene.Sign(East.At(0,.76),10.31,East.Yaw+90,2.9,TEXT("КИНОТЕАТР"));
    East.Surface(0,3.4,113.,7.1,Paving,.003);
    for(double X:{-36.,-14.,18.,38.})
    {
        East.Planter(X,4.2);
        East.Bench(X-1.,2.44);
    }

    // Mechanical plant, raised roof screens and recessed tenant panels.
    for(double X:{-54.,-33.,-12.,12.})
    {
        Lot.Box(X,-25,19.1,{9.6,8,2.2},0x9b9789,520);
        for(int I=-3;I<=3;++I) Lot.Box(X+I*1.22,-29.2,19.1,{.64,.29,1.9},Metal);
    }
    for (double S:{-1.,1.})
    {
        const FCampusLot Face= S>0 ? FCampusLot{Scene,Lot.At(-42,0),Lot.Yaw} :
            FCampusLot{Scene,Lot.At(-20,-46.4),Lot.Yaw+180};
        Face.Box(1,.43,18.75,{28,.51,1.48},0x364945,410);
        for (int I=0;I<3;++I)
        {
            const double X=-9+I*10.;
            Face.Box(X,.32,8.1,{9.63,.36,1.43},I==1 ? 0x8b2730 : 0x263e5b,265);
            Scene.Sign(Face.At(X,.55),8.08,Face.Yaw+90,1.49,I==0 ? TEXT("МАРКЕТ") : I==1 ? TEXT("КАФЕ") : TEXT("КНИГИ"));
        }
        Scene.Sign(Face.At(1,.6),12.4,Face.Yaw+90,2.72,TEXT("КИНОТЕАТР"),0x98273e);
    }
    // Parking court inside the L. Keep the real entrance aisle clear.
    Lot.Surface(-46,52,84,76,Asphalt,.003);
    for(double Row:{22.,43.,64.,82.})
    {
        for(int I=0;I<=18;++I)
        {
            const double X=-78+I*3.28;
            Lot.Surface(X,Row,.095,5.9,Paint,.013);
            Lot.Surface(X+1.6,Row+2.9,3.22,.09,Paint,.013);
            if (I%5==2 || I==8)
                ParkedCar(Scene,Lot.At(X+1.65,Row),Lot.Yaw+90,I==8?0xa9b5bd:0x63373a,I%2!=0);
        }
    }
    for (int I=0; I<5; ++I)
    {
        const double X=-11.-I*2.1;
        Court.Scene.Add(Court.At(X,4.5),.49,{1.11,1.11,.98},0,0x9a1a28,EShape::Round,false,135);
    }
    for (double X:{-41.,-14.,21.})
    {
        Lot.Surface(X,-51,20,7.1,Paving,.003);
        for(int I=-3;I<=3;++I) Lot.Surface(X+I*2.8,-51,.11,5.5,Paint,.012);
        ParkedCar(Scene,Lot.At(X+1.4,-51),Lot.Yaw+90,0x405167,false);
    }
}

// Five-storey residence halls on Пирогова. The older staggered blocks
// use a projecting stairwell. Nos. 9 and 10 have straight tiled facades.
static void HallWindows(const FCampusLot& Face, double Span, int32 Bays, uint32 Wall, double Door=100.)
{
    Face.Box(0,.02,.41,{Span,.24,.82},0x85898b,280);
    Face.Box(0,.1,15.95,{Span+.32,.39,.19},Cream,380);
    for(int32 Floor=0; Floor<5; ++Floor)
    {
        const double Z=2.34+3.04*Floor;
        Face.Box(0,.032,Z-1.34,{Span,.09,.052},0x998f80,170);
        for (int32 I=0; I<Bays; ++I)
        {
            const double X=Span*((I+.5)/Bays-.5);
            if (!Floor && FMath::Abs(X-Door)<4.1) continue;
            const double W=I%5==2 ? 2.4 : 1.72;
            Face.Box(X,.044,Z,{W+.25,.12,1.87},0x726e65,310);
            Face.Box(X,.116,Z,{W+.12,.044,1.75},0xe4e3db,300);
            Face.Box(X,.162,Z,{W,.06,1.59},(Floor*3+I)%7==0 ? 0x91a5aa : 0x435966,310);
            Face.Box(X-.19,.23,Z,{.076,.094,1.67},Paint,160);
            Face.Box(X,.18,Z-.9,{W+.34,.35,.089},Cream,160);
            if((I+3*Floor)%6==1)
                Face.Box(X+.5,.2,Z,{.39,.04,1.56},0xb9b6a0,130);
        }
    }
    for (int I=1; I<Bays; I+=2)
        Face.Box(Span*(double(I)/Bays-.5),.041,8.4,{.052,.054,14.98},Wall,160);
}

static void HallEntry(const FCampusLot& Entry,int Number,const TCHAR* Address)
{
    const uint32 Trim=Number<9 ? 0xe3e5db : 0x664732;
    Entry.Glazing(0,.18,.25,5.8,3.08,1);
    for(double S:{-1.,1.})
    {
        Entry.Box(S*2.96,1.63,1.78,{.28,.3,3.56},Trim,185,true);
        Entry.Box(S*.67,.52,1.53,{1.3,.13,2.48},Cream,175);
        Entry.Box(S*.67,.6,1.63,{1.12,.06,1.85},0x2b3b44,155);
        Entry.Box(S*.22,.69,1.61,{.05,.09,.61},Metal,85);
        for(int I=0;I<4;++I)
            Entry.Box(S*2.21,1.64+I*.64,.73,{.052,.055,1.25},Metal,92);
        Entry.Box(S*2.21,2.6,1.33,{.074,2.15,.07},Metal,107);
    }
    Entry.Box(0,1.49,3.67,{7.31,3.62,.5},Trim,290);
    Entry.Box(0,3.26,3.9,{7.29,.18,.085},Metal);
    Entry.Box(0,3.34,3.59,{6.47,.15,.67},0x244674,250);
    const FString Sign=FString::Printf(TEXT("ОБЩЕЖИТИЕ  № %d"),Number);
    Entry.Scene.Sign(Entry.At(0,3.45),3.59,Entry.Yaw+90,.88,*Sign);
    Entry.Box(3.77,.26,2.7,{1.42,.13,.87},0x1c4271,140);
    Entry.Scene.Sign(Entry.At(3.77,.36),2.7,Entry.Yaw+90,.82,Address);
    for(int I=0;I<3;++I)
        Entry.Box(0,1.1+I*.35,.055*(3-I),{4.37,2.25+I*.7,.11*(3-I)},Stone,190,true);
    Entry.Surface(0,4.95,5.53,6.35,Stone,.005);
}

static void BuildDorms(FStreet& Scene, TArray<FPlot>& Plots)
{
    struct FHall {int Number; FVector2D Centre; uint32 Wall; const TCHAR* Address;};
    const FHall Halls[]={
        {4,{1136.1,-526.},0xe5d4ad,TEXT("8")},
        {5,{1230.6,-526.6},0xe5cab6,TEXT("14")},
        {6,{1325.2,-525.3},0xaacb87,TEXT("16")},
        {9,{1292.9,-464.5},0xe3ded2,TEXT("18А")},
        {10,{1228.4,-442.5},0xe3ded2,TEXT("10")}};
    for(const auto& Hall:Halls)
    {
        const bool Split=Hall.Number<9;
        const FCampusLot Lot{Scene,Hall.Centre,Split ? 34.1 : -18.4};
        Plots.Add(FPlot{Hall.Centre,Split ? 57. : 42.});
        auto Wing=[&](double X,double Y,double W,double D,double Door,bool LeftEnd,bool RightEnd)
        {
            Lot.Box(X,Y,8.01,{W,D,16.02},Hall.Wall,410,true);
            for(double S:{-1.,1.})
            {
                const double Angle=Lot.Yaw+(S<0 ? 180. : 0.);
                const FCampusLot Face{Scene,Lot.At(X,Y+S*D*.5),Angle};
                HallWindows(Face,W,Split ? 11 : 15,0xb8ac99,S<0 ? Door : 100.);
                Lot.Scene.Add(Lot.At(X,Y+S*(D*.25+.14)),16.8,{W+.75,D*.52+.42,.19},Lot.Yaw,
                    Split ? 0x506961 : 0x57646c,EShape::Box,false,418,S*11.7);
                if ((S>0 && RightEnd) || (S<0 && LeftEnd))
                    HallWindows({Scene,Lot.At(X+S*W*.5,Y),Lot.Yaw-S*90},D,4,0xb4a898);
            }
            Lot.Box(X,Y,17.59,{W+.88,.28,.19},Metal,365);
            for(double S:{-1.,1.})
            {
                Lot.Box(X+S*(W*.5-.21),Y-D/2-.17,8,{.15,.16,15.94},0x526359);
                Lot.Box(X+S*(W*.31),Y+.77,17.6,{1.7,1.3,1.73},Stone,370);
            }
        };
        if (Split)
        {
            Wing(-20.2,3.7,40.4,14.8,Hall.Number==5 ? 5.3 : 100.,true,false);
            Wing(20.15,-3.7,40.3,14.8,100.,false,true);
            Lot.Box(-4.53,-12.85,8.02,{14.3,18.3,16.04},Hall.Wall,400,true);
            Lot.Box(-4.53,-12.85,16.21,{14.71,18.67,.38},0x485c57,370);
            const FCampusLot Stair{Scene,Lot.At(-4.53,-22.),Lot.Yaw+180};
            HallWindows(Stair,14.3,4,Stone);
            Stair.Glazing(-2.,.33,1.47,3.13,13.88,5);
            Stair.Box(2.46,.44,10.4,{3.88,.32,3.46},0x344e56,250);
            Scene.Sign(Stair.At(2.46,.65),10.4,Stair.Yaw+90,3.78,*FString::FromInt(Hall.Number));
            const FCampusLot Front{Scene,Lot.At(-11.69,-12.85),Lot.Yaw+90};
            HallWindows(Front,18.3,5,0xb8ac99,3.85);
            const FCampusLot Entry=Hall.Number==5 ? FCampusLot{Scene,Lot.At(-25.5,-3.7),Lot.Yaw+180}
                : FCampusLot{Scene,Lot.At(-11.7,-9.),Lot.Yaw+90};
            HallEntry(Entry,Hall.Number,Hall.Address);
            Lot.Surface(-27,-9,26,3,Stone,.003);
            Lot.Surface(-27,-18,3,19,Stone,.003);
            if (!NearRoad(Lot.At(-32,-13),4.)) Lot.Bench(-32,-13);
            if (!NearRoad(Lot.At(-21,-13),4.)) Lot.Planter(-21,-13);
        }
        else
        {
            Wing(0,0,54.,14.,-2.,true,true);
            HallEntry({Scene,Lot.At(2,-7),Lot.Yaw+180},Hall.Number,Hall.Address);
        }
        // Retain a few birches and seats in the gaps without obstructing roads.
        for(double S:{-1.,1.})
        {
            const double X=S*(Split?21.:15.);
            if(!NearRoad(Lot.At(X,17),3.5)) Lot.Bench(X,17);
            for(int I=0; I<3;++I)
            {
                const auto P=Lot.At(X+I*4.,19.5+I*2.3);
                if (NearRoad(P,4.)) continue;
                Scene.Add(P,4.65,{.25,.25,9.3},0,0xdedace,EShape::Post,true,215);
                Scene.Add(P,9.45,{4.49,4.9,9.55},0,I==1?Ochre:Linden,EShape::Round,false,310);
            }
        }
    }
}
