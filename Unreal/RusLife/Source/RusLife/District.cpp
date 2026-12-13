#include "RusGameMode.h"
#include "Performance.h"
#include "RusPerformance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Misc/PackageName.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/LODSyncComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBox.h"
#include "Styling/CoreStyle.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace RS = RusStreet;
static FVector WorldPosition(const RS::Point &P)
{
    return FVector(P.x, P.y, P.z) * 100;
}

ARusAvatar::ARusAvatar()
{
    GetCapsuleComponent()->InitCapsuleSize(31, 90);
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0, 540, 0);
    bUseControllerRotationYaw = false;
    Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Shoulder"));
    Arm->SetupAttachment(RootComponent);
    Arm->SetRelativeLocation(FVector(0, 0, 59));
    Arm->TargetArmLength = 310;
    Arm->SocketOffset = FVector(0, 46, 36);
    Arm->bUsePawnControlRotation = true;
    Arm->bEnableCameraLag = true;
    Arm->CameraLagSpeed = 14;
    Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("StreetCamera"));
    Eye->SetupAttachment(Arm, USpringArmComponent::SocketName);
    Eye->SetFieldOfView(77);
}
ARusGameMode::ARusGameMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = ARusMap::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RoundAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PoleAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasePaint(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Cube = BoxAsset.Object;
    Sphere = RoundAsset.Object;
    Cylinder = PoleAsset.Object;
    Paint = BasePaint.Object;
}
UMaterialInterface *ARusGameMode::Material(uint32 Color)
{
    if (auto *Found = Palette.Find(Color))
        return Found->Get();
    auto *Mat = UMaterialInstanceDynamic::Create(Paint, this);
    Mat->SetVectorParameterValue(
        TEXT("Color"), FLinearColor::FromSRGBColor(FColor(Color >> 16, (Color >> 8) & 255, Color & 255, 255)));
    Palette.Add(Color, Mat);
    return Mat;
}
static AActor *EmptyActor(UWorld *World)
{
    auto *A = World->SpawnActor<AActor>();
    auto *Root = NewObject<USceneComponent>(A);
    A->SetRootComponent(Root);
    Root->RegisterComponent();
    return A;
}
UStaticMeshComponent *ARusGameMode::Shape(AActor *ShapeOwner, UStaticMesh *Model, uint32 Color, FVector Size)
{
    auto *Mesh = NewObject<UStaticMeshComponent>(ShapeOwner);
    Mesh->SetupAttachment(ShapeOwner->GetRootComponent());
    Mesh->SetStaticMesh(Model);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetMaterial(0, Material(Color));
    Mesh->SetRelativeScale3D(Size);
    Mesh->RegisterComponent();
    return Mesh;
}
void ARusGameMode::BuildDistrict()
{
    auto *World = GetWorld();
    Stage = EmptyActor(World);
    auto *Sky = NewObject<USkyAtmosphereComponent>(Stage);
    Sky->SetupAttachment(Stage->GetRootComponent());
    Sky->RegisterComponent();
    Sun = World->SpawnActor<ADirectionalLight>();
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->SetActorRotation(FRotator(-19, 35, 0));
    Sun->GetLightComponent()->SetIntensity(4.2f);
    Sun->GetLightComponent()->SetLightColor(FLinearColor(1, .8f, .58f));
    CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent())->SetAtmosphereSunLight(true);
    auto *Fill = World->SpawnActor<ASkyLight>();
    Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Fill->GetLightComponent()->SetIntensity(1.45f);
    // Broad, shadowless bounce keeps details in the faces and the shaded side of the street.
    for (int i = 0; i < 3; ++i)
    {
        auto *Bounce = World->SpawnActor<ADirectionalLight>();
        auto *Light = CastChecked<UDirectionalLightComponent>(Bounce->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->SetAtmosphereSunLight(false);
        Bounce->SetActorRotation(FRotator(i == 2 ? 36 : -36, 120 * i + 8, 0));
        Light->SetLightColor(i == 2 ? FLinearColor(1, .78f, .59f) : FLinearColor(.68f, .82f, 1));
        Light->SetIntensity(i == 2 ? .65f : 1.32f);
    }
    auto *Mist = World->SpawnActor<AExponentialHeightFog>();
    Mist->GetComponent()->SetFogDensity(.035f);
    auto *Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto *Linden = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Street/M_Linden.M_Linden"));
    auto *Ochre = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Street/M_Ochre.M_Ochre"));
    auto *Asphalt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RusLife/Street/M_Asphalt.M_Asphalt"));
    auto *Paving=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RusLife/Street/M_Paving.M_Paving"));
    RS::Plan Layout;
    TMap<uint64, UInstancedStaticMeshComponent *> Batches;
    for (const auto &Part : Layout.parts)
    {
        const bool Crown = Plane && Linden && Ochre && Part.shape == RS::Shape::Round && Part.size.z > 3;
        bool Blocking = Part.solid || ((Part.size.x >= 399 || Part.size.y >= 399) && Part.location.z < 2);
        uint64 Key = uint64(Part.color) | (uint64(Part.shape) << 32) | (uint64(Blocking) << 36);
        auto *&Batch = Batches.FindOrAdd(Key);
        if (!Batch)
        {
            Batch = NewObject<UInstancedStaticMeshComponent>(Stage);
            Batch->SetupAttachment(Stage->GetRootComponent());
            Batch->SetStaticMesh(Crown ? Plane : Part.shape == RS::Shape::Box     ? Cube.Get()
                                 : Part.shape == RS::Shape::Round ? Sphere.Get()
                                                                  : Cylinder.Get());
            Batch->SetCollisionProfileName(Blocking ? TEXT("BlockAll") : TEXT("NoCollision"));
            auto* Finish = Part.color==0x444d57 ? Asphalt : Part.color==0x928c7f ? Paving : nullptr;
            if (Crown)
                Finish = Part.color == 0x9a8039 || Part.color == 0xb56c2f ? Ochre : Linden;
            Batch->SetMaterial(0, Finish?Finish:Material(Part.color));
            Batch->SetCanEverAffectNavigation(Blocking);
            Batch->SetCullDistances(Crown ? 6500 : 13500, Crown ? 8800 : 18200);
        }
        if (Crown)
        {
            const auto Origin = WorldPosition(Part.location);
            const float Size = Part.size.z * 1.13f;
            for (int Layer = 0; Layer < 3; ++Layer)
            {
                const float Spin = Part.location.x * 33 + Part.location.y * 19 + Layer * 60;
                const FRotator Turn(0, Spin, 73 + Layer * 17);
                Batch->AddInstance(FTransform(Turn, Origin, FVector(Size, Size, 1)));
            }
            continue;
        }
        Batch->AddInstance(
            FTransform(FRotator(0, Part.roll, 0), WorldPosition(Part.location), WorldPosition(Part.size) / 100));
    }
    for (auto &Pair : Batches)
        Pair.Value->RegisterComponent();
    for (const auto &S : Layout.signs)
    {
        auto *Label = NewObject<UWidgetComponent>(Stage);
        Label->SetupAttachment(Stage->GetRootComponent());
        FString Name = UTF8_TO_TCHAR(S.text.c_str());
        Name.ReplaceInline(TEXT("₽"), TEXT("руб."));
        Label->SetDrawSize(FVector2D(1400, 100));
        Label->SetRelativeScale3D(FVector(S.height * 1.24));
        Label->SetBlendMode(EWidgetBlendMode::Transparent);
        Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Label->SetCastShadow(false);
        Label->SetManuallyRedraw(true);
        auto Ink = FLinearColor::FromSRGBColor(FColor(S.color >> 16, (S.color >> 8) & 255, S.color & 255));
        Label->SetSlateWidget(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(STextBlock).Text(FText::FromString(Name)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),49)).ColorAndOpacity(Ink)]);
        Label->SetRelativeLocationAndRotation(WorldPosition(S.location), FRotator(0, S.facing, 0));
        Label->RegisterComponent();
        Label->RequestRenderUpdate();
    }
    for (auto P : Layout.lamps)
    {
        if (FMath::Abs(P.y) > 35)
            continue;
        auto *Bulb = NewObject<UPointLightComponent>(Stage);
        Bulb->SetupAttachment(Stage->GetRootComponent());
        Bulb->SetRelativeLocation(WorldPosition(P));
        Bulb->SetIntensity(3550);
        Bulb->SetLightColor(FLinearColor(1, .65f, .32f));
        Bulb->SetCastShadows(false);
        Bulb->SetAttenuationRadius(555);
        Bulb->SetMaxDrawDistance(3500);
        Bulb->RegisterComponent();
    }
    Door = Shape(Stage, Cube, RS::Wood, {.14, 2, 2.67});
    Door->SetWorldLocation({4400, -300, 133});
    Door->SetCollisionProfileName(TEXT("BlockAll"));
    Parcel = Shape(Stage, Cube, 0xae8351, {.52, .59, .54});
    Parcel->SetWorldLocation({900, 200, 33});
    Suitcase = Shape(Stage, Cube, 0x815137, {.3, .48, .66});
    auto CasePart = [&](UStaticMesh* Mesh, uint32 Color, FVector Size, FVector Offset)
    {
        auto *Part=Shape(Stage,Mesh,Color,Size);
        Part->AttachToComponent(Suitcase,FAttachmentTransformRules::KeepRelativeTransform);
        Part->SetAbsolute(false,false,true);
        Part->SetRelativeLocation(Offset/FVector(.3,.48,.66));
    };
    for (float Y : {-17.f,17.f})
    {
        CasePart(Cube,0x4a352c,{.315,.037,.675},{0,Y,0});
        CasePart(Sphere,0x25262a,{.09,.07,.09},{-10,Y,-33});
        CasePart(Cylinder,0x999b9a,{.019,.019,.32},{10,Y*.55,47});
    }
    CasePart(Cube,0x342923,{.047,.234,.047},{10,0,63});
    CasePart(Cube,0xd4ac6b,{.024,.116,.055},{-15,0,20});
    for (int i = 0; i < 10; i++)
    {
        auto *Car = EmptyActor(World);
        Cars.Add(Car);
        const bool Tram = i == 0;
        Shape(Car, Cube, Tram ? 0x25719c : (i % 2 ? 0xac553b : 0x7d8c88),
              Tram ? FVector(2.4, 14, 2.76) : FVector(1.86, 4, .8))
            ->SetRelativeLocation({0, 0, Tram ? 166. : 66.});
        Shape(Car, Cube, 0x2b394a, Tram ? FVector(2.45, 14.02, 1.16) : FVector(1.74, 2.43, .64))
            ->SetRelativeLocation({0, 0, Tram ? 199. : 136.});
        for (int Side : {-1, 1})
        {
            auto *Wheel = Shape(Car, Cylinder, 0x25292b, {.68, .68, Tram ? 2.49 : 1.92});
            Wheel->SetRelativeLocationAndRotation({0, Side * (Tram ? 502. : 132.), 34}, FRotator(90, 0, 0));
            Shape(Car,Cylinder,0x999b99,{.40,.40,Tram ? 2.51 : 1.94})
                ->SetRelativeLocationAndRotation({0,Side*(Tram ? 502. : 132.),34},FRotator(90,0,0));
            for(int End : {-1,1})
                Shape(Car,Cube,End==(i%2?-1:1) ? 0xffefc5 : 0xba2c21,{.37,.062,.146})
                    ->SetRelativeLocation({Side*(Tram?79.:66.),End*(Tram?702.:202.),Tram?86.:76.});
        }
        if (Tram)
        {
            Shape(Car,Cube,0xd4d8ca,{2.43,14.12,.11})->SetRelativeLocation({0,0,307});
            Shape(Car,Cube,0xe3e3d7,{2.445,14.06,.18})->SetRelativeLocation({0,0,123});
            Shape(Car,Cube,0x23313c,{2.44,14.05,.19})->SetRelativeLocation({0,0,46});
            Shape(Car,Cube,0x596473,{1.87,3.84,.32})->SetRelativeLocation({0,294,323});
            for(int End : {-1,1})
                Shape(Car,Cube,0x212931,{1.68,.07,.45})->SetRelativeLocation({0,End*702.,277});
            for(int Side : {-1,1})
                for(int Y : {-473,63,489})
                {
                    Shape(Car,Cube,0x273945,{.07,1.52,2.28})->SetRelativeLocation({Side*123.,double(Y),152});
                    for(int Step : {-1,1})
                        Shape(Car,Cube,0x4d6876,{.08,.61,1.83})->SetRelativeLocation({Side*125.,Y+Step*35.,159});
                }
            for (int Y = -600; Y <= 600; Y += 200)
                Shape(Car, Cube, RS::Metal, {2.461, .1, 1.28})->SetRelativeLocation({0, double(Y), 200});
            for(int S : {-1,1})
                for(int N : {-1,1})
                    Shape(Car,Cube,RS::Metal,{.044,.055,1.8})
                        ->SetRelativeLocationAndRotation({N*22.,S*67.,432},FRotator(0,0,S*51.));
            Shape(Car,Cube,RS::Metal,{1.96,.112,.061})->SetRelativeLocation({0,0,541});
        }
        else
        {
            Shape(Car,Cube,i%2 ? 0xac553b : 0x7d8c88,{1.75,2.45,.067})->SetRelativeLocation({0,0,169});
            Shape(Car,Cube,RS::Metal,{1.79,.125,.63})->SetRelativeLocation({0,0,136});
            for(int Side : {-1,1})
            {
                Shape(Car,Cube,RS::Metal,{1.89,.088,.13})->SetRelativeLocation({0,Side*200.,44});
                Shape(Car,Cube,0xeadfc2,{.48,.098,.11})->SetRelativeLocation({0,Side*200.,61});
            }
        }
    }
    Fill->GetLightComponent()->RecaptureSky();
}
void ARusGameMode::BuildCast()
{
    auto *FabricBase = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RusLife/Street/M_Fabric.M_Fabric"));
    for(const TCHAR *Name:{TEXT("Idle"),TEXT("Walk"),TEXT("Run")})
    {
        const FString Animation=FString::Printf(TEXT("/Game/RusLife/Motion/%s.%s"),Name,Name);
        Clips.Add(LoadObject<UAnimSequence>(nullptr,*Animation));
    }
    Closeup = GetWorld()->SpawnActor<ACameraActor>();
    Closeup->GetCameraComponent()->SetFieldOfView(50.f);
    for (int i = 0; i < int(std::size(RS::Cast)); i++)
    {
        const auto &Person = RS::Cast[i];
        // Reuse the cooked meshes at reduced detail for the five neighbours.
        static constexpr int32 Archetypes[] = {0,1,2,3,1,2,3,1,0};
        static_assert(std::size(Archetypes)==std::size(RS::Cast));
        const FString Id = UTF8_TO_TCHAR(RS::Cast[Archetypes[i]].id);
        FString Package = TEXT("/Game/RusLife/Cast/BP_") + Id;
        if (!FPackageName::DoesPackageExist(Package))
            Package = TEXT("/Game/MetaHumans/") + Id + TEXT("/BP_") + Id;
        auto *BP = FPackageName::DoesPackageExist(Package)
                       ? LoadClass<AActor>(nullptr, *(Package + TEXT(".BP_") + Id + TEXT("_C")))
                       : nullptr;
        auto *A = BP ? GetWorld()->SpawnActor<AActor>(BP) : nullptr;
        if (!A)
        {
            BP = nullptr;
            A = EmptyActor(GetWorld());
        }
        A->SetActorEnableCollision(false);
        Actors.Add(A);
        Bodies.Add(nullptr);
        Faces.Add(nullptr);
        MotionIndex.Add(-1);
        if(BP)
        {
            if(i >= 4)
                A->SetActorScale3D(FVector(.94 + (i%3)*.041));
            TInlineComponentArray<UMeshComponent*> AllMeshes(A);
            for (auto* Component : AllMeshes)
            {
                for(int Slot=0; Slot<Component->GetNumMaterials(); ++Slot)
                {
                    auto *Fabric=Component->GetMaterial(Slot);
                    if(!Fabric) continue;
                    const FString Name=Fabric->GetName();
                    if (!Name.Contains(TEXT("Garment")) && !Name.Contains(TEXT("M_DG_"))) continue;
                    const auto Dye=Name.Contains(TEXT("Short")) ? 0x2a3443u : Person.coat;
                    if(FabricBase)
                    {
                        auto *Dyed = UMaterialInstanceDynamic::Create(FabricBase,Component);
                        Dyed->SetVectorParameterValue(TEXT("Color"),
                            FLinearColor::FromSRGBColor(FColor(Dye>>16,Dye>>8,Dye,255)));
                        Component->SetMaterial(Slot, Dyed);
                    }
                    // MetaHuman Creator can bake the default outfit twice when
                    // the preset already includes it. Avoid overlapping cloth.
                    if(Name.Contains(TEXT("Garment_None_1")))
                        Component->SetHiddenInGame(true);
                }
            }
            TInlineComponentArray<USkeletalMeshComponent*> Meshes(A);
            USkeletalMeshComponent* Face=nullptr;
            for(auto* Component:Meshes)
            {
                if(Component->GetName().Contains(TEXT("Face")))Face=Component;
                else if(Component->GetName().Contains(TEXT("Body")))Bodies[i]=Component;
            }
            UE_LOG(LogTemp,Display,TEXT("RUS_ACTOR %d %s body=%s face=%s"),i,*Id,*GetNameSafe(Bodies[i].Get()),*GetNameSafe(Face));
            if(Face&&Bodies[i])
            {
                Dress(i);
                Bodies[i]->SetAnimInstanceClass(URusBodyPose::StaticClass());
                Face->AddTickPrerequisiteComponent(Bodies[i]);
                Face->SetAnimInstanceClass(URusSpeechPose::StaticClass());
                Faces[i]=Cast<URusSpeechPose>(Face->GetAnimInstance());
                if(Faces[i])Faces[i]->Body=Bodies[i];
            }
        }
        Rigs.AddDefaulted();
        Goals.Add(WorldPosition(Person.home));
        A->SetActorLocation(Goals.Last());
        if (!BP)
        {
            RS::Performance Pose(i, 0, 0, 0, 0, 0, false, false, false, false);
            for (auto &Piece : Pose.pieces)
                Rigs.Last().Add(Shape(A, Sphere, Piece.color, FVector::OneVector));
        }
    }
}
void ARusGameMode::Animate(float DeltaSeconds)
{
    if (!Walker || !City.IsValid())
        return;
    const float Speed = Walker->GetVelocity().Size2D() / 300;
    Stride += DeltaSeconds * Speed * 8;
    const bool HasBox = City->GetBoolField(TEXT("carrying")), Sitting = City->GetBoolField(TEXT("seat"));
    const FVector Feet =
        Walker->GetActorLocation() - FVector(0, 0, Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const bool Dropped = City->GetBoolField(TEXT("dropped"));
    const auto Rotation=Walker->GetActorRotation();
    Suitcase->SetWorldLocationAndRotation(Dropped || HasBox ? FVector(Dropped ? 4660 : 845, Dropped ? -145 : 210, 38)
                                       : Feet + Rotation.RotateVector({-40, 38, 38}),
                                       Dropped || HasBox ? FRotator::ZeroRotator : FRotator(-19,Rotation.Yaw,0));
    Parcel->SetWorldLocationAndRotation(HasBox ? Feet + Rotation.RotateVector({45, 0, 114})
                             : State->GetStringField(TEXT("cargo")) == TEXT("done") ? FVector(1520, -2280, 27)
                                                                                    : FVector(900, 200, 27),
                             HasBox ? Rotation : FRotator::ZeroRotator);
    for (int i = 0; i < Cars.Num(); i++)
        Cars[i]->SetActorLocation(WorldPosition(RS::Traffic(i, Elapsed)));
    for (int i = 0; i < Actors.Num(); i++)
    {
        auto *A = Actors[i].Get();
        FVector Target = i ? Goals[i] : Feet;
        const bool Patrol = i >= 4 && i != 6 && FVector::Dist2D(Feet,Target)>510;
        const double Trail=FMath::Sin(Elapsed*.50+i*1.8);
        if(Patrol)Target.Y+=Trail*(i==5?87:170);
        const auto PreviousPosition=A->GetActorLocation();
        FVector Here = i ? FMath::VInterpConstantTo(A->GetActorLocation(), Target, DeltaSeconds, 130) : Target;
        if (i > 0 && FirstSync)
            Here = Target;
        const double Distance = FVector::Dist(Here, Feet);
        FRotator Heading = i ? FRotator(0, i == 1 ? 90 : -90, 0) : Walker->GetActorRotation();
        const float Moving=i?float(FVector::Dist2D(Here,PreviousPosition)/FMath::Max(.001f,DeltaSeconds)):Speed*300;
        if(i&&Moving>12)Heading.Yaw=(Here-PreviousPosition).Rotation().Yaw;
        if (i && Distance < 430)
            Heading.Yaw = (Feet - Here).Rotation().Yaw;
        // MetaHuman's mesh faces local +Y, while the walking capsule faces +X.
        if(Bodies[i]) Heading.Yaw-=90;
        A->SetActorLocationAndRotation(Here, Heading);
        A->SetActorHiddenInGame((!i && (Partner || Sitting)) || Distance > 5500);
        if (Distance > 5500)
            continue;
        float Open = 0, Round = 0;
        if (i == Partner && i && SpeechStart > 0)
        {
            const float At = (Elapsed - SpeechStart) * VoiceRate;
            for (const FVector &C : Mouth)
            {
                if (C.X > At)
                    break;
                Open = C.Y;
                Round = C.Z;
            }
            if (!Mouth.IsEmpty() && At > Mouth.Last().X + .14f)
                Open = Round = 0;
        }
        if (Rigs[i].IsEmpty())
        {
            if(auto* Sync=A->FindComponentByClass<ULODSyncComponent>())
                Sync->ForcedLOD = i == Partner && i ? 0 : !i ? 2 : Distance<480 ? 2 : Distance<1250 ? 4 : 6;
            auto* Body=Bodies[i].Get();
            auto* Pose=Body ? Cast<URusBodyPose>(Body->GetAnimInstance()) : nullptr;
            int32 Motion=Moving>365 ? 2 : Moving>20 ? 1 : 0;
            if(Pose && Clips[Motion] && MotionIndex[i]!=Motion)
            {
                Pose->SetAnimationAsset(Clips[Motion],true);
                Pose->SetPlaying(true);
                if(i&&Motion==0)Pose->SetPosition(Clips[0]->GetPlayLength()*FMath::Frac(i*.218f),false);
                MotionIndex[i]=Motion;
            }
            if(Pose)
            {
                if(Motion==1)Pose->SetPlayRate(FMath::Clamp(Moving/170.f,.54f,1.52f));
                for(int Side=0;Side<2;Side++)
                {
                    FVector Goal=FVector::ZeroVector;
                    bool Active=true;
                    if(!i && HasBox) Goal={Side ? -30. : 30.,33,101};
                    else if(!i && !Dropped && Side) Goal={-38,-11,96};
                    else if(i && i==Partner && Pointing && Side && Elapsed-ChatTime<2.6f)
                        Goal={-49,39,149};
                    else if(i && i==Partner && SpeechStart>0 && !Side)
                        Goal={26,31+3*FMath::Sin(Elapsed*3.),107+6*FMath::Sin(Elapsed*4.)};
                    else if(i==1 && !Partner && FMath::Fmod(Elapsed,9.f)<2.2f)
                        Goal={Side ? -18. : 17.,37,114+4*FMath::Sin(Elapsed*4.)};
                    else if(i==3 && !Partner && Side && FMath::Fmod(Elapsed,14.f)<2.f)
                        Goal={-14,2,149};
                    else Active=false;
                    if(Active)Pose->Hands[Side]=Goal;
                    Pose->Reach[Side]=FMath::FInterpTo(Pose->Reach[Side],Active?1.f:0.f,DeltaSeconds,7);
                }
            }
            if(auto* Face=Faces[i].Get())
            {
                float Cycle=FMath::Fmod(Elapsed+i*.63f,3.83f);
                Face->Blink=FMath::Clamp(1.f-FMath::Abs(Cycle-.086f)*12.f,0.f,1.f);
                Face->Jaw=FMath::FInterpTo(Face->Jaw,Open,DeltaSeconds,22);
                Face->Funnel=FMath::FInterpTo(Face->Funnel,Round,DeltaSeconds,16);
                Face->Eye=.056f*FMath::Sin(i+Elapsed*1.41f);
                Face->Smile=(i==Partner&&i>0)?.15f:.04f;
            }
            continue;
        }
        RS::Performance Pose(i, Elapsed, i?Elapsed*6+i:Stride, i ? FMath::Min(Moving/125,1.f) : Speed, Open, Round,
                             i && i == Partner && Pointing && Elapsed - ChatTime < 3, !i && HasBox, !i && Sitting,
                             false);
        for (int k = 0; k < Rigs[i].Num(); k++)
        {
            auto *Mesh = Rigs[i][k];
            if (k >= int(Pose.pieces.size()))
            {
                Mesh->SetVisibility(false);
                continue;
            }
            const auto &Piece = Pose.pieces[k];
            FVector Start = WorldPosition(Piece.a), End = WorldPosition(Piece.b);
            Mesh->SetVisibility(true);
            Mesh->SetRelativeTransform(
                FTransform(FQuat::FindBetweenNormals(FVector::UpVector, (End - Start).GetSafeNormal()), (Start + End) * .5,
                           FVector(Piece.width, Piece.depth, FVector::Distance(End, Start) * .0106)));
            Mesh->SetMaterial(0, Material(Piece.color));
        }
    }
    FirstSync = false;
}
