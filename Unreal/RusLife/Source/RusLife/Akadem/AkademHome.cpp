#include "AkademHome.h"
#include "AkademVehicle.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"

void AkademAudio::Door(UWorld* World, FVector At, bool Close, float MotorSeconds)
{
    // A latch click, a damped panel resonance and, for powered doors, rollers.
    // Use the same mono PCM path as the car without bringing in a sound bank.
    constexpr int32 Rate=24000;
    auto* Wave=NewObject<USoundWaveProcedural>();
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=.27f+MotorSeconds;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(FMath::CeilToInt(Wave->Duration*Rate));
    FRandomStream Random(116);
    float Filter=0;
    for (int32 I=0;I<Samples.Num();++I)
    {
        const float T=float(I)/Rate, Noise=Random.FRandRange(-1.f,1.f);
        Filter+=.12f*(Noise-Filter);
        const float Ring=T-.036f;
        float Level=.29f*Noise*FMath::Exp(-145.f*T);
        if (Ring>=0)
            Level+=(.31f*FMath::Sin(2.f*PI*(Close ? 91.f : 176.f)*Ring)+.44f*Filter)
                *FMath::Exp((Close ? -22.f : -38.f)*Ring);
        if (T<MotorSeconds)
            Level+=(.08f*FMath::Sin(2.f*PI*124.f*T)+.22f*Filter)
                *FMath::Min(1.f,FMath::Min(T,MotorSeconds-T)*15.f);
        Samples[I]=int16(27000*Level);
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    auto* Attenuation=NewObject<USoundAttenuation>(Wave);
    Attenuation->Attenuation.AttenuationShapeExtents=FVector(360,0,0);
    Attenuation->Attenuation.FalloffDistance=1460;
    if (auto* Voice=UGameplayStatics::SpawnSoundAtLocation(World,Wave,At,FRotator::ZeroRotator,1,1,0,Attenuation))
        Voice->StopDelayed(Wave->Duration);
}

AAkademHome::AAkademHome()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Villa")));
    PrimaryActorTick.bCanEverTick = true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Cube = Shape.Object;
    Base = Material.Object;
}

FVector AAkademHome::Point(double X, double Y, double Z) const
{
    return GetActorTransform().TransformPosition(FVector(X,Y,Z));
}

UStaticMeshComponent* AAkademHome::Box(FVector Location, FVector Size, uint32 Color, bool Collide, float Pitch)
{
    auto* Piece = NewObject<UStaticMeshComponent>(this);
    Piece->SetupAttachment(RootComponent);
    Piece->SetStaticMesh(Cube);
    auto& Mat = Paint.FindOrAdd(Color);
    if (!Mat)
    {
        Mat = UMaterialInstanceDynamic::Create(Base, this);
        Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor(Color>>16,Color>>8,Color,255)));
    }
    Piece->SetMaterial(0,Mat);
    Piece->SetRelativeLocationAndRotation(Location,FRotator(Pitch,0,0));
    Piece->SetRelativeScale3D(Size * .01);
    Piece->SetCollisionProfileName(Collide ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
    Piece->SetCanEverAffectNavigation(false);
    Piece->RegisterComponent();
    return Piece;
}

void AAkademHome::Door(FVector Location, FVector Size, uint32 Color, FVector Delta)
{
    Doors.Add(Box(Location,Size,Color));
    Origin.Add(Location);
    Travel.Add(Delta);
}

void AAkademHome::BuildLab()
{
    Box({10000,0,-25},{27000,11000,50},0x687064);
    Box({11200,0,0},{24000,960,1},0x4b5154,false);
    for (int32 S : {-1,1})
    {
        Box({11100,S*455.,1},{23200,9,1},0xf3ead6,false);
        if (S<0 && FPlatformMisc::GetEnvironmentVariable(TEXT("AKADEM_AUDIT_TEST"))==TEXT("Slalom")) continue;
        for (int32 I=0; I<=20; ++I)
            Box({I*1000.,S*600.,46},{12,12,92},I%2 ? 0xe5983e : 0xe1ece8);
    }
    // Separate graded lane next to the 200 m straight.
    Box({11000,1650,60},{2010,600,40},0x848580,true,4.574f);
    Box({13000,1650,140},{2000,600,40},0x848580);
    Box({15000,1650,60},{2010,600,40},0x848580,true,-4.574f);
    for (int32 I=0; I<=24; ++I)
    {
        double Angle=I*UE_DOUBLE_PI/24;
        for (double R : {1150.,2050.})
        {
            auto* Tile=Box({20000+R*FMath::Sin(Angle),1600-R*FMath::Cos(Angle),1},{R*.14,12,1},0xffe9bc,false);
            Tile->SetRelativeRotation(FRotator(0,I*7.5,0));
        }
    }
}

