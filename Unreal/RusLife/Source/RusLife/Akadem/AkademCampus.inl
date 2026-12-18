// Footprints from © OpenStreetMap contributors, ODbL, https://www.openstreetmap.org/copyright
// New NSU campus (relation 6836799), Nikolaeva 11/12 (ways 91577349/91577351).
// The height of each storey, finishes and forecourt details are visual estimates.
// X runs along the facade, Y points out of it. Measurements are in metres.
struct FCampusLot
{
    FStreet& Scene;
    FVector2D Origin;
    double Yaw;

    FVector2D At(double X, double Y) const
    {
        return Origin + FVector2D(X, Y).GetRotated(Yaw);
    }

    void Box(double X, double Y, double Z, FVector Size, uint32 Color, int32 Range = 220, bool Solid = false) const
    {
        Scene.Add(At(X, Y), Z, Size, Yaw, Color, EShape::Box, Solid, Range);
    }

    void Surface(double X, double Y, double W, double D, uint32 Color, double Z, double Angle = 0.) const
    {
        Scene.Add(At(X, Y), Z, {W, D, 1}, Yaw + Angle, Color, EShape::Plane, false, 460);
    }

    // Set the glass back behind the metal frame. Long mullions run through
    // several storeys so the curtain wall doesn't require a mesh per pane.
    void Glazing(double X, double Y, double Bottom, double Width, double Height, int32 Rows) const
    {
        const double Z = Bottom + Height * .5;
        Box(X, Y, Z, {Width, .22, Height}, 0x315765, 460);
        const int32 Bays = FMath::RoundToInt(Width / 1.65);
        for (int32 I = 0; I <= Bays; ++I)
        {
            const double U = X + (double(I) / Bays - .5) * Width;
            Box(U, Y + .13, Z, {.085, .14, Height}, Metal);
            if (I < Bays && I % 4 == 1)
                Box(U + Width / Bays * .5, Y + .113, Z, {Width / Bays, .02, Height}, Glass);
        }
        for (int32 I = 0; I <= Rows * 2; ++I)
            Box(X, Y + .17, Bottom + Height * I / (Rows * 2), {Width, .12, I % 2 ? .075 : .27}, Metal);
    }

    void Lobby(double X, double Y, double Ground, double Width, const TCHAR* Name) const
    {
        Glazing(X, Y, Ground, Width, 3.3, 1);
        for (double Side : {-1., 1.})
        {
            Box(X + Side * 1.12, Y + .24, Ground + 1.19, {2.17, .12, 2.38}, Glass);
            Box(X + Side * 1.12, Y + .32, Ground + 1.19, {.065, .06, 2.38}, Paint);
            Box(X + Side * .12, Y + .35, Ground + 1.16, {.048, .09, .68}, Paint);
            Box(X + Side * (Width * .5 - .3), Y + 3.92, Ground + 1.7, {.24, .24, 3.4}, Metal, 220, true);
        }
        Box(X, Y + 2.2, Ground + 3.48, {Width + 1., 4.68, .25}, Metal, 460);
        Box(X, Y + 2.2, Ground + 3.31, {Width + .94, 4.66, .1}, Stone);
        for (int32 I = -2; I <= 2; ++I)
            Box(X + I * 1.6, Y + 2.75, Ground + 3.24, {.66, .21, .04}, Paint, 110);
        Box(X, Y + 4.44, Ground + 3.93, {Width + 1., .22, 1.06}, Metal, 460);
        Scene.Sign(At(X, Y + 4.59), Ground + 3.93, Yaw + 90, 1.46, Name);
    }

    void Parking(double X, double Y) const
    {
        Surface(X, Y + 2.6, 16, 12.6, Asphalt, .006);
        for (int32 I = -2; I <= 2; ++I)
            Surface(X + I * 3.1, Y - 3., 2.9, .11, Paint, .013);
        for (int32 I = -3; I < 3; ++I)
            Surface(X + (I + .5) * 3.1, Y, .11, 6.1, Paint, .012);
        ParkedCar(Scene, At(X - 6.2, Y), Yaw - 90, 0xd6d4c4, true);
        ParkedCar(Scene, At(X + 6.2, Y), Yaw + 90, 0x467080, false);
    }

