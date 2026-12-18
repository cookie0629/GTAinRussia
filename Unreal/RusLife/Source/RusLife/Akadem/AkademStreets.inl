// © OpenStreetMap contributors, ODbL 1.0, https://www.openstreetmap.org/copyright
// Distance along the existing directed road segments in metres. Derive lane
// width, sign facing and lateral position from the same geometry as LayRoads.
struct FStreetPoint
{
    FVector2D Center, Dir;
    double Yaw, Half;

    FVector2D At(double Along, double Across) const
    {
        return Center + Dir * Along + FVector2D(-Dir.Y, Dir.X) * Across;
    }
};

bool LocateStreet(ELeg Leg, double Distance, FStreetPoint& Point)
{
    for (const auto& Segment : Roads())
    {
        if (Segment.Leg != Leg)
            continue;
        const FVector2D Delta = (Segment.End - Segment.Start) / 100;
        const double Length = Delta.Size();
        if (Length < Distance)
        {
            Distance -= Length;
            continue;
        }
        const FVector2D Dir = Delta.GetSafeNormal();
        Point = {Segment.Start / 100 + Dir * Distance, Dir, Heading(Dir), 1.625 * Segment.Lanes};
        return true;
    }
    return false;
}

constexpr uint32 SignBlue = 0x185898, SignInk = 0x172128, SafetyYellow = 0xdbe345;

void Zebra(FStreet& Scene, const FStreetPoint& Point, TArray<FPlot>& Plots)
{
    const double Half = Point.Half;
    Scene.Add(Point.Center, .016, {4.1, 2 * Half, 1}, Point.Yaw, Asphalt, EShape::Plane);
    for (double Side : {-1., 1.})
    {
        for (double D = .40625; D < Half; D += .8125)
            Scene.Add(Point.At(0, D * Side), .019, {3.6, .43, 1}, Point.Yaw, Paint, EShape::Plane);
        const FVector2D Curb = Point.At(0., (Half + .46) * Side);
        const FVector2D Post = Point.At(-2.54 * Side, (Half + .56) * Side);
        if (NearRoad(Curb, .32) || NearRoad(Post, .32) || NearVilla(Post, 2.))
            continue;
        Scene.Add(Curb, .012, {3.24, .54, 1}, Point.Yaw, 0xd9ac49, EShape::Plane, false, 110);
        for (int32 I = -4; I <= 4; ++I)
            Scene.Add(Curb + Point.Dir * (I * .36), .016, {.02, .54, 1}, Point.Yaw, Paving, EShape::Plane, false, 110);

        // Front faces oncoming traffic. Recess the pedestrian symbol inside
        // a high-visibility border and reserve the view from nearby lamps.
        Plots.Add({Post, 1.6});
        const FCampusLot Sign{Scene, Post, Point.Yaw + (Side > 0 ? 180. : 0.)};
        Scene.Add(Post, 1.38, {.072,.072,2.76}, 0, Metal, EShape::Post, true);
        Sign.Box(0, 0, 2.67, {.064,.91,.91}, SafetyYellow);
        Sign.Box(.034, 0, 2.67, {.014,.74,.74}, SignBlue);
        // Diamond clipped at the bottom forms the white triangular field.
        Scene.Add(Sign.At(.044,0), 2.585, {.012,.46,.46}, Sign.Yaw, Paint, EShape::Box, false, 110, 45.);
        Sign.Box(.05,0,2.375,{.012,.69,.14},SignBlue,110);
        Scene.Add(Sign.At(.06,-.036), 2.756, {.02,.075,.075}, 0, SignInk, EShape::Round, false, 110);
        Scene.Add(Sign.At(.06,0), 2.64, {.02,.06,.16}, Sign.Yaw, SignInk, EShape::Box, false, 110, 18.);
        for (double S : {-1.,1.})
        {
            Scene.Add(Sign.At(.06,.05*S), 2.535, {.02,.037,.14}, Sign.Yaw, SignInk, EShape::Box, false, 110, S*41.);
            Scene.Add(Sign.At(.06,.068*S), 2.64, {.02,.027,.12}, Sign.Yaw, SignInk, EShape::Box, false, 110, S*53.);
        }
    }
}

enum class EStopFit : uint8 { Pole, Bench, Shelter };