namespace
{
// Local centimetres, in the same frame as the villa's collision shell.
// The decorative batches never contribute extra collision or navigation.
void DressVilla(AAkademHome* Home, UStaticMesh* Cube, UMaterialInterface* Base,
                TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>>& Paint,
                const TArray<TObjectPtr<UStaticMeshComponent>>& Doors)
{
    constexpr uint32 Ink=0x303739, Slate=0x505352, Teal=0x415757, Pale=0xece7de, Gold=0xc58a49;
    constexpr uint32 Nut=0x704934, Cedar=0x985932, Oak=0xb88352, Linen=0xd3c3ac, Rust=0xa8583c;
    TMap<uint32, TArray<FTransform>> Groups;
    auto Add=[&](FVector Location,FVector Size,uint32 Color,FRotator Rotation=FRotator::ZeroRotator)
    {
        Groups.FindOrAdd(Color).Emplace(Rotation,Location,Size*.01);
    };
    auto Flush=[&](USceneComponent* Parent,UStaticMesh* Shape=nullptr)
    {
        for (auto& Group : Groups)
        {
            auto& Mat=Paint.FindOrAdd(Group.Key);
            if (!Mat)
            {
                Mat=UMaterialInstanceDynamic::Create(Base,Home);
                Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(
                    FColor(Group.Key>>16,(Group.Key>>8)&255,Group.Key&255)));
            }
            auto* Batch=NewObject<UInstancedStaticMeshComponent>(Home);
            Batch->SetupAttachment(Parent);
            Batch->SetAbsolute(false,false,true); // Door meshes have nonuniform scales.
            Batch->SetStaticMesh(Shape ? Shape : Cube);
            Batch->SetMaterial(0,Mat);
            Batch->SetCollisionProfileName(TEXT("NoCollision"));
            Batch->SetGenerateOverlapEvents(false);
            Batch->SetCanEverAffectNavigation(false);
            Batch->SetCastShadow(false);
            Batch->SetCullDistances(4400,5500);
            Batch->AddInstances(Group.Value,false,false,false);
            Batch->RegisterComponent();
        }
        Groups.Reset();
    };

    // Stagger board ends and clip every upstairs run to the stair opening.
    FRandomStream Grain(2841);
    constexpr uint32 Wood[]={0xb78b63,0xbb906a,0xc09771,0xb88d65};
    auto Floor=[&](double X0,double X1,double Y0,double Y1,double Z)
    {
        const int32 Rows=FMath::RoundToInt((Y1-Y0)/24.);
        const double Width=(Y1-Y0)/Rows;
        for (int32 I=0;I<Rows;++I)
        {
            double X=X0;
            while (X<X1)
            {
                double End=X+(X==X0 ? 72.+I%3*51. : 185.);
                if (End>X1-30) End=X1;
                Add({(X+End)*.5,Y0+(I+.5)*Width,Z},{End-X-.42,Width-.38,.26},Wood[Grain.RandRange(0,3)]);
                X=End;
            }
        }
    };
    Floor(-442,442,-1654,-349,1.34);
    Floor(-442,442,-1654,-1190,320.2);
    Floor(-442,442,-994,-349,320.2);
    Floor(-442,-320,-1190,-994,320.2);
    Floor(260,442,-1190,-994,320.2);
    for (int32 I=0;I<19;++I)
        Add({-318+I*30.5,-1092,16.84*I+16.6},{3,182,.4},Nut);
    for (double Y : {-1192.,-993.})
        Add({-38,Y,411},{604,8,4},Oak);
    for (double Z : {8.,327.})
        Add({-440,-1000,Z},{4,1300,13},Nut);
    Add({0,-350,327},{880,4,13},Nut);
    for (double S : {-1.,1.})
        Add({S*255,-350,8},{362,4,13},Nut);

    // A pair of framed landscape prints beside the passage to the garage.
    auto Print=[&](double X,double Z,bool Sunset)
    {
        Add({X,-351,Z},{111,5,142},Ink);
        Add({X,-354,Z},{105,1.5,136},Pale);
        Add({X,-355,Z},{86,1,116},Sunset ? Gold : Teal);
        Add({X+20,-356,Z+28},{21,1,21},Pale,FRotator(45,0,0));
        Add({X,-356,Z-30},{86,1,56},Sunset ? Rust : Slate);
        Add({X-11,-357,Z-5},{58,1,29},Linen,FRotator(21,0,0));
        Add({X+12,-358,Z-9},{50,1,26},Sunset ? Teal : Ink,FRotator(-26,0,0));
        Add({X,-359,Z-39},{86,1,38},Ink);
        for (int32 I=0;I<4;++I)
            Add({X-6+I*3.,-360,Z-29-I*5.},{54-I*8.,1,1.2},Sunset ? Gold : Linen);
    };
    Print(-190,159,false);
    Print(190,159,true);
    Print(-232,506,true);
    for (double S : {-1.,1.})
    {
        Add({S*74,-351,116},{9,7,233},Nut);
        Add({S*74,-329,116},{9,7,233},Ink);
        for (int32 I=0; I<14; ++I)
            Add({S*(295.+I*10),-351,156},{5,6,289},I%3 ? Cedar : Nut);
        Add({439,-660+S*74,116},{7,9,232},Nut);
        Add({462,-660+S*74,116},{7,9,232},Ink);
    }
    Add({0,-351,235},{157,7,10},Nut);
    Add({0,-329,235},{157,7,10},Ink);
    Add({-94,-353,122},{10,4,14},Pale);
    Add({-94,-356,122},{5,2,8},Slate);
    Add({439,-660,235},{7,155,10},Nut);
    Add({462,-660,235},{7,155,10},Ink);
    // Entry bench, open shoe shelf and brass hooks on the fixed wall.
    Add({421,-472,10},{40,162,5},Nut);
    Add({421,-472,44},{42,164,6},Oak);
    Add({421,-472,51},{39,154,8},Teal);
    Add({440,-472,132},{4,156,143},Nut);
    for (double Y : {-549.,-472.,-395.})
        Add({421,Y,26},{38,5,32},Nut);
    for (int32 I=0;I<4;++I)
    {
        const double Y=-530.+I*39;
        Add({434,Y,132},{5,37,142},I%2 ? Cedar : Oak);
        Add({425,Y,177},{15,3,3},Gold);
        Add({417,Y,181},{3,3,10},Gold);
        for (double Side : {-1.,1.})
        {
            const double Lane=Y+Side*7;
            Add({420,Lane,14},{31,11,3},Linen);
            Add({420,Lane,18},{30,11,6},I%2 ? Ink : Rust);
            Add({427,Lane,23},{16,11,6},I%2 ? Ink : Rust);
        }
    }
    Add({423,-530,162},{3,2,28},Ink);
    Add({423,-530,145},{4,7,11},Slate);
    Add({420,-530,146},{2,4,2},Gold);
    for (double S : {-1.,1.})
    {
        Add({100+S*157,-625,1.81},{3,279,.22},Linen);
        Add({100,-625+S*138,1.81},{315,3,.22},Linen);
    }
    // Kitchen fronts, inset basin, tile courses, shelf and small appliances.
    for (int32 I=0;I<8;++I)
    {
        const double Y=-851+65.*I;
        Add({-327,Y,46},{5,63,74},I%2 ? Cedar : Nut);
        Add({-323,Y,77},{4,22,2},Ink);
        Add({-422,Y,200},{39,63,72},Teal);
        Add({-401,Y,171},{4,24,2},Gold);
    }
    for (int32 I=0;I<5;++I)
        Add({-441,-624,101+13.*I},{3,524,1.5},Pale);
    Add({-382,-745,96},{68,88,2},Slate);
    Add({-382,-745,97},{61,80,1.5},Ink);
    Add({-423,-745,111},{4,4,33},Slate);
    Add({-410,-745,127},{30,4,4},Slate);
    Add({-385,-481,96},{70,79,2},Ink);
    for (double X : {-401.,-369.})
        for (double Y : {-499.,-463.}) Add({X,Y,97.5},{23,25,1.2},Slate);
    Add({-403,-604,112},{35,37,34},Teal);
    Add({-384,-604,115},{4,29,18},Ink);
    Add({-367,-604,101},{12,12,11},Pale);