    void Bench(double X, double Y) const
    {
        Box(X, Y, .42, {2.65, .57, .13}, 0x986445, 110, true);
        for (double Side : {-1., 1.})
            Box(X + Side * .91, Y, .18, {.17, .49, .36}, Metal, 110);
        Box(X, Y - .25, .77, {2.65, .13, .31}, 0x986445, 110);
        Scene.Add(At(X + 1.82, Y), 1.53, {.11, .11, 3.06}, Yaw, Metal, EShape::Post, true);
        Scene.Add(At(X + 1.82, Y), 3.19, FVector(.41), Yaw, Paint, EShape::Round);
    }

    void Planter(double X, double Y) const
    {
        Box(X, Y, .21, {6.4, 1.63, .42}, Stone, 220, true);
        Box(X, Y, .42, {6.05, 1.36, .07}, 0x5e493c);
        for (int32 I = 0; I < 7; ++I)
        {
            const double H = .81 + .11 * ((I * 5) % 3);
            Scene.Add(At(X + (I - 3) * .82, Y), .58, {1.26, 1.22, H}, Yaw + I * 29.,
                      I % 3 ? 0x424e26 : 0x566338, EShape::Round, false, 110);
        }
    }
};

static void CampusDome(const FCampusLot& Lot, double Y, double Base, bool Front)
{
    const FVector2D Center = Lot.At(0, Y);
    auto Ring = [&](double Z, double Diameter, double H, uint32 Color)
    {
        Lot.Scene.Add(Center, Base + Z, {Diameter, Diameter, H}, Lot.Yaw, Color, EShape::Post, false, 1100);
    };
    Ring(2.4, 15.3, 4.8, 0x315765);
    Ring(4.6, 18.7, .42, Stone);
    Ring(4.98, 16., .46, Metal);
    if (Front)
    {
        Lot.Scene.Add(Center, Base + 5., {15.3, 15.3, 12.4}, Lot.Yaw, 0x797442, EShape::Round, false, 1100);
        Ring(11.19, 2.1, .29, Metal);
        Ring(13.92, .12, 5.5, Metal);
        for (int32 I = 0; I < 3; ++I)
            Lot.Box(1.22, Y, Base + 16.41 - .5 * I, {2.45, .06, .5},
                    I == 0 ? Paint : I == 1 ? 0x195079 : 0xb94d38, 460);
    }
    // Meridians over the gold-green dome and the open rear cupola.
    for (int32 I = 0; I < 16; ++I)
    {
        const double Angle = Lot.Yaw + 22.5 * I;
        const FVector2D Axis = FVector2D(1., 0.).GetRotated(Angle);
        Lot.Scene.Add(Center + Axis * 7.67, Base + 2.4, {.24, .24, 4.8}, Angle, Stone);
        FVector2D A(7.7, 0);
        for (int32 J = 1; J <= 5; ++J)
        {
            const double T = FMath::DegreesToRadians(J * 18.);
            const FVector2D B(7.7 * FMath::Cos(T), 6.27 * FMath::Sin(T));
            Lot.Scene.Add(Center + Axis * ((A.X + B.X) * .5), Base + 5. + (A.Y + B.Y) * .5,
                          {(A - B).Size() + .04, .105, .2}, Angle, Metal, EShape::Box, false, 460, 0, Heading(A - B));
            A = B;
        }
    }
}

