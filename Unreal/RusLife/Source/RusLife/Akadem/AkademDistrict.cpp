#include "AkademDistrict.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace AkademDistrict
{
TConstArrayView<FRoadSegment> Roads()
{
    static const FRoadSegment Segments[] = {
#include "AkademRoads.inl"
#include "AkademLandmarkData.inl"
    };
    return Segments;
}

namespace
{
// All scenery dimensions below are metres. Only the HUD road data and UE
// transforms use centimetres. Per-piece scale assumes UE's one-metre meshes.
enum class EShape : uint8 { Box, Post, Plane, Round };
constexpr uint32 Asphalt = 0x474b4e, Paving = 0x918d83, Paint = 0xf3eddb;
constexpr uint32 Linden = 0x777e36, Ochre = 0xcc8b3e, Metal = 0x39454a;
constexpr uint32 PineNeedles = 0x304f3b, Grass = 0x566138;
constexpr uint32 Glass = 0x4a6675, Cream = 0xe4dac3, Stone = 0xb3a99c;

struct FBatch
{
    UInstancedStaticMeshComponent* Mesh = nullptr;
    TArray<FTransform> Instances;
};

struct FStreet
{
    AActor* Stage;
    UStaticMesh* Shapes[4];
    TMap<uint32, UMaterialInterface*> Finishes;
    UMaterialInterface* Basic;
    TMap<uint64, FBatch> Groups;

    explicit FStreet(UWorld* World)
    {
        Stage = World->SpawnActor<AActor>();
        auto* Root = NewObject<USceneComponent>(Stage);
        Root->SetMobility(EComponentMobility::Static);
        Stage->SetRootComponent(Root);
        Root->RegisterComponent();
        Shapes[0] = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        Shapes[1] = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        Shapes[2] = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        Shapes[3] = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        Finishes.Add(Asphalt, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Akadem/World/M_AkademRoad.M_AkademRoad")));
        Finishes.Add(Grass, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Akadem/World/M_AkademGrass.M_AkademGrass")));
        Finishes.Add(PineNeedles, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Akadem/World/M_AkademPine.M_AkademPine")));
        Finishes.Add(Linden, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Street/M_Linden.M_Linden")));
        Finishes.Add(Ochre, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Street/M_Ochre.M_Ochre")));
    }

    UMaterialInterface* Material(uint32 Color)
    {
        UMaterialInterface*& Finish = Finishes.FindOrAdd(Color);
        if (!Finish)
        {
            auto* Mat = UMaterialInstanceDynamic::Create(Basic, Stage);
            Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(
                FColor(Color >> 16, (Color >> 8) & 255, Color & 255)));
            Finish = Mat;
        }
        return Finish;
    }

    void Add(FVector2D P, double Z, FVector Size, double Yaw, uint32 Color, EShape Shape = EShape::Box,
             bool Solid = false, int32 Range = 220, double Roll = 0, double Pitch = 0)
    {
        const uint64 Key = Color | (uint64(Shape) << 32) | (uint64(Solid) << 36) | (uint64(Range) << 37);
        FBatch& Batch = Groups.FindOrAdd(Key);
        if (!Batch.Mesh)
        {
            auto* Mesh = NewObject<UInstancedStaticMeshComponent>(Stage);
            Mesh->SetMobility(EComponentMobility::Static);
            Mesh->SetupAttachment(Stage->GetRootComponent());
            Mesh->SetStaticMesh(Shapes[int32(Shape)]);
            Mesh->SetMaterial(0, Material(Color));
            Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAll") : TEXT("NoCollision"));
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(Range > 0 && (Shape != EShape::Plane || Color == PineNeedles));
            Mesh->SetCullDistances(Range * 80, Range * 100);
            Batch.Mesh = Mesh;
        }
        Batch.Instances.Emplace(FRotator(Pitch, Yaw, Roll), FVector(P, Z) * 100, Size);
    }

    void Sign(FVector2D P, double Z, double Yaw, double Scale, const TCHAR* Label, uint32 Ink=0xffffff)
    {
        auto* Text = NewObject<UWidgetComponent>(Stage);
        Text->SetupAttachment(Stage->GetRootComponent());
        Text->SetDrawSize(FVector2D(FMath::Max(980,FCString::Strlen(Label)*57), 100));
        Text->SetRelativeScale3D(FVector(Scale));
        Text->SetBlendMode(EWidgetBlendMode::Transparent);
        Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Text->SetCastShadow(false);
        Text->SetManuallyRedraw(true);
        Text->SetSlateWidget(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(STextBlock).Text(FText::FromString(Label)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 55))
            .ColorAndOpacity(FLinearColor::FromSRGBColor(FColor(Ink>>16,Ink>>8,Ink)))]);
        Text->SetRelativeLocationAndRotation(FVector(P, Z) * 100, FRotator(0, Yaw, 0));
        Text->RegisterComponent();
        Text->RequestRenderUpdate();
    }

    void Finish()
    {
        for (auto& Pair : Groups)
        {
            auto& Batch = Pair.Value;
            Batch.Mesh->AddInstances(Batch.Instances, false, false, false);
            Batch.Mesh->RegisterComponent();
        }
    }
};

double Heading(FVector2D D)
{
    return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
}

// Keep the player's house, terrace and both turning areas free of scenery.
bool NearVilla(FVector2D P, double Radius)
{
    const FVector2D Local = (P - FVector2D(364.77, 549.13)).GetRotated(37.345365);
    return (Local.X >= -32 - Radius && Local.X < 26 + Radius && FMath::Abs(Local.Y) < 32 + Radius)
        || (Local.X >= 26 - Radius && Local.X < 44 + Radius && FMath::Abs(Local.Y) < 8 + Radius);
}

bool NearRoad(FVector2D P, double Margin)
{
    for (const auto& Segment : Roads())
    {
        const FVector2D A = Segment.Start / 100;
        const FVector2D D = (Segment.End - Segment.Start) / 100;
        const double T = FMath::Clamp(FVector2D::DotProduct(P - A, D) / D.SizeSquared(), 0., 1.);
        const double KeepOut = 1.625 * Segment.Lanes + Margin;
        if (FVector2D::DistSquared(P, A + T * D) < KeepOut * KeepOut)
            return true;
    }
    return false;
}

struct FPlot
{
    FVector2D Center;
    double Radius;
};

bool Occupied(const TArray<FPlot>& Plots, FVector2D P, double Radius)
{
    for (const auto& Plot : Plots)
        if (FVector2D::DistSquared(P, Plot.Center) < FMath::Square(Plot.Radius + Radius))
            return true;
    return NearVilla(P, Radius);
}

// Street furniture only, never creates another Pawn or enters the save.
void ParkedCar(FStreet& Scene, FVector2D P, double Yaw, uint32 Color, bool Wagon)
{
    const FVector2D Fwd = FVector2D(1, 0).GetRotated(Yaw), Right(-Fwd.Y, Fwd.X);
    Scene.Add(P, .61, {4.32, 1.77, .64}, Yaw, Color, EShape::Box, true);
    Scene.Add(P, .34, {4.38, 1.78, .15}, Yaw, Metal);
    const FVector2D Cabin = P - Fwd * (Wagon ? .42 : .12);
    Scene.Add(Cabin, 1.17, {Wagon ? 3.1 : 2.44, 1.63, .51}, Yaw, 0x32454f, EShape::Box, true);
    Scene.Add(Cabin, 1.44, {Wagon ? 3.12 : 2.46, 1.66, .10}, Yaw, Color);
    Scene.Add(Cabin, 1.17, {.13, 1.66, .54}, Yaw, Metal);
    for (double Side : {-1., 1.})
    {
        Scene.Add(P + Fwd * 2.16 + Right * (Side * .6), .74, {.05, .49, .14}, Yaw, 0xf5eac4);
        Scene.Add(P - Fwd * 2.16 + Right * (Side * .64), .74, {.05, .44, .18}, Yaw, 0xb94d38);
        const FVector2D Wheel = P + Fwd * (Side * 1.39);
        Scene.Add(Wheel, .33, {.66, .66, 1.84}, Yaw, 0x21282a, EShape::Post, false, 220, 90);
        Scene.Add(Wheel, .33, {.39, .39, 1.86}, Yaw, Stone, EShape::Post, false, 160, 90);
    }
    Scene.Add(P - Fwd * 2.17, .62, {.04, .52, .12}, Yaw, Paint);
}

// Local X follows the long facade. The principal entrance faces local +Y.
void Building(FStreet& Scene, FVector2D P, double Yaw, double Width, double Depth, int32 Floors,
              uint32 Color, const TCHAR* Name = nullptr)
{
    const FVector2D Along = FVector2D(1, 0).GetRotated(Yaw), Out(-Along.Y, Along.X);
    const double High = Floors * 3.3, Front = Depth * .5;
    Scene.Add(P, High * .5, {Width, Depth, High}, Yaw, Color, EShape::Box, true, 460);
    Scene.Add(P, High + .22, {Width + 1, Depth + 1, .44}, Yaw, Metal, EShape::Box, false, 460);
    Scene.Add(P + Along * Width * .31, High + 1.1, {4.5, 5, 1.85}, Yaw, Stone);
    Scene.Add(P, .25, {Width + .2, Depth + .2, .5}, Yaw, Metal);
    for (double Side : {-1., 1.})
    {
        const FVector2D Face = P + Out * (Side * Front);
        for (int32 Floor = 0; Floor < Floors; ++Floor)
        {
            const double Z = 1.8 + 3.3 * Floor;
            Scene.Add(Face, Z + 1.44, {Width + .18, .4, .17}, Yaw, Stone);
            const int32 Count = int32(Width / 3.3);
            for (int32 Window = 0; Window < Count; ++Window)
            {
                const double U = Width * ((Window + .5) / Count - .5);
                if (Floor == 0 && Side > 0 && FMath::Abs(U) < 3.5)
                    continue;
                const FVector2D Pos = Face + Along * U;
                const bool Balcony = !Name && Floor > 0 && (Window % 5 == 1 || Window % 5 == 2);
                const double Pane = Name ? 2.92 : 1.86;
                Scene.Add(Pos, Z, {Pane, .26, 1.86}, Yaw, (Floor * 3 + Window) % 9 == 1 ? 0x81939c : Glass);
                Scene.Add(Pos, Z, {.1, .31, 1.86}, Yaw, Cream, EShape::Box, false, 110);
                if (Balcony)
                {
                    Scene.Add(Pos + Out * Side * .56, Z - .98, {3.02, 1.35, .19}, Yaw, Cream);
                    Scene.Add(Pos + Out * Side * 1.19, Z - .48, {3.02, .13, .86}, Yaw, 0x829697);
                }
            }
        }
    }
    const FVector2D Entry = P + Out * Front;
    Scene.Add(Entry, 1.5, {5.2, .32, 3}, Yaw, Glass);
    for (int32 J = -2; J <= 2; ++J)
        Scene.Add(Entry + Along * (1.3 * J), 1.5, {.09, .44, 3}, Yaw, Metal);
    Scene.Add(Entry + Out * 1.65, 3.06, {Name ? 16. : 6., 3.8, .28}, Yaw, Cream);
    if (Name)
    {
        Scene.Add(Entry + Out * 3.44, 3.85, {16, .28, 1.7}, Yaw, Metal);
        Scene.Sign(Entry + Out * 3.62, 3.85, Yaw + 90, 1.62, Name);
        for (double Side : {-1., 1.})
            Scene.Add(Entry + Along * (Side * 6.5) + Out * 2.7, 1.5, {.52, .52, 3}, Yaw, Cream, EShape::Post, true);
    }
    const int32 Variant = FMath::Abs(FMath::RoundToInt(P.X));
    if (Name || Variant % 3 == 0)
    {
        constexpr uint32 Bodies[] = {0x8c4641, 0xd6d4c4, 0x467080, 0x89959c};
        const FVector2D Row = Entry + Out * 8 + Along * 9.5;
        Scene.Add(Row, .005, {10, 7, 1}, Yaw, Asphalt, EShape::Plane);
        for (int32 I = 0; I < 3; ++I)
        {
            const FVector2D Spot = Row + Along * (3. * (I - 1));
            Scene.Add(Spot - Along * 1.5, .009, {.09, 5.4, 1}, Yaw, Paint, EShape::Plane);
            if (I != 1 || Name)
                ParkedCar(Scene, Spot, Yaw + (I == 0 ? -90. : 90.), Bodies[(Variant + I) % 4], I == 2);
        }
        Scene.Add(Row + Along * 4.5, .009, {.09, 5.4, 1}, Yaw, Paint, EShape::Plane);
    }
}

#include "AkademCampus.inl"
#include "AkademEdem.inl"
void Tree(FStreet& Scene, FRandomStream& Rng, FVector2D P, bool Detailed);
#include "AkademCentre.inl"

void Landmarks(FStreet& Scene, TArray<FPlot>& Plots)
{
    BuildCampus(Scene,Plots);
    BuildDorms(Scene,Plots);
    BuildEdem(Scene,Plots);
    BuildScienceHouse({Scene,{-39.563,39.710},-127.55},Plots);
    BuildShoppingCentre({Scene,{332.4,-323.9},-37.3},Plots);
}

void Tree(FStreet& Scene, FRandomStream& Rng, FVector2D P, bool Detailed = false)
{
    const double H = Rng.FRandRange(8., 17.);
    const double Spin = Rng.FRandRange(0., 360.);
    const bool Pine = Rng.FRand() < .6f;
    const double Trunk = H * .026;
    Scene.Add(P, H * .31, {Trunk, Trunk, H * .62}, 0, Pine ? 0x5e493c : 0xccc6ab, EShape::Post, true);
    if (Detailed && !Pine)
    {
        for (int32 I = 0; I < 8; ++I)
            Scene.Add(P, H * (.05 + I * .06), {Trunk + .014, Trunk + .014, Rng.FRandRange(.05, .13)},
                      Spin + 74. * I, 0x675c4f, EShape::Post, false, 75, (I % 2 ? 11. : -7.));
    }
    if (Pine)
    {
        const double Spread = H * Rng.FRandRange(.36, .54);
        for (int32 I = 0; I < 3; ++I)
            Scene.Add(P, H * .606, {Spread * (1. - I * .07), H * .81, 1}, Spin + I * 60.,
                      PineNeedles, EShape::Plane, false, 305, 90.);
    }
    else
    {
        const uint32 Leaf = Rng.FRand() < .73f ? Linden : Ochre;
        // The existing double-sided leaf material contains an alpha-masked branch.
        for (int32 I = 0; I < 6; ++I)
        {
            const double Yaw = Spin + I * 137.5;
            const FVector2D Offset = FVector2D(.079 * H, 0).GetRotated(Yaw);
            Scene.Add(P + Offset, H * (.54 + I * .052), {H * .36, H * .43, 1}, Yaw,
                      Leaf, EShape::Plane, false, 220, 68. + 9. * I);
        }
    }
}

void Garden(FStreet& Scene)
{
    FRandomStream Rng(86315);
    const auto At = [](double X, double Y)
    {
        return FVector2D(364.77, 549.13) + FVector2D(X, Y).GetRotated(-37.345365);
    };
    // The boundary fence is at X=-20.2 and Y=-21 / +10.2. Keep the windows,
    // gate sweep, turning apron and both sight triangles at the street clear.
    for (int32 I = 0; I < 10; ++I)
    {
        Tree(Scene, Rng, At(-25 + Rng.FRandRange(-3., 2.), -28 + I * 5.), true);
        Tree(Scene, Rng, At(-20 + I * 4.9, -25 + Rng.FRandRange(-3., 1.)), true);
        Tree(Scene, Rng, At(-20 + I * 4.9, 16 + Rng.FRandRange(-2., 4.)), true);
    }
    for (double Side : {-1., 1.})
    {
        for (int32 I = 0; I < 4; ++I)
            Tree(Scene, Rng, At(18 + I * 4.1, Side * Rng.FRandRange(5.8, 8.8)), true);
        for (int32 I = 0; I < 27; ++I)
        {
            const double X = Rng.FRandRange(16.8, 32.4);
            const FVector2D P = At(X, Side * Rng.FRandRange(4.3, 8.2));
            const double Scale = Rng.FRandRange(.38, 1.07);
            if (I % 4 == 0)
                Scene.Add(P, Scale * .08, FVector(1., .73, .52) * Scale, I * 33., 0x807668, EShape::Round, false, 80);
            else
            {
                // Anchor the clusters to low, shaded volumes and rotate each
                // sprig outwards instead of crossing two full-height planes.
                Scene.Add(P, Scale * .22, FVector(1.22, .96, .71) * Scale, I * 31.,
                          I % 4 == 1 ? 0x6d5424 : 0x424e26, EShape::Round, false, 80);
                for (int32 Sprig = 0; Sprig < 9; ++Sprig)
                {
                    const double Yaw = I * 17. + Sprig * 137.5;
                    const double Height = .23 + .046 * Sprig;
                    const FVector2D Offset = FVector2D(0, Scale * (.61 - Height * .62)).GetRotated(Yaw);
                    Scene.Add(P + Offset, Scale * Height, FVector(.94, .64, 1.) * Scale, Yaw,
                              I % 4 == 1 ? Ochre : Linden, EShape::Plane, false, 80, 43. + Sprig * 9.);
                }
            }
        }
    }
}

void Populate(FStreet& Scene)
{
    FRandomStream Rng(20981688);
    TArray<FPlot> Plots;
    Landmarks(Scene, Plots);
    constexpr uint32 Facades[] = {0xba8265, 0xa59788, 0xc9bda3, 0xb8b4a7, 0x909b92};
    // Reserve footprints first so a tree from a neighbouring stretch cannot
    // end up inside a later building or in front of the player's garage.
    double Next = 34.;
    for (const auto& Road : Roads())
    {
        const FVector2D A = Road.Start / 100, D = (Road.End - Road.Start) / 100;
        const double Len = D.Size(), Yaw = Heading(D);
        const FVector2D Right(-D.Y / Len, D.X / Len);
        for (; Next < Len; Next += Rng.FRandRange(52., 82.))
        {
            const double Side = Rng.FRand() > .5f ? -1. : 1.;
            const FVector2D P = A + D * (Next / Len) + Right * (Side * Rng.FRandRange(38., 60.));
            if (Occupied(Plots, P, 27) || NearRoad(P, 28))
                continue;
            const double Width = Rng.FRandRange(27., 44.);
            const int32 Floors = Rng.RandRange(3, 6);
            const uint32 Color = Facades[Rng.RandRange(0, 4)];
            Building(Scene, P, Yaw + (Side > 0 ? 180. : 0.), Width, 15, Floors, Color);
            Plots.Add(FPlot{P, 26});
        }
        Next -= Len;
    }

    // Sample the interiors of mixed woodland patches west of НГУ and
    // behind the halls (OSM 48666265, 51189508, 587968226, 91853594).
    // Keep a separate seed so the existing street trees stay put.
    FRandomStream Grove(587968226);
    struct FStand { double North, East, Width, Depth; };
    for (const FStand& Area : {
        FStand{482,-791,89,170}, FStand{571,-691,65,144}, FStand{615,-455,58,63},
        FStand{1301,-415,76,89}, FStand{1377,-474,93,164}, FStand{1483,-420,48,100},
        FStand{1115,-392,73,16}, FStand{1485,-651,72,44}})
    {
        for (double N=0; N<Area.Width; N+=7.5)
            for (double E=0; E<Area.Depth; E+=7.5)
            {
                const FVector2D P(Area.North+N+Grove.FRandRange(-2.,2.),Area.East+E+Grove.FRandRange(-2.,2.));
                if (!Occupied(Plots,P,2.) && !NearRoad(P,5.)) Tree(Scene,Grove,P);
            }
    }
    Next = 5;
    int32 Index = 0;
    for (const auto& Road : Roads())
    {
        const FVector2D A = Road.Start / 100, D = (Road.End - Road.Start) / 100;
        const double Len = D.Size(), Yaw = Heading(D), Half = 1.625 * Road.Lanes;
        const FVector2D Right(-D.Y / Len, D.X / Len);
        for (; Next < Len; Next += 7.5, ++Index)
        {
            const FVector2D Mid = A + D * (Next / Len);
            for (double Side : {-1., 1.})
            {
                if (Index % 5 == (Side > 0 ? 0 : 2))
                {
                    const FVector2D Pole = Mid + Right * (Side * (Half + 3.));
                    if (!Occupied(Plots, Pole, .3) && !NearRoad(Pole, 2.8))
                    {
                        Scene.Add(Pole, 3.7, {.12, .12, 7.4}, 0, Metal, EShape::Post, true);
                        Scene.Add(Pole - Right * Side, 7.35, {.13, 2.1, .1}, Yaw, Metal);
                        Scene.Add(Pole - Right * (Side * 2.), 7.27, {.42, .95, .12}, Yaw, 0xe5dbbb);
                    }
                }
                for (int32 Row = 0; Row < 4; ++Row)
                {
                    const double Offset = Half + (Row == 0 ? Rng.FRandRange(5., 10.) :
                                                  Row == 1 ? Rng.FRandRange(12., 21.) :
                                                  Row == 2 ? Rng.FRandRange(23., 42.) : Rng.FRandRange(46., 88.));
                    const FVector2D P = Mid + Right * (Side * Offset) + D * (Rng.FRandRange(-2.5, 2.5) / Len);
                    if (!Occupied(Plots, P, 1.5) && !NearRoad(P, 4))
                        Tree(Scene, Rng, P);
                }
            }
        }
        Next -= Len;
    }
}

void LayRoads(FStreet& Scene)
{
    // One continuous collision surface including the garage and all junctions.
    // Road markings, paving and turn aprons are visual layers only.
    Scene.Add({1400, 500}, -1, {7200, 5600, 2}, 0, Grass, EShape::Box, true, 0);
    const auto Segments = Roads();
    double Phase = 0;
    for (int32 I = 0; I < Segments.Num(); ++I)
    {
        const auto& Road = Segments[I];
        const FVector2D Start = Road.Start / 100, End = Road.End / 100;
        const FVector2D Dir = (End - Start).GetSafeNormal(), Right(-Dir.Y, Dir.X);
        const FVector2D Mid = (Start + End) * .5;
        const double Len = (End - Start).Size(), Yaw = Heading(Dir);
        const double Width = Road.Lanes * 3.25;
        const bool First = I == 0 || Road.Leg != Segments[I - 1].Leg || Road.Start != Segments[I - 1].End;
        const bool Last = I + 1 == Segments.Num() || Road.Leg != Segments[I + 1].Leg || Road.End != Segments[I + 1].Start;
        Scene.Add(Mid, .004, {Len, Width + 5.6, 1}, Yaw, Paving, EShape::Plane, false, 500);
        Scene.Add(Mid, .009, {Len, Width, 1}, Yaw, Asphalt, EShape::Plane, false, 500);
        // Round caps fill the outside wedge between adjoining sections.
        for (auto Point : {Start, End})
        {
            if (Point == End && !Last)
                continue;
            Scene.Add(Point, .002, {Width + 5.6, Width + 5.6, .004}, 0, Paving, EShape::Post, false, 480);
            Scene.Add(Point, .006, {Width, Width, .006}, 0, Asphalt, EShape::Post, false, 480);
        }
        if (First)
            Phase = 0;
        const double Begin = First ? FMath::Min(9., Len) : 0.;
        const double Stop = Last ? FMath::Max(0., Len - 9.) : Len;
        auto Line = [&](double X1, double X2, double Offset, double Thickness)
        {
            if (X2 > X1)
                Scene.Add(Start + Dir * ((X1 + X2) * .5) + Right * Offset, .014,
                          {X2 - X1, Thickness, 1}, Yaw, Paint, EShape::Plane);
        };
        for (double Side : {-1., 1.})
        {
            Line(Begin, Stop, Side * (Width * .5 - .22), .105);
            if (Road.Lanes == 4)
            {
                Line(Begin, Stop, Side * .12, .09);
                for (double X = -Phase; X < Stop; X += 8)
                    Line(FMath::Max(Begin, X), FMath::Min(Stop, X + 3), Side * 3.25, .12);
            }
        }
        if (Road.Lanes == 2)
            for (double X = -Phase; X < Stop; X += 8)
                Line(FMath::Max(Begin, X), FMath::Min(Stop, X + 3), 0, .12);
        Phase = FMath::Fmod(Phase + Len, 8.);
    }
}

void Crossings(FStreet& Scene)
{
    // Distances follow each leg, including short OSM sections at intersections.
    struct FMarker
    {
        ELeg Leg;
        double Metres;
        const TCHAR* Text;
    };
    const FMarker Markers[] = {
        {ELeg::AB, 24, TEXT("УЛИЦА ИЛЬИЧА")},
        {ELeg::BC, 34, TEXT("УЛИЦА ПИРОГОВА")},
        {ELeg::CD, 35, TEXT("ПР-Т АКАДЕМИКА ЛАВРЕНТЬЕВА")},
        {ELeg::DA, 34, TEXT("МОРСКОЙ ПРОСПЕКТ")},
        {ELeg::DA, 283, TEXT("МОРСКОЙ ПРОСПЕКТ")},
        {ELeg::BD, 38, TEXT("УНИВЕРСИТЕТСКИЙ ПРОСПЕКТ")},
        {ELeg::BD, 430, TEXT("УЛИЦА ТЕРЕШКОВОЙ")},
    };
    for (const auto& Marker : Markers)
    {
        double Distance = Marker.Metres;
        for (const auto& Segment : Roads())
        {
            if (Segment.Leg != Marker.Leg)
                continue;
            const FVector2D Delta = (Segment.End - Segment.Start) / 100;
            if (Delta.Size() < Distance)
            {
                Distance -= Delta.Size();
                continue;
            }
            const FVector2D Dir = Delta.GetSafeNormal(), Right(-Dir.Y, Dir.X);
            const FVector2D P = Segment.Start / 100 + Dir * Distance;
            const double Yaw = Heading(Dir), Half = 1.625 * Segment.Lanes;
            Scene.Add(P, .016, {4.6, 2 * Half, 1}, Yaw, Asphalt, EShape::Plane);
            for (int32 I = 0; I < Segment.Lanes * 4; ++I)
                Scene.Add(P + Right * ((I + .5) * .8125 - Half), .019, {3.6, .43, 1},
                          Yaw, Paint, EShape::Plane);
            const FVector2D Post = P + Right * (Half + 3.) + Dir * 2.5;
            if (!NearRoad(Post, 2.4) && !NearVilla(Post, 3.))
            {
                Scene.Add(Post, 1.65, {.12, .12, 3.3}, 0, Metal, EShape::Post, true);
                Scene.Add(Post, 3.35, {.14, 4.84, .61}, Yaw, 0x195079);
                Scene.Sign(Post - Dir * .09, 3.35, Yaw + 180, FCString::Strlen(Marker.Text)>21 ? .36 : .46, Marker.Text);
            }
            break;
        }
    }
}
}

void Build(UWorld* World)
{
    FStreet Scene(World);
    LayRoads(Scene);
    Crossings(Scene);
    Populate(Scene);
    Garden(Scene);
    Scene.Finish();
}
}