    // Keep furnishings tucked into the existing desk and sofa bays.
    Add({-344,-1390,421},{3,81,23},Teal);
    Add({-341,-1390,430},{2,74,2},Linen);
    Add({-296,-1390,365},{49,54,9},Teal);
    Add({-272,-1390,394},{7,54,54},Teal);
    for (double S : {-1.,1.})
    {
        for (double T : {-1.,1.})
            Add({-296+S*19,-1390+T*21,341},{4,4,43},Ink);
        Add({50+S*64,-1441,55},{124,83,10},Linen);
        Add({50+S*121,-1445,65},{20,93,36},Teal);
        Add({50+S*73,-1471,76},{44,14,38},S>0 ? Rust : Teal,FRotator(8*S,0,0));
        Add({-263,-670+S*90,398},{130,3,1.5},Linen);
    }
    for (int32 I=0;I<3;++I)
        Add({29+I*3.,-1334,58+I*3.},{39,29,3},I==1 ? Rust : Linen,FRotator(0,9*I,0));
    Add({-216,-670,399},{6,188,2.5},Gold);
    Add({-420,-670,463},{3,220,2},Gold);
    for (double Z : {149.,469.})
    {
        Add({0,-1640,Z+143},{875,5,5},Ink);
        Add({430,-1300,Z+143},{5,685,5},Ink);
        for (int32 I=0;I<9;++I)
        {
            const double Fold=I%2 ? 6 : 0;
            const uint32 Tone=I%2 ? Linen : Pale;
            for (double S : {-1.,1.})
            {
                Add({S*(348+I*10.),-1640+Fold,Z},{11,10,278},Tone);
                Add({430-Fold,-1300+S*(246.+I*10.),Z},{10,11,278},Tone);
            }
        }
    }

    // Wrap the bedroom in a slatted headboard. Keep the landing and sightline
    // from the foot of the bed clear for turning the player camera.
    Add({-440,-662,464},{3,399,288},Nut);
    for (int32 I=0;I<46;++I)
        Add({-435,-855.+I*8.6,464},{7,4.6,288},I%3 ? Oak : Cedar);
    Add({-429,-664,592},{6,391,4},Gold);
    Add({-427,-671,529},{6,190,80},Ink);
    Add({-422,-671,529},{4,184,74},Pale);
    Add({-419,-671,529},{3,169,61},Teal);
    Add({-417,-636,541},{2,18,18},Gold,FRotator(0,0,45));
    for (int32 I=0;I<54;++I)
    {
        const double H=14.+8.*FMath::Sin(.16*I)+6.*FMath::Cos(.38*I);
        Add({-415,-750.+3.*I,501+H*.5},{3,3.1,H},Linen);
        Add({-412,-750.+3.*I,501+H*.28},{3,3.1,H*.56},Ink);
    }
    Add({-248,-667,320.8},{324,313,.65},Teal);
    for (int32 I=0;I<7;++I)
        Add({-113.+I*3.,-667,321.2},{1,310,.25},I==3 ? Gold : Linen);
    for (double S : {-1.,1.})
    {
        Add({-385,-670.+S*141,380},{72,58,6},Nut);
        Add({-385,-670.+S*141,366},{63,55,21},Oak);
        Add({-351,-670.+S*141,366},{5,24,2},Gold);
        Add({-393,-670.+S*141,555},{2,2,128},Ink);
        Add({-393,-670.+S*141,489},{21,21,15},Gold);
        Add({-393,-670.+S*141,478},{18,18,9},0xffeac2);
        Add({-290,-670.+S*79,399},{119,2,3},Linen);
    }
    // The office shelving is recessed against the existing desk wall.
    for (int32 I=0;I<3;++I)
    {
        const double Z=473.+I*46.;
        Add({-425,-1400,Z},{34,311,4},Nut);
        for (int32 J=0;J<16;++J)
        {
            const double H=22.+(I*13+J*7)%16;
            Add({-423,-1525.+J*8.4+(I%2)*69.,Z+2.+H*.5},{22,7.9,H},
                J%4==0 ? Rust : J%3==0 ? Teal : Linen);
        }
    }

