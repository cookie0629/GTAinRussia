// © OpenStreetMap contributors, ODbL 1.0, https://www.openstreetmap.org/copyright
// Fit to local footprint axes, with heights, finishes and planting estimated.
// X follows each street, Y points from the entrance towards the carriageway.
static void BuildScienceHouse(const FCampusLot& Lot, TArray<FPlot>& Plots)
{
    // Морской проспект, 23. Origin is entrance node 1041280250, not the bus stop.
    // Main hall 48666159 v16, elevated foyer 89831063 v4, east wing 89831064 v6.
    constexpr uint32 Tile=0xede9e0, Bronze=0x686054;
    Plots.Add(FPlot{Lot.At(0,-23),47});
    Plots.Add(FPlot{Lot.At(0,26),36});
    Plots.Add(FPlot{Lot.At(-54,-4),45});
    Plots.Add(FPlot{Lot.At(-100,-30),51});
    Plots.Add(FPlot{Lot.At(-97,28),32});
    Lot.Box(.3,-29.4,5.8,{50.1,52.,11.6},Tile,520,true);
    Lot.Box(-6.68,-1.7,5.8,{36.16,3.4,11.6},Tile,520,true);
    Lot.Box(.3,-29.4,11.68,{50.5,52.4,.2},Metal,520);
    Lot.Box(7.,-26.,13.46,{27.,33.,3.68},Tile,520);
    Lot.Box(7.,-26.,15.34,{27.4,33.4,.16},Metal,520);
    for(int I=-4; I<=4; ++I)
        Lot.Box(7.+I*2.85,-9.47,14.64,{.97,.12,.17},Bronze);
    // The upper gallery overhangs the broad stairs. Tall mullions span both
    // window tiers above a band of framed notices on the parapet.
    Lot.Box(12.92,3.05,7.91,{43.5,6.26,7.18},Tile,520);
    Lot.Box(32.18,-2.85,7.91,{5.,5.8,7.18},Tile,460);
    Lot.Box(12.92,3.03,11.63,{44.,7.1,.32},Metal,520);
    Lot.Glazing(12.92,6.26,6.01,42.96,5.35,1);
    for(int I=-8; I<=8; ++I)
        Lot.Box(12.92+I*2.64,6.48,8.86,{.083,.21,5.17},Stone,310);
    for(int I=-3; I<=3; ++I)
        Lot.Box(12.92,6.21,4.89+I*.129,{43.31,.087,.022},Bronze);
    const TCHAR* Events[]={TEXT("НАУКА"),TEXT("ДОМ УЧЁНЫХ"),TEXT("ВЫСТАВКИ"),TEXT("КОНЦЕРТЫ")};
    for(int I=0; I<4; ++I)
    {
        const double X=12.92+(I-1.5)*10.58;
        Lot.Box(X,6.41,5.71,{10.46,.26,1.03},Tile,345);
        Lot.Box(X,6.555,5.71,{10.28,.06,.89},I==1?0x244674:0x80372a,345);
        Lot.Scene.Sign(Lot.At(X,6.61),5.7,Lot.Yaw+90,1.08,Events[I]);
    }
    Lot.Glazing(0,.09,.76,15.4,3.4,1);
    Lot.Glazing(-16.7,.08,.74,14.,3.49,1);
    Lot.Glazing(18.5,-3.32,.72,13.5,3.49,1);
    for (int I=-2; I<=2; ++I)
    {
        const double X=I*2.46;
        Lot.Box(X,.31,2.05,{2.4,.13,2.55},0x273d3f);
        Lot.Box(X,.415,2.03,{.084,.09,2.52},Stone);
        for(double S:{-1.,1.})
            Lot.Box(X+S*.18,.51,1.95,{.05,.15,.79},Cream,110);
    }
    Lot.Box(-8.3,4.28,2.54,{1.05,.14,.8},0x244674);
    Lot.Scene.Sign(Lot.At(-8.3,4.4),2.54,Lot.Yaw+90,.96,TEXT("23"));
    for (double X:{-8.3,8.3,22.5,33.68})
        Lot.Box(X,3.8,2.16,{.73,.85,4.32},Bronze,310,true);
    for(int I=0; I<5; ++I)
    {
        const double H=.15*(5-I), D=6.3+I*.44;
        Lot.Box(0,D*.5,H*.5,{21.,D,H},Stone,270,true);
        Lot.Box(0,D-.06,H,{21.,.12,.02},Cream,170);
    }
    // The narrow exhibition corridor connects the main hall to the
    // second entrance on Морской. The return wing runs into the site.
    Lot.Box(-57.46,-17.39,4.14,{65.6,14.04,8.28},Tile,465,true);
    Lot.Glazing(-57.15,-10.28,.66,62.,7.03,2);
    Lot.Box(-57.44,-17.37,8.36,{66.,14.54,.22},Metal,465);
    Lot.Box(-99.14,-29.1,4.2,{19.6,81.6,8.4},Tile,465,true);
    Lot.Box(-99.14,-29.1,8.49,{20.,82.,.25},Metal,465);
    Lot.Box(-118.,-23.,4.15,{18.2,14.28,8.3},Tile,465,true);
    Lot.Box(-111.8,-46.7,4.15,{5.75,12.,8.3},Tile,460,true);
    Lot.Lobby(-99.25,11.84,0.,11.,TEXT("МАЛЫЙ ЗАЛ"));
    Lot.Glazing(-99.2,11.8,4.64,18.,3.3,1);
    for (double S:{-1.,1.})
    {
        const FCampusLot End{Lot.Scene,Lot.At(.3+S*25.1,-29.3),Lot.Yaw-S*90.};
        for(int I=-4; I<=4; ++I)
            End.Glazing(I*5.4,0.,1.2,3.4,8.24,2);
    }
    Lot.Surface(0.,24.,55.,47.,Paving,.003);
    Lot.Surface(-99.,28.,24.,38.,Paving,.003);
    Lot.Surface(-59.,-7.,75.,6.,Stone,.003);
    Lot.Surface(-55.,18.,4.,53.,Stone,.003);
    Lot.Surface(-58.,26.,73.,4.,Stone,.0035);
    for(int I=0; I<11; ++I)
        Lot.Surface(0,9.+I*3.55,54.,.08,Stone,.005);
    for(int I=-6; I<=6; ++I)
        Lot.Surface(I*3.54,27.,.08,38.,Stone,.005);
    for (double S:{-1.,1.})
    {
        Lot.Bench(S*14.,14.);
        Lot.Bench(S*14.,31.);
        Lot.Planter(S*14.,17.);
        Lot.Planter(S*14.,34.);
        Lot.Box(S*12.,41.,.125,{13.4,2.56,.25},Stone,170,true);
        Lot.Box(S*12.,41.,.25,{13.1,2.26,.1},0x384324,170);
        for(int I=-9; I<=9; ++I)
        {
            const double X=S*12.+I*.66;
            const double Height=.39+.04*(I%3);
            Lot.Scene.Add(Lot.At(X,41.),Height,{1.02,1.56,.57},Lot.Yaw+I%3*6.,
                I%3?0x48592c:0x354327,EShape::Round,false,135);
            for(double Row:{-1.,1.})
                Lot.Scene.Add(Lot.At(X+.15*Row,41.+.43*Row),Height+.21,{.38,.32,.18},I*39.,
                    I%4?0xaa3632:Cream,EShape::Round,false,80);
        }
    }
    FRandomStream Grove(48666159);
    for(double X:{-77.,-68.,-45.,-34.,36.})
        for(double Y:{9.,17.,35.})
            Tree(Lot.Scene,Grove,Lot.At(X+Grove.FRandRange(-1.,1.),Y),true);
    for(double Y:{-5.,-13.,-21.,-29.})
        Tree(Lot.Scene,Grove,Lot.At(39.+Grove.FRandRange(-2.,2.),Y),true);
}