void BusStop(const FCampusLot& Lot, double Setback, EStopFit Fit, const TCHAR* Name)
{
    // Local +Y faces the road. Allow continuous foot traffic in front of a
    // shelter, even where the source platform node falls in a driving lane.
    FStreet& Scene = Lot.Scene;
    const bool HasRoof = Fit == EStopFit::Shelter;
    const double PoleX = Fit == EStopFit::Pole ? 0. : -2.93;
    const double Width = Fit == EStopFit::Pole ? 4. : 8.;
    Lot.Surface(0, (Setback-1.3)*.5, Width, Setback+1.3, Stone, .007);
    Lot.Surface(0, Setback-.36, Width-.32, .19, Paint, .012);
    const FCampusLot Sign{Scene, Lot.At(PoleX, 0), Lot.Yaw};
    Scene.Add(Sign.Origin, 1.51, {.085,.085,3.02}, 0, Metal, EShape::Post, true);
    Sign.Box(0,0,2.74,{.08,.72,1.02},SignBlue);
    Sign.Box(.04,0,2.84,{.02,.59,.59},Paint);
    Sign.Box(.056,0,2.84,{.02,.48,.22},SignInk,110);
    for (int32 I = -2; I <= 2; ++I)
        Sign.Box(.07,I*.089,2.88,{.012,.072,.095},Paint,110);
    for (double S : {-1., 1.})
        Scene.Add(Sign.At(.062,S*.14), 2.73, {.08,.08,.04}, Sign.Yaw, SignInk, EShape::Post, false, 110, 0, 90);
    Sign.Box(0,.068,1.58,{.05,.084,.66},Metal,110);
    Sign.Box(0,.117,1.58,{.4,.035,.65},Paint,110);
    Sign.Box(0,.14,1.845,{.38,.02,.086},SignBlue,110);
    for (int32 I = 0; I < 5; ++I)
        Sign.Box(0,.14,1.72-I*.085,{.32,.02,.022},Glass,110);

    if (!HasRoof)
    {
        Sign.Box(0,0,3.46,{3.16,.09,.44},SignBlue);
        Scene.Sign(Sign.At(0,.066),3.46,Sign.Yaw+90,.30,Name);
    }
    if (Fit == EStopFit::Pole)
        return;
    // A slatted timber seat, waste bin and continuous dark metal supports.
    for (double S : {-1.,1.})
        Lot.Box(S*.93,-.15,.22,{.115,.48,.44},Metal);
    Lot.Box(0,-.15,.41,{2.72,.51,.12},Metal,220,true);
    for (int32 I = 0; I < 4; ++I)
        Lot.Box(0, -.36+I*.14, .49, {2.81,.12,.054}, 0xaa7240, 110);
    Scene.Add(Lot.At(2.96,0), .395, {.52,.52,.79}, 0, Metal, EShape::Post, true);
    Scene.Add(Lot.At(2.96,0), .797, {.54,.54,.06}, 0, Stone, EShape::Post);
    Scene.Add(Lot.At(2.96,0), .831, {.445,.445,.015}, 0, SignInk, EShape::Post);
    if (!HasRoof)
        return;
    Lot.Box(0,-.78,1.28,{4.56,.09,2.28},Glass,220,true);
    for (int32 I = -2; I <= 2; ++I)
        Lot.Box(I*1.14,-.78,1.29,{.105,.16,2.58},Metal);
    for (double S : {-1.,1.})
    {
        Lot.Box(S*2.28,-.06,1.28,{.08,1.38,2.28},0x81939c,220,true);
        Lot.Box(S*2.28,.65,1.29,{.105,.115,2.58},Metal);
        Lot.Box(S*2.28,-.06,1.21,{.094,1.41,.094},Paint);
        Lot.Box(S*1.14,.1,2.405,{1.02,.21,.05},Paint,110);
    }
    Lot.Box(0,-.72,1.21,{4.56,.036,.094},Paint);
    Lot.Box(0,.12,2.52,{5.04,2.27,.18},Metal);
    Lot.Box(0,.12,2.63,{5.08,2.30,.066},Stone);
    Lot.Box(0,1.27,2.51,{5.06,.12,.46},SignBlue);
    Scene.Sign(Lot.At(0,1.35),2.51,Lot.Yaw+90,.37,Name);
}