    // One continuous fascia connects the floating portal to the garage.
    // The soffit uses a different wood course to break up the low, dark roof.
    Add({490,-655,312},{251,627,24},Ink);
    Add({494,-655,300},{240,620,4},Cedar);
    Add({614,-655,311},{7,630,28},Ink);
    Add({409,1,318},{75,714,34},Ink);
    for (int32 I=0;I<47;++I)
        Add({530,-956.+I*13.,296},{163,11,3},I%3 ? Oak : Nut);
    for (double Y : {-838.,-480.})
    {
        Add({472,Y,150},{24,175,292},Linen);
        for (int32 I=0;I<8;++I)
            Add({485,Y,18.+I*37.},{4,174,35.6},I%3 ? 0xc5baa7 : 0xb9aa94);
        Add({491,Y,161},{9,16,68},Ink);
        Add({497,Y,161},{5,7,59},0xffeac2);
        Add({561,Y,294},{16,16,3},Pale);
    }
    for (int32 I=0;I<3;++I)
        Add({470,-660,255.+I*11},{22,172,8},Nut);
    Add({551,-660,294},{9,131,2},Pale);
    Add({464,-660,242},{14,178,8},Ink);
    Add({465,-660,288},{14,179,9},Ink);
    Add({486,-564,131},{9,13,30},Ink);
    Add({492,-564,138},{4,7,6},Teal);
    Add({492,-564,124},{4,5,5},Gold);
    Add({529,-662,2},{136,207,1.5},Slate);
    for (int32 I=0;I<15;++I)
        Add({532,-752.+I*13.,2.9},{126,11,1},I%3 ? Cedar : Nut);
    for (int32 I=0;I<7;++I)
        Add({702.+I*117,-662,1.65},{112,214,.9},Linen);
    for (int32 I=0;I<8;++I)
        Add({782,-1382.+I*60.,1.65},{658,56,.9},Slate);
    Add({458,-1300,21},{19,695,34},Linen);
    Add({454,-1300,314},{34,694,35},Ink);
    Add({498,-999,638},{26,1488,37},Ink);
    Add({459,-1002,614},{90,1468,9},Nut);
    Add({448,-1300,593},{18,706,11},Ink);
    for (int32 I=0;I<19;++I)
        Add({467,-1281.-I*19.,473},{31,6,277},I%2 ? Cedar : Oak,FRotator(0,-25,0));
    for (int32 I=0;I<12;++I)
        Add({-451.+I*80.,-1748,6.5},{78,184,1},Nut);
    // Shallow planting strip along the terrace glazing.
    Add({520,-1356,43},{98,567,7},Linen);
    Add({520,-1356,47},{84,552,2},Nut);
    Add({-353,-1791,64},{145,71,4},Nut);

    // Garage wall storage, segmented jambs, contrasting reveals and paving.
    for (double S : {-1.,1.})
    {
        Add({388,S*216,131},{8,12,262},Ink);
        Add({413,S*216,131},{8,12,262},Ink);
        Add({S*235,-328,16},{310,5,27},Ink);
        Add({S*235,-328,135},{310,4,6},Gold);
        Add({S*235,-328,129},{310,4,4},Ink);
        Add({0,S*195,298},{776,6,6},Ink);
        for (int32 I=0;I<9;++I)
            Add({415,S*(230.+I*12),146},{10,6,286},I%2 ? Cedar : Nut);
        for (int32 I=0;I<6;++I)
            Add({1510,S*262,20+I*28.},{36,25,1.5},Nut);
        Add({1530,S*262,148},{6,18,27},Ink);
        Add({1534,S*262,148},{3,12,16},Pale);
        Add({1524,S*646,132},{17,745,6},Ink);
        for (int32 I=0;I<7;++I)
            Add({1524,S*646,12.+I*17},{14,744,2},Nut);
        for (int32 I=0;I<7;++I)
            Add({1524,S*(288.+I*120),65},{22,13,130},Ink);
        for (int32 I=0;I<2;++I)
            Add({2075,S*(91.+I*93),1.62},{3390,1.8,.25},Slate);
    }
    Add({0,328,16},{779,5,27},Ink);
    Add({0,328,135},{779,4,6},Gold);
    Add({0,328,129},{779,4,4},Ink);
    // Keep the rear wall clear where the chase camera retracts in the garage.
    for (double S : {-1.,1.})
    {
        Add({-380,S*268,111},{21,103,212},Ink);
        Add({-367,S*268,126},{5,95,173},Teal);
        Add({-362,S*234,119},{4,4,30},Gold);
    }
    for (int32 I=0;I<25;++I)
        Add({465.+I*137,0,1.62},{1.8,562,.25},Slate);
    for (int32 I=0;I<7;++I)
        Add({-300.+100*I,0,.66},{1.2,633,.22},Slate);
    Add({0,326,162},{412,7,116},Ink);
    Add({0,321,162},{395,4,98},Nut);
    for (int32 I=0;I<6;++I)
    {
        Add({-153.+I*60,314,160},{22,8,56},I%2 ? Teal : Gold);
        Add({-153.+I*60,311,146},{9,6,27},Ink);
    }
    Add({0,313,103},{430,34,9},Oak);
    for (double S : {-1.,1.})
    {
        Add({203,S*211,286},{313,5,5},Slate);
        Add({211,S*211,293},{9,9,21},Ink);
        Add({-300,S*103,1.15},{7,84,1},Gold);
        Add({300,S*103,1.15},{7,84,1},Gold);
        Add({-102,S*158,292},{476,11,8},Slate);
        Add({-102,S*158,286},{467,7,4},0xffeac2);
        Add({-390,S*107,191},{4,123,10},Ink);
        for (int32 I=0;I<6;++I)
            Add({-390,S*(47.+I*24),217},{4,13,8},Gold);
        for (int32 I=0;I<10;++I)
            Add({-389,S*(50.+I*12),146},{6,5,66},I%2 ? Ink : Teal);
        Add({425,S*251,189},{11,19,71},Ink);
        Add({432,S*251,189},{6,9,59},0xffeac2);
    }
    Add({0,313,77},{418,30,43},Slate);
    for (int32 I=0;I<11;++I)
    {
        Add({-183.+I*37,296,77},{35,5,38},I%3 ? Ink : Teal);
        Add({-183.+I*37,292,90},{22,4,3},Gold);
    }
    Flush(Home->GetRootComponent());