// Ильича, 6. The two long glazed storefronts face the street, but the
// mapped principal doors are on the side walls facing pedestrian squares.
static void BuildShoppingCentre(const FCampusLot& Lot,TArray<FPlot>& Plots)
{
    // 72016474 v11, 72016473 v15, 44691769 v11, round cafe 72016475 v11.
    constexpr uint32 Zinc=0x939fa1, Stonework=0xc4b8a1;
    for(double X:{-64.,0.,65.,97.})
        Plots.Add(FPlot{Lot.At(X,12.),50});
    Lot.Box(0.,0.,4.56,{79.4,50.1,9.12},Zinc,510,true);
    Lot.Box(0.,0.,9.22,{80.,50.8,.24},Metal,510);
    Lot.Box(0.,0.,9.34,{79.4,50.1,.12},Paving,510);
    Lot.Glazing(0.,25.2,.22,78.96,3.58,1);
    Lot.Box(0.,26.58,3.98,{80.1,3.74,.34},Stonework,420);
    Lot.Box(0.,28.5,3.98,{80.,.12,.3},Metal,420);
    for(int I=-22; I<=22; ++I)
    {
        const double X=I*1.76;
        Lot.Box(X,25.17,6.58,{1.72,.22,4.94},I%4==0?0x839398:Zinc,365);
        Lot.Box(X+.85,25.29,6.58,{.052,.095,4.94},Metal,190);
        if(I%4==0) Lot.Box(X,26.46,3.65,{.13,3.1,.31},Metal);
    }
    Lot.Scene.Sign(Lot.At(0.,25.55),7.06,Lot.Yaw+90,3.7,TEXT("ТОРГОВЫЙ ЦЕНТР"),0x882533);
    Lot.Box(0.,25.36,5.58,{31.,.24,.11},0x882533,390);
    for(int I=-5; I<=5; ++I)
    {
        Lot.Box(I*6.7,-19.,10.03,{1.49,1.49,1.39},Metal,375);
        Lot.Box(I*6.7,-19.,10.78,{1.78,1.78,.16},Zinc,375);
    }
    for(double S:{-1.,1.})
    {
        const FCampusLot End{Lot.Scene,Lot.At(S*39.71,0.),Lot.Yaw-S*90.};
        End.Glazing(-S*9.64,.13,.28,30.,3.45,1);
        End.Lobby(-S*(S>0?13.62:11.88),.47,0.,8.14,TEXT("ВХОД"));
        for(int I=-6; I<=6; ++I)
            End.Box(I*2.3-S*9.75,.18,6.63,{2.26,.31,4.92},I%2?Zinc:0x839398,395);
    }
    Lot.Box(-55.8,-14.92,4.17,{32.2,19.94,8.34},Stonework,460,true);
    Lot.Box(75.57,-15.3,4.17,{71.74,19.5,8.34},Stonework,460,true);
    Lot.Box(98.95,9.01,4.17,{25.,29.12,8.34},Stonework,460,true);
    Lot.Glazing(98.95,23.63,.25,24.4,7.5,2);
    Lot.Glazing(-54.,-4.91,.14,27.,7.64,2);
    Lot.Glazing(63.,-5.46,.14,46.,7.64,2);
    Lot.Lobby(63.89,-5.28,.0,9.3,TEXT("МАГАЗИНЫ"));
    Lot.Lobby(-54.,-4.65,.0,9.3,TEXT("ПРОДУКТЫ"));
    Lot.Box(-54.,-4.5,6.43,{25.4,.48,1.45},0x244674,330);
    Lot.Scene.Sign(Lot.At(-54.,-4.16),6.42,Lot.Yaw+90,1.62,TEXT("УЛИЦА ИЛЬИЧА, 6"));
    // A circular second floor carried on a narrower ground floor and piers.
    const FVector2D Cafe=Lot.At(-79.18,-3.88);
    Lot.Scene.Add(Cafe,1.98,{16.2,16.2,3.96},0,Glass,EShape::Post,true,390);
    Lot.Scene.Add(Cafe,6.14,{22.93,22.93,4.36},0,Stonework,EShape::Post,false,460);
    Lot.Scene.Add(Cafe,8.39,{23.56,23.56,.21},0,Metal,EShape::Post,false,460);
    for (int I=0; I<28; ++I)
    {
        const double Angle=Lot.Yaw+I*(360./28.);
        const FVector2D Out=FVector2D(0.,1.).GetRotated(Angle);
        const FCampusLot Pane{Lot.Scene,Cafe+Out*11.51,Angle};
        Pane.Box(0.,0.,6.54,{2.58,.11,3.22},I%4?0x364d57:Glass,360);
        Pane.Box(1.29,.06,6.54,{.073,.11,3.28},Cream,165);
        if (I%4==0) Lot.Scene.Add(Cafe+Out*10.25,1.99,{.41,.41,3.98},Angle,Metal,EShape::Post,true);
    }
    Lot.Scene.Sign(Lot.At(-79.,7.98),4.41,Lot.Yaw+90,1.26,TEXT("КАФЕ"),0x882533);
    Lot.Surface(5.,33.7,203.,17.,Paving,.003);
    Lot.Surface(-64.,10.8,49.,32.2,Paving,.0035);
    Lot.Surface(63.,10.07,47.,31.7,Paving,.0035);
    for(int I=-10; I<=11; ++I)
        Lot.Surface(I*9.,34.,.12,16.,Stone,.005);
    // Parallel parking and drop-off between pavement and street.
    Lot.Surface(8.,44.,188.,6.3,Asphalt,.006);
    for(int I=-11; I<14; ++I)
        Lot.Surface(I*7.43,43.5,.105,3.01,Paint,.013);
    for(double X:{-78.,-36.,18.,70.,91.})
        ParkedCar(Lot.Scene,Lot.At(X,43.66),Lot.Yaw, X>0.?0x6b8089:0x713d35,false);
    for(double X:{-21.,0.,21.,91.})
    {
        Lot.Bench(X-1.,35.);
        Lot.Planter(X,37.);
    }
    FRandomStream Grove(72016474);
    Lot.Surface(78.5,21.,14.,4.,Grass,.006);
    for(double X:{-86.,-79.,-72.,74.,79.,84.})
        Tree(Lot.Scene,Grove,Lot.At(X,21.),true);
}