void StreetFurniture(FStreet& Scene, TArray<FPlot>& Plots)
{
    // Crossings projected onto AB, BC, CD and BD from the campus and north
    // OSM extracts. Retain the two provisional DA crossings on Морской пр-т.
    struct FCrossing { ELeg Leg; double Metres; };
    constexpr FCrossing Crossings[] = {
        {ELeg::AB,18.2}, {ELeg::AB,121.25}, {ELeg::AB,256.64}, {ELeg::AB,367.70},
        {ELeg::AB,543.25}, {ELeg::AB,581.78}, {ELeg::AB,728.97}, {ELeg::AB,864.84},
        {ELeg::BC,7.97}, {ELeg::BC,199.77}, {ELeg::BC,531.25}, {ELeg::BC,892.00}, {ELeg::BC,1770.84},
        {ELeg::CD,11.36}, {ELeg::CD,164.18}, {ELeg::CD,507.22}, {ELeg::CD,627.96},
        {ELeg::CD,648.27}, {ELeg::CD,910.33}, {ELeg::CD,1264.50},
        {ELeg::BD,12.10}, {ELeg::BD,145.86}, {ELeg::BD,250.24}, {ELeg::BD,357.90},
        {ELeg::BD,572.41}, {ELeg::BD,790.69}, {ELeg::BD,1245.36}, {ELeg::BD,1512.09},
        {ELeg::DA,34.}, {ELeg::DA,283.}
    };
    FStreetPoint Point;
    for (const auto& Crossing : Crossings)
        if (LocateStreet(Crossing.Leg, Crossing.Metres, Point))
            Zebra(Scene, Point, Plots);

    struct FPlatform { ELeg Leg; double Metres, Offset; EStopFit Fit; const TCHAR* Name; };
    // Offset is the signed platform node distance from the carriageway axis.
    // Use mapped shelter/bench/bin flags. Shelter architecture is illustrative.
    const FPlatform Platforms[] = {
        {ELeg::AB,676.71,7.30,EStopFit::Shelter,TEXT("Гостиница Золотая Долина")}, // 582920634
        {ELeg::AB,725.16,-6.19,EStopFit::Shelter,TEXT("Гостиница Золотая Долина")}, // 582920632
        {ELeg::BC,517.61,-7.48,EStopFit::Pole,TEXT("Общежитие НГУ")}, // 582920638
        {ELeg::BC,524.81,7.53,EStopFit::Pole,TEXT("Общежитие НГУ")}, // 582920636
        {ELeg::BC,917.42,4.97,EStopFit::Bench,TEXT("Больница СО РАН")}, // 582920625
        {ELeg::BC,922.47,-6.86,EStopFit::Bench,TEXT("Больница СО РАН")}, // 582920624
        {ELeg::BC,1722.61,2.90,EStopFit::Pole,TEXT("Зелёная Роща")}, // 582920626
        {ELeg::BC,1726.10,-3.15,EStopFit::Pole,TEXT("Зелёная Роща")}, // 5082826999
        {ELeg::CD,154.19,-11.43,EStopFit::Shelter,TEXT("Институт Теплофизики")}, // 582920688
        {ELeg::CD,174.33,15.50,EStopFit::Shelter,TEXT("Институт Теплофизики")}, // 582920692
        {ELeg::CD,570.58,-11.19,EStopFit::Shelter,TEXT("Вычислительный центр")}, // 582920697
        {ELeg::CD,749.09,12.54,EStopFit::Shelter,TEXT("Вычислительный центр")}, // 582920711
        {ELeg::CD,1224.24,-9.10,EStopFit::Shelter,TEXT("Институт Ядерной физики")}, // 582920659
    };
    for (const auto& Platform : Platforms)
    {
        if (!LocateStreet(Platform.Leg, Platform.Metres, Point))
            continue;
        const double Side = Platform.Offset > 0 ? 1. : -1.;
        const double Setback = FMath::Max(3.9, FMath::Abs(Platform.Offset)-Point.Half);
        const FVector2D P = Point.At(0, Side*(Point.Half+Setback));
        const FCampusLot Lot{Scene, P, Point.Yaw + (Side > 0 ? 180. : 0.)};
        BusStop(Lot, Setback, Platform.Fit, Platform.Name);
        Plots.Add({Lot.At(0, Setback*.35), 4.5 + Setback*.3});
    }
}