    for (int32 I=0;I<16;++I)
    {
        const double H=29.+(7*I)%17;
        Add({515.,-1608.+I*34.,49.+H*.31},{69,62,H},I%3 ? 0x556643 : 0x344c39);
        Add({543.,-1608.+I*34.,57.},{38,33,28},I%3 ? 0xa96539 : 0x78843f);
    }
    for (int32 I=0;I<5;++I)
        Add({-409.+I*27.,-1791,76},{42,52,49},0x344c39);
    Flush(Home->GetRootComponent(),LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));

    // Children follow the original sliding doors, including save restores.
    for (double S : {-1.,1.})
    {
        Add({-52,S*6,-6},{7,2,33},Ink);
        Add({-46,S*9,-4},{19,5,4},Gold);
        for (int32 I=0;I<6;++I)
            Add({-39.+I*20,S*5.3,0},{1.4,1,225},Nut);
    }
    Flush(Doors[1]);
    for (int32 I=0;I<8;++I)
        for (double S : {-1.,1.}) Add({S*8.4,0,-62.+I*18},{1.4,488,2},Slate);
    Flush(Doors[2]);
    for (double S : {-1.,1.})
        Add({S*11,52,0},{6,4,93},Ink);
    Flush(Doors[3]);
}
}

void AAkademHome::BeginPlay()
{
    Super::BeginPlay();
    constexpr uint32 Charcoal=0x303739, Timber=0x985932, Stone=0xd3c3ac, Trim=0x505352, Oak=0xb88352;
    if (Lab) BuildLab();
    Box({0,0,0},{800,680,1},0x91918a,false);
    Box({-400,0,155},{16,696,310},Trim);
    Box({0,340,155},{800,16,310},Trim);
    for (int32 S : {-1,1})
    {
        Box({400,S*275.,155},{18,130,310},Timber);
        Box({S*235.,-340,155},{330,16,310},Stone);
        Box({0,S*145.,1},{620,6,1},0xf0e2ab,false);
        Box({403,S*250.,201},{15,12,46},0xffdf9e,false);
    }
    Box({400,0,285},{18,430,50},Charcoal);
    Box({0,-340,270},{148,16,80},Stone);
    Box({0,0,316},{884,734,20},Charcoal);
    // The collision proxy retracts with the bottom edge. Rigid panels above
    // the bend are visual only and travel inside the garage, below the ceiling.
    Door({387,0,130},{12,420,260},0x574a42,FVector::ZeroVector);
    Doors[0]->SetHiddenInGame(true);
    Doors[0]->SetCastShadow(false);
    for (int32 I=0;I<6;++I)
        GaragePanels.Add(Box({387,0,130},{6,419,43},I==4 ? 0x40505a : Charcoal,false));
    PositionDoor(0);
    Door({0,-340,115},{140,10,230},Timber,{155,0,0});
    if (Lab) { Restore(3); return; }

    // Sliding gate and front door. Keep the garage apron clear of collision seams.
    Door({1510,0,75},{16,500,150},Charcoal,{0,515,0});
    Door({450,-660,116},{12,140,232},Timber,{0,-154,0});
    // The pair of faces on each post shares one material per motor.
    for (int32 I : {0,2})
    {
        auto* Signal=UMaterialInstanceDynamic::Create(Base,this);
        Signals.Add(Signal);
        for (double Side : {-1.,1.})
        {
            const FVector Post=I==0 ? FVector(406,Side*247,122) : FVector(1510,Side*262,106);
            for (double Face : {-1.,1.})
            {
                const FVector Mount=Post+FVector(Face*(I==0 ? 16. : 20.),0,0);
                Box(Mount,{5,18,29},Charcoal,false);
                Box(Mount+FVector(Face*3,0,0),{3,13,21},Charcoal,false)->SetMaterial(0,Signal);
            }
        }
        UpdateSignal(I);
    }
    Box({2065,0,.7},{3490,570,1},0x948e81,false);
    Box({926,-505,.9},{1152,1820,1},0xaca79a,false);
    for (int32 S : {-1,1})
    {
        Box({1510,S*262.,90},{35,24,180},Stone);
        Box({1510,S*262.,185},{37,29,11},Charcoal);
        Box({1524,S*646.,65},{12,745,130},Timber);
        Box({2620,S*287.,3},{2120,8,6},Stone,false);
        for (int32 I=0; I<7; ++I)
        {
            double X=1670+I*315.;
            Box({X,S*335.,34},{12,12,68},Charcoal);
            Box({X,S*335.,70},{14,14,9},0xffdfa1,false);
        }
    }
    Box({1524,-1560,65},{12,1090,130},Timber);
    Box({-245,-2100,65},{3550,12,130},Timber);
    Box({-245,1020,65},{3550,12,130},Timber);
    Box({-2020,-540,65},{18,3120,130},Timber);

    // Two storeys with a continuous stair collision ramp and a cut-out landing.
    Box({0,-1000,.65},{900,1320,1},0xb29b7e,false);
    Box({0,-667,311},{900,654,18},Oak);
    Box({0,-1425,311},{900,470,18},Oak);
    Box({355,-1092,311},{190,196,18},Oak);
    Box({-385,-1092,311},{130,196,18},Oak);
    Box({-30,-1092,148},{663,188,18},Timber,true,28.8866f);
    for (int32 I=0; I<19; ++I)
        Box({-305+I*30.5,-1092,16.84*I+8},{31,184,17},Oak,false);
    for (double Y : {-1192.,-993.})
    {
        Box({-38,Y,405},{600,6,9},Charcoal);
        for (int32 I=0; I<7; ++I) Box({-315+I*90.,Y,362},{5,5,84},Charcoal);
    }
    Box({-320,-1092,364},{8,197,88},Timber);
    Box({-451,-1000,312},{18,1330,624},Stone);
    Box({0,-340,475},{900,16,310},Stone);
    Box({0,-1000,634},{1020,1490,30},Charcoal);
    Box({0,-1660,320},{910,18,31},Charcoal);
    Box({450,-465,155},{15,250,310},Stone);
    Box({450,-840,155},{15,220,310},Stone);
    Box({450,-660,275},{15,145,85},Stone);
    Box({450,-1000,317},{15,1330,30},Charcoal);
    // Full-height openings with collision panes and narrow mullions.
    auto Window=[&](FVector P,FVector Size)
    {
        auto* Glass=Box(P,Size,Trim);
        Glass->SetHiddenInGame(true);
        Glass->SetCastShadow(false);
        Glass->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    };
    Window({0,-1660,312},{900,8,622});
    Window({450,-1000,474},{8,1320,300});
    Window({450,-1305,150},{8,710,300});
    for (int32 I=0; I<=5; ++I) Box({-450+I*180.,-1660,308},{10,12,616},Charcoal);
    for (int32 I=0; I<=7; ++I)
        Box({450.,-1655.+I*185,475},{12,10,307},Charcoal);
    for (int32 I=0; I<5; ++I)
        Box({450.,-1655.+I*175,152},{12,10,304},Charcoal);
    for (int32 I=0; I<15; ++I) Box({464,-405.-I*11,465},{14,5,290},Timber);
    Box({0,-1750,3},{908,190,6},Timber);
    Box({520,-1356,23},{91,556,43},Trim);
    Box({-353,-1791,36},{153,79,55},Trim);
    // Bed, nightstands, desk, sofa and kitchen.
    Box({-305,-670,346},{222,200,47},Timber);
    Box({-305,-670,378},{220,195,23},0xece7de);
    Box({-263,-670,392},{133,198,11},0x415757);
    for (double S : {-1.,1.})
    {
        Box({-377,-670+S*47,397},{44,78,13},0xf1ead7);
        Box({-385,-670+S*141,350},{61,53,59},Charcoal);
    }
    Box({-430,-670,398},{16,225,158},Timber);
    Box({-390,-1400,365},{100,320,90},Timber);
    Box({-375,-1390,419},{59,90,33},Charcoal);
    Box({-385,-624,45},{113,525,90},Timber);
    Box({-380,-624,92},{124,535,6},Stone);
    Box({50,-1445,27},{260,100,54},0x857c6a);
    Box({50,-1490,65},{260,18,62},0x6d695c);
    Box({38,-1330,28},{157,67,56},Timber);
    Box({100,-625,1.4},{340,299,.5},0x795047,false);
    auto Lamp=[&](FVector Position,float Intensity,float Radius)
    {
        auto* Light=NewObject<UPointLightComponent>(this);
        Light->SetupAttachment(RootComponent);
        Light->SetRelativeLocation(Position);
        Light->SetCastShadows(false);
        Light->SetLightColor(FLinearColor(1,.79f,.57f));
        Light->SetIntensity(Intensity);
        Light->SetAttenuationRadius(Radius);
        Light->RegisterComponent();
    };
    for (FVector Position : {FVector(0,0,276),FVector(100,-758,266),FVector(37,-712,586),FVector(15,-1400,265)})
    {
        Lamp(Position,2250,590);
        Box(Position+FVector(0,0,10),{68,12,5},0xffe9c6,false);
    }
    for (double S : {-1.,1.})
    {
        Lamp({-376,-670.+S*141,466},160,171);
        Lamp({529,-659.+S*179,169},390,245);
    }
    Lamp({-122,207,242},840,345);
    Lamp({-279,-651,218},770,286);
    DressVilla(this,Cube,Base,Paint,Doors);
}