static void BuildUniversity(const FCampusLot& Lot)
{
    // Way 474129857 locates the dome. The rectorate faces southeast.
    constexpr uint32 Ivory = 0xeee1d1;
    Lot.Surface(0, 22, 128, 82, Paving, .0025);
    Lot.Surface(0, 73, 30, 44, Paving, .0029);
    Lot.Surface(24.7, 64.5, 9, 17, Asphalt, .005, -29.);
    Lot.Parking(23, 55);
    Lot.Surface(0, -83, 100, 110, Paving, .002);
    Lot.Surface(0, -83, 70, 70, Paving, .0024, 45);
    for (double S : {-1., 1.})
    {
        Lot.Surface(S * 10., -80, 16, 64, Grass, .005);
        Lot.Surface(S * 10., -80, .85, 64, Stone, .007);
        Lot.Surface(S * 11., 47, .64, 44, Stone, .005);
        Lot.Bench(S * 10., 38);
        Lot.Bench(S * 20., -55);
        Lot.Bench(S * 20., -105);
        Lot.Planter(S * 12., 28.);
        Lot.Planter(S * 24., -55.);
        Lot.Planter(S * 24., -105.);
        for (int32 J = 0; J < 3; ++J)
            Lot.Planter(S * (25. + J * 6.6), 42.);
    }
    for (int32 I = 0; I < 7; ++I)
        Lot.Surface(0, 45. + I * 5.6, 20.8, .22, Stone, .0045);
    Lot.Surface(-30, 39, 24, 32, Grass, .006);
    Lot.Surface(31, 29, 23, 24, Grass, .006);
    Lot.Box(-14.3, 53, 1.26, {6.4, .63, 2.52}, Metal, 220, true);
    Lot.Box(-17.26, 53.34, 1.26, {.44, .13, 2.52}, Linden);
    Lot.Scene.Sign(Lot.At(-14., 53.35), 1.64, Lot.Yaw + 90, 2.15, TEXT("НГУ"));
    Lot.Scene.Sign(Lot.At(-14., 53.36), .54, Lot.Yaw + 90, .92, TEXT("Пирогова, 1"));

    Lot.Box(0, -2.4, 19.8, {13, 24.8, 39.6}, Ivory, 1100, true);
    Lot.Box(0, 19., 10.8, {13., 18.1, 21.6}, Ivory, 1100, true);
    Lot.Glazing(0, 28.1, 3.6, 11.95, 14.96, 4);
    Lot.Box(0, 19., 21.68, {13.5, 18.5, .33}, Stone, 460);
    Lot.Box(0, 19., 22.1, {5.9, 5.9, .76}, 0x315765, 460);
    for (int32 I = 0; I < 4; ++I)
        Lot.Box((I - 1.5) * 2.94, 28.1, 20., {1.35, .25, 1.07}, Metal, 460);
    // The sloping skylight meets the projecting front bay at its sixth floor.
    Lot.Scene.Add(Lot.At(0, 13.22), 29.6, {12.95, .4, 17.2}, Lot.Yaw, Glass, EShape::Box, false, 460, -21.);
    for (int32 I = -4; I <= 4; ++I)
        Lot.Scene.Add(Lot.At(I * 1.48, 13.51), 29.6, {.09, .24, 17.2}, Lot.Yaw, Metal, EShape::Box, false, 220, -21.);
    for (int32 I = -4; I <= 4; ++I)
        Lot.Scene.Add(Lot.At(0, 13.53 - I * .645), 29.6 + I * 1.68, {12.96, .23, .135},
                      Lot.Yaw, Metal, EShape::Box, false, 220, -21.);
    Lot.Box(0, 10., 38.6, {13., .32, 2.}, Ivory, 460);
    Lot.Box(0, 32.6, 1.63, {6.87, 9.22, 3.26}, 0x315765, 460, true);
    Lot.Box(0, 32.6, 3.31, {7.15, 9.37, .24}, Metal, 460);
    Lot.Lobby(0, 37.22, 0., 7.3, TEXT("НГУ"));
    Lot.Scene.Add(Lot.At(0, 39.6), .045, {12., 8.4, .09}, Lot.Yaw, Stone, EShape::Post, true);
    CampusDome(Lot, 0., 39.6, true);
    for (double S : {-1., 1.})
    {
        Lot.Box(S * 9.54, 6.5, 19.8, {6.18, 31., 39.6}, Ivory, 1100, true);
        Lot.Box(S * 14.16, 9.4, 19.8, {3.15, 13.2, 39.6}, Ivory, 1100, true);
        Lot.Box(S * 9.54, 6.5, 38., {6.34, 31.17, 3.36}, Stone, 1100);
        Lot.Box(S * 14.16, 9.4, 38., {3.31, 13.37, 3.36}, Stone, 1100);
        const FCampusLot Cheek{Lot.Scene, Lot.At(S * 15.8, 9.4), Lot.Yaw - S * 90};
        Cheek.Glazing(0, 0, 2., 10.5, 33.6, 9);
        for (int32 I = 0; I < 10; ++I)
        {
            for (double D : {17.5, 20.3, -7., -4.1, -1.2, 1.7})
                Lot.Box(S * 12.66, D, 1.95 + I * 3.6, {.2, 1.18, 1.68}, Glass, 460);
        }
        Lot.Box(S * 9.5, 22.02, .65, {6.14, .26, 1.3}, Stone);
        Lot.Box(S * 6.66, 21.97, 18., {.23, .4, 35.98}, Stone);
        for (int32 J = 1; J <= 10; ++J)
            Lot.Box(S * 9.54, 22.02, 3.6 * J, {6.16, .09, .045}, Stone);
        for (double D : {-5., 6., 16.})
        {
            Lot.Box(S * 9.54, D, 40.22, {1.3, 1.3, 1.1}, Stone);
            Lot.Box(S * 9.54, D, 40.82, {1.62, 1.62, .17}, Metal);
        }
        // The main gateway spans the open pedestrian route to the courtyard.
        Lot.Box(S * 18.4, -22.2, 7.25, {23.5, 14.7, 7.1}, Glass, 460);
        Lot.Glazing(S * 18.4, -14.77, 3.7, 23.5, 7.1, 2);
        Lot.Box(S * 49.9, -25.55, 10.95, {40., 21.15, 14.5}, 0x315765, 1100);
        Lot.Glazing(S * 49.9, -14.86, 3.7, 40., 14.45, 4);
        Lot.Box(S * 49.9, -25.55, 18.25, {40.2, 21.36, .39}, Stone, 460);
        for (int32 I = 0; I < 10; ++I)
            Lot.Box(S * (24. + I * 4.8), -18.2, 1.85, {.43, .43, 3.7}, Metal, 220, true);
        // Oblique wings bound the open courtyard. Local +Y faces the court
        // on the long rear wings and the street on the short front wings.
        for (int32 Rear = 0; Rear < 2; ++Rear)
        {
            const FCampusLot Wing{Lot.Scene, Lot.At(S * (Rear ? 51. : 85.), Rear ? -114. : -45.),
                                  Lot.Yaw + S * (Rear ? 45. : -45.)};
            const double Width = Rear ? 142. : 61.;
            const int32 Floors = Rear ? 7 : 6;
            const double Height = 3.6 * Floors;
            Wing.Box(0, 0, Height * .5, {Width, 19.5, Height}, Ivory, 1100, true);
            Wing.Box(0, 0, Height + .19, {Width + .36, 19.89, .38}, Stone, 460);
            Wing.Box(0, 0, Height + .39, {Width - 1., 17.8, .09}, Glass, 460);
            for (double Face : {-1., 1.})
            {
                Wing.Box(0, Face * 9.84, .62, {Width, .3, 1.24}, Stone);
                const int32 Count = Rear ? 35 : 15;
                for (int32 I = 0; I < Count; ++I)
                {
                    const double U = Width * ((I + .5) / Count - .5);
                    for (int32 Level = 0; Level < Floors; ++Level)
                        Wing.Box(U, Face * 9.77, 2.18 + 3.6 * Level,
                                 {1.78, .25, Level == Floors - 1 ? 1.05 : 1.76}, Glass, 460);
                }
            }
            for (double End : {-1., 1.})
            {
                Wing.Glazing(End * (Width * .5 - 6.), 9.98, 3.6, 11.8, Height - 7.2, Floors - 2);
                Wing.Box(End * (Width * .5 - 10.), 0., Height + .95, {4., 4., 1.7}, Stone);
            }
        }
    }
    Lot.Box(0, -155., 12.6, {17., 20., 25.2}, 0x315765, 460, true);
    CampusDome(Lot, -154.6, 25.2, false);
}