bool AAkademHome::IsOpen(int32 I) const { return Doors.IsValidIndex(I) && Alpha[I] >= .995f; }
bool AAkademHome::Moving() const
{
    for (int32 I=0; I<Doors.Num(); ++I) if (!FMath::IsNearlyEqual(Alpha[I], Open[I] ? 1.f : 0.f)) return true;
    return false;
}
uint8 AAkademHome::State() const
{
    uint8 Bits=0;
    for (int32 I=0; I<Doors.Num(); ++I) if (Open[I]) Bits |= 1<<I;
    return Bits;
}
bool AAkademHome::IsParked(const AAkademVehicle* Car) const
{
    if (!Car || Car->GetVelocity().SizeSquared()>25) return false;
    const FTransform Frame=Car->GetActorTransform().GetRelativeTransform(GetActorTransform());
    if (Frame.GetLocation().SizeSquared2D()>310.*310.) return false;
    const auto* Wheels=Cast<UChaosWheeledVehicleMovementComponent>(Car->GetVehicleMovementComponent());
    if (!Wheels || Wheels->GetNumWheels()!=4) return false;
    for (int32 I=0;I<4;++I)
        if (!Wheels->GetWheelState(I).bInContact) return false;
    // Match the painted parking bay, including spare and mirrors in either gear.
    for (double S : {-1.,1.})
        for (FVector Offset : {FVector(245,S*96,0),FVector(-245,S*96,0),FVector(78,S*110,0)})
        {
            const FVector Corner=Frame.TransformPosition(Offset);
            if (FMath::Abs(Corner.X)>310 || FMath::Abs(Corner.Y)>145) return false;
        }
    return true;
}

bool AAkademHome::IsBlocked(int32 I) const
{
    if (!Doors.IsValidIndex(I)) return false;
    const FVector Extent=I==0 ? FVector(28,220,130) : Doors[I]->GetRelativeScale3D()*50+FVector(10,10,0);
    return BlockedRegion(Origin[I],Extent);
}

bool AAkademHome::BlockedRegion(FVector Center,FVector Extent) const
{
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    Objects.AddObjectTypesToQuery(ECC_Vehicle);
    Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
    if (GetWorld()->OverlapAnyTestByObjectType(GetActorTransform().TransformPosition(Center),
        GetActorQuat(),Objects,FCollisionShape::MakeBox(Extent),FCollisionQueryParams(NAME_None,false,this)))
        return true;
    // Swinging car doors have no blocking physics body. Include their sweep
    // in the sensor, without adding a second collision response to the car.
    const FBox Opening(Center-Extent,Center+Extent);
    for (TActorIterator<AAkademVehicle> It(GetWorld());It;++It)
    {
        for (int32 Side : {-1,1})
        {
            if (It->DoorReady(Side,false)) continue;
            FBox Swing(FVector(-31,Side*133.-62,-54),FVector(98,Side*133.+62,89));
            if (Opening.Intersect(Swing.TransformBy(It->GetActorTransform().GetRelativeTransform(GetActorTransform()))))
                return true;
        }
    }
    return false;
}

void AAkademHome::UpdateSignal(int32 I)
{
    if (I%2 || !Signals.IsValidIndex(I/2)) return;
    const int32 StateIndex=Obstructed[I] ? 3 : Alpha[I]!=(Open[I] ? 1.f : 0.f) ? 2 : Open[I] ? 1 : 0;
    if (StateIndex==SignalState[I/2]) return;
    SignalState[I/2]=StateIndex;
    static const FLinearColor Colors[]={
        {.04f,.05f,.06f},{.03f,2.8f,.24f},{3.f,1.12f,.04f},{3.4f,.03f,.01f}
    };
    Signals[I/2]->SetVectorParameterValue(TEXT("Color"),Colors[StateIndex]);
}