static void BuildAcadempark(const FCampusLot& Lot)
{
    constexpr uint32 Copper = 0xaa3121, Terracotta = 0x7f241c, SkyGlass = 0x41667c;
    constexpr double Height = 51.6, Bridge = 44.4, Slope = .19;
    const double Tilt = FMath::RadiansToDegrees(FMath::Atan(Slope));
    Lot.Surface(-35.6, 25., 56., 91., Paving, .0025);
    Lot.Surface(35.1, 2., 55., 137., Paving, .0025);
    Lot.Surface(16.5, 46.4, 33., 8.4, Asphalt, .005);
    FCampusLot{Lot.Scene, Lot.At(20., 57.), Lot.Yaw + 180}.Parking(0, 0);
    Lot.Surface(19.7, 14., 18, 37, Grass, .004);
    Lot.Surface(19.7, 14., 3., 37, Paving, .006);
    Lot.Bench(14., 18.);
    Lot.Bench(25., 18.);
    Lot.Bench(-15., 41.);
    Lot.Planter(14., 24.);
    Lot.Planter(25., 24.);
    Lot.Planter(-15., 46.);
    Lot.Planter(-31., 56.);
    Lot.Planter(-44., 56.);
    Lot.Box(34., 23.5, 1.4, {9., .74, 2.8}, Terracotta, 460, true);
    Lot.Scene.Sign(Lot.At(34., 23.92), 1.4, Lot.Yaw + 90, 1.64, TEXT("АКАДЕМПАРК"));
    for (int32 I = 0; I < 2; ++I)
    {
        // Number 11 is nearer to the southwest approach. Only the OUTER
        // wall slopes inwards. The inner curtain walls are plumb.
        const double S = I ? 1. : -1.;
        const double Inner = I ? 13.2 : -20., Width = I ? 29.1 : 31.6;
        const double Front = I ? -10.65 : 40.45, Depth = I ? 32.6 : 36.7;
        const double X = Inner + S * Width * .5, Y = Front - Depth * .5;
        const double Outer = Inner + S * Width;
        const double Ground = I ? .16 : 1.28;
        Lot.Box(X, Y, 2.4, {Width, Depth, 4.8}, Copper, 1100, true);
        Lot.Box(X, Y, Ground * .5, {Width + .15, Depth + .15, Ground}, Metal, 460);
        const FVector2D Flank = Lot.At(Outer - S * (1.52 + Height * .5 * Slope), Y);
        Lot.Scene.Add(Flank, Height * .5, {3., Depth + .38, Height * FMath::Sqrt(1. + Slope * Slope)},
                      Lot.Yaw, Copper, EShape::Box, false, 1100, 0, S * Tilt);
        const FCampusLot Inside{Lot.Scene, Lot.At(Inner, Y), Lot.Yaw + S * 90};
        Inside.Glazing(0., .16, .38, Depth, Bridge - .38, 12);

        for (int32 Floor = 0; Floor < 13; ++Floor)
        {
            const double Z = 4.8 + (Floor + .5) * 3.6;
            const double W = Width - Z * Slope - 1.56;
            const double U = Inner + S * W * .5;
            Lot.Box(U, Y, Z, {W, Depth, 3.6}, Copper, 1100);
            // A recessed band on each floor runs all the way to the vertical
            // corner. A few lighter panes break up reflections at street level.
            const double Band = W - 1.3;
            const int32 Bays = FMath::RoundToInt(Band / 1.44);
            for (double Face : {-1., 1.})
            {
                const double V = Y + Face * Depth * .5;
                Lot.Box(Inner + S * Band * .5, V + Face * .07, Z, {Band, .16, 2.26}, Metal, 1100);
                Lot.Box(Inner + S * Band * .5, V + Face * .18, Z,
                        {Band, .11, 2.05}, Floor % 4 == 2 ? Glass : SkyGlass, 1100);
                for (int32 J = 0; J <= Bays; ++J)
                {
                    const double Start = Inner + S * Band * J / Bays;
                    Lot.Box(Start, V + Face * .24, Z, {.067, .073, 2.14}, Metal);
                    if (J < Bays && (J + 2 * Floor) % 7 == 2)
                        Lot.Box(Start + S * Band * .5 / Bays, V + Face * .24, Z - .23,
                                {Band / Bays, .065, .085}, Metal);
                }
                Lot.Box(U, V + Face * .035, Z - 1.78, {W, .1, .07}, Terracotta);
            }
            Lot.Scene.Add(Lot.At(Outer - S * Z * Slope, Y), Z, {.21, Depth - 5., 1.8},
                          Lot.Yaw, Glass, EShape::Box, false, 460, 0., S * Tilt);
        }
        // Upper two storeys project to opposite ends of the glazed skybridge.
        const double Reach = FMath::Abs(Inner + 3.4) - 3.5;
        const double Mid = Inner - S * Reach * .5;
        Lot.Box(Mid, Y, 48., {Reach, Depth, 7.2}, Copper, 1100);
        Lot.Box(Mid, Y, Bridge, {Reach, Depth, .28}, Terracotta, 1100);
        for (double End : {-1., 1.})
        {
            const FCampusLot Face{Lot.Scene, Lot.At(Mid, Y + End * (Depth * .5 + .12)), Lot.Yaw + (End < 0 ? 180. : 0.)};
            Face.Glazing(0., 0., Bridge + .77, Reach, 5.91, 2);
        }
        const double Top = Width - Height * Slope + Reach;
        const double Crown = Inner + S * (Top * .5 - Reach);
        Lot.Box(Crown, Y, Height + .13, {Top + .35, Depth + .43, .26}, Copper, 1100);
        Lot.Box(Crown, Y, Height + .23, {Top - 1., Depth - 1., .15}, Metal, 460);
        Lot.Box(Crown, Front, Height + .92, {Top, .086, .1}, Metal, 460);
        for (int32 J = -6; J <= 6; ++J)
            Lot.Box(Crown + J * Top / 12, Front, Height + .55, {.075, .075, .77}, Metal);

        // Lower wings, addresses 11/1, 11/2 and 12/1, follow the road.
        const double WingLength = I ? 113.7 : 90.4;
        const double WingFront = I ? 39.4 : 67.3;
        const double WingY = WingFront - WingLength * .5;
        const double WingX = Outer + S * 9.82;
        const double WingH = I ? 14.4 : 10.8;
        Lot.Box(WingX, WingY, WingH * .5, {19.68, WingLength, WingH}, Copper, 1100, true);
        Lot.Box(WingX, WingY, WingH + .16, {19.93, WingLength + .21, .32}, Stone, 460);
        for (int32 Level = 0; Level < (I ? 4 : 3); ++Level)
        {
            const double Z = 2. + Level * 3.6;
            Lot.Box(WingX, WingFront + .04, Z, {16., .18, 1.6}, Glass, 460);
            for (double Face : {-1., 1.})
            {
                const int32 N = I ? 9 : 7;
                for (int32 J = 0; J < N; ++J)
                    Lot.Box(WingX + Face * 9.85, WingY + ((J + .5) / N - .5) * WingLength,
                            Z, {.19, WingLength / N - 1.7, 1.7}, Glass, 460);
            }
        }
        const double Door = I ? 35.2 : -39.4;
        const int32 Steps = I ? 1 : 8;
        for (int32 J = 0; J < Steps; ++J)
        {
            const double H = Ground * (1. - double(J) / Steps);
            Lot.Box(X, Front + 3.25 + J * .31, H * .5, {Width - 1., 6.5 + J * .62, H}, Stone, 220, true);
        }
        Lot.Lobby(Door, Front + .06, Ground, 10., TEXT("АКАДЕМПАРК"));
        Lot.Box(Inner + S * 4.3, Front + .14, Ground + 1.62, {5.7, .34, 1.96}, Metal, 460);
        Lot.Scene.Sign(Lot.At(Inner + S * 4.3, Front + .35), Ground + 1.62,
                       Lot.Yaw + 90, 1.56, I ? TEXT("12") : TEXT("11"));
    }
    // Neither the walkway nor its soffit adds a collider over Nikolaeva St.
    Lot.Box(-3.4, -1.4, 48., {7.36, 84.5, 7.2}, 0x315765, 1100);
    for (double Side : {-1., 1.})
    {
        const FCampusLot Wall{Lot.Scene, Lot.At(-3.4 + Side * 3.73, -1.4), Lot.Yaw - Side * 90};
        Wall.Glazing(0., 0., Bridge + .2, 84.5, 6.8, 2);
        const FCampusLot End{Lot.Scene, Lot.At(-3.4, -1.4 + Side * 42.33), Lot.Yaw + (Side < 0 ? 180. : 0.)};
        End.Glazing(0., 0., Bridge + .2, 7.4, 6.8, 2);
        Lot.Box(-3.4, -1.4, 48. + Side * 3.56, {7.78, 85., .38}, Metal, 1100);
        for (int32 J = 0; J < 10; ++J)
            Lot.Box(-3.4 + Side * 3.71, 36.4 - J * 8.4, 48., {.61, .26, 7.46}, Metal, 460);
    }
}

static void BuildCampus(FStreet& Scene, TArray<FPlot>& Plots)
{
    const FCampusLot NSU{Scene, {749.5, -618.8}, 28.};
    const FCampusLot Park{Scene, {2413., 683.5}, 143.4};
    Plots.Add(FPlot{NSU.At(0, -85), 105});
    Plots.Add(FPlot{NSU.At(0, 25), 76});
    Plots.Add(FPlot{Park.At(0, 0), 97});
    Plots.Add(FPlot{Park.At(0, 86), 49});
    for (double Side : {-1., 1.})
        Plots.Add(FPlot{NSU.At(78 * Side, -47), 51});
    BuildUniversity(NSU);
    BuildAcadempark(Park);
}