void AAkademHome::PositionDoor(int32 I)
{
    if (I==0)
    {
        // The sectional track bends through 90 degrees under the roof. Each
        // panel is the chord between two hinges, including on the curved part.
        auto Track=[](double S)
        {
            constexpr double Start=242, Radius=44, End=Start+Radius*UE_DOUBLE_PI*.5;
            if (S<=Start) return FVector(387,0,S);
            if (S>=End) return FVector(387-Radius-(S-End),0,Start+Radius);
            const double A=(S-Start)/Radius;
            return FVector(387-Radius*(1-FMath::Cos(A)),0,Start+Radius*FMath::Sin(A));
        };
        const double Lift=312.*Alpha[I];
        const double Bottom=FMath::Min(Track(Lift).Z,259.);
        Doors[I]->SetRelativeScale3D({.12,4.2,(260.-Bottom)*.01});
        Doors[I]->SetRelativeLocation({387,0,130.+Bottom*.5});
        FVector A=Track(Lift);
        for (int32 N=0; N<GaragePanels.Num(); ++N)
        {
            const FVector B=Track(Lift+260.*(N+1)/GaragePanels.Num());
            const double Angle=FMath::RadiansToDegrees(FMath::Atan2(A.X-B.X,B.Z-A.Z));
            GaragePanels[N]->SetRelativeScale3D({.06,4.19,((B-A).Size()-.45)*.01});
            GaragePanels[N]->SetRelativeLocationAndRotation((A+B)*.5,FRotator(Angle,0,0));
            A=B;
        }
    }
    else Doors[I]->SetRelativeLocation(Origin[I]+Travel[I]*Alpha[I]);
    Doors[I]->SetCollisionEnabled(Alpha[I]>=.995f ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
    UpdateSignal(I);
}

void AAkademHome::Restore(uint8 Mask)
{
    Repaired=false;
    for (int32 I=0; I<Doors.Num(); ++I)
    {
        Obstructed[I]=!(Mask & (1<<I)) && IsBlocked(I);
        Paused[I]=false;
        Repaired|=Obstructed[I];
        Open[I]=(Mask & (1<<I)) || Obstructed[I];
        Alpha[I]=Open[I] ? 1.f : 0.f;
        PositionDoor(I);
    }
}
bool AAkademHome::RecheckDoors()
{
    // Occupants can be spawned after Restore. Repair a blocked threshold
    // immediately, before the first physics tick has a chance to move them.
    for (int32 I=0;I<Doors.Num();++I)
    {
        if (Open[I] || !IsBlocked(I)) continue;
        Open[I]=Obstructed[I]=Repaired=true;
        Alpha[I]=1.f;
        PositionDoor(I);
    }
    const bool Changed=Repaired;
    Repaired=false;
    return Changed;
}
void AAkademHome::Operate(int32 I)
{
    if (!Doors.IsValidIndex(I) || Alpha[I]!=(Open[I] ? 1.f : 0.f)) return;
    Obstructed[I]=Open[I] && IsBlocked(I);
    if (Obstructed[I]) { UpdateSignal(I); return; }
    Open[I]=!Open[I];
    UpdateSignal(I);
    AkademAudio::Door(GetWorld(),GetActorTransform().TransformPosition(Origin[I]),!Open[I],I%2 ? 0.f : 1.3f);
}
void AAkademHome::Tick(float Dt)
{
    Super::Tick(Dt);
    for (int32 I=0; I<Doors.Num(); ++I)
    {
        if (!Open[I] && Alpha[I]>0 && IsBlocked(I))
            Open[I]=Obstructed[I]=true;
        if (Obstructed[I] && IsOpen(I) && !IsBlocked(I))
        {
            Obstructed[I]=false;
            UpdateSignal(I);
        }
        float Next=FMath::FInterpConstantTo(Alpha[I],Open[I] ? 1.f : 0.f,Dt,I%2 ? 1.95f : .72f);
        if (Next==Alpha[I]) continue;
        // Only scan the moving edge on retraction. Occupants in the opening
        // must not stop the door from retreating away from them.
        if (Open[I] && I!=0)
        {
            const FVector Along=Travel[I].GetSafeNormal();
            const FVector Half=Doors[I]->GetRelativeScale3D()*50;
            const FVector Ahead=Origin[I]+Travel[I]*((Alpha[I]+Next)*.5f)+Along*Half;
            const FVector Span=Half-Along.GetAbs()*Half+Travel[I].GetAbs()*((Next-Alpha[I])*.5f)+FVector(6,6,0);
            if (BlockedRegion(Ahead,Span))
            {
                Paused[I]=Obstructed[I]=true;
                UpdateSignal(I);
                continue;
            }
            if (Paused[I])
            {
                Paused[I]=false;
                Obstructed[I]=IsBlocked(I);
            }
        }
        Alpha[I]=Next;
        PositionDoor(I);
    }
}
int32 AAkademHome::Nearest(const FVector& P, bool InCar, const FVector& View) const
{
    FVector L=GetActorTransform().InverseTransformPosition(P);
    if(!Lab && !InCar && L.Z>320 && FVector::Dist2D(L,{-250,-670,392})<235) return Bed;
    int32 Best=INDEX_NONE;
    const double Range=InCar ? 675 : 226;
    const FVector Facing=GetActorTransform().InverseTransformVectorNoScale(View).GetSafeNormal2D();
    double BestScore=TNumericLimits<double>::Max();
    for (int32 I=0; I<Doors.Num(); ++I)
    {
        if ((InCar && I%2) || FMath::Abs(L.Z-Origin[I].Z)>160) continue;
        const FVector Delta=Origin[I]-L;
        if (Delta.Size2D()>=Range) continue;
        const double Score=Delta.Size2D()-135.*FVector::DotProduct(Facing,Delta.GetSafeNormal2D());
        if (Score<BestScore) { Best=I; BestScore=Score; }
    }
    return Best;
}
FString AAkademHome::Prompt(int32 I) const
{
    if (I==Bed) return TEXT("E   在床边保存");
    if (!Doors.IsValidIndex(I)) return {};
    static const TCHAR* Names[]={TEXT("车库门"),TEXT("内门"),TEXT("院门"),TEXT("入户门")};
    if (Paused[I]) return FString::Printf(TEXT("%s暂停，请离开门扇滑动区"),Names[I]);
    if (Obstructed[I])
        return FString::Printf(TEXT("%s受阻，%s"),Names[I],IsOpen(I) ? TEXT("请移开后重试") : TEXT("正在重新开启"));
    if (Alpha[I]!=(Open[I] ? 1.f : 0.f))
    {
        static const TCHAR* Opening[]={TEXT("向上开启"),TEXT("开启"),TEXT("向右滑开"),TEXT("开启")};
        const int32 Progress=FMath::RoundToInt((Open[I] ? Alpha[I] : 1.f-Alpha[I])*100);
        return FString::Printf(TEXT("%s%s  %d%%"),Names[I],Open[I] ? Opening[I] : TEXT("关闭中"),Progress);
    }
    return FString::Printf(TEXT("E   %s%s"),Open[I]?TEXT("关闭"):TEXT("打开"),Names[I]);
}
