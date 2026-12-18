#include "AkademVehicle.h"

#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

#if WITH_EDITOR
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "ReferenceSkeleton.h"
#include "StaticToSkeletalMeshConverter.h"
#include "UObject/Package.h"
#endif

namespace
{
constexpr TCHAR VehiclePath[] = TEXT("/Game/RusLife/Akadem/Vehicles/");
constexpr TCHAR ChassisName[] = TEXT("SKM_AkademChassis");
const FName WheelBones[] = {TEXT("Wheel_FL"), TEXT("Wheel_FR"), TEXT("Wheel_RL"), TEXT("Wheel_RR")};
const FVector Hubs[] = {{144.5, -84, -58}, {144.5, 84, -58}, {-144.5, -84, -58}, {-144.5, 84, -58}};
}

#if WITH_EDITOR
// Build an invisible physics carrier with the same pivots as the visible body.
// The only rigid body is the chassis. Chaos handles tyre contacts separately.
TArray<UObject*> AAkademVehicle::CreateChassisAssets()
{
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube)
        return {};
    const FString Base(VehiclePath);
    const TCHAR* SkeletonName = TEXT("SK_AkademChassis");
    const TCHAR* BodyName = TEXT("PA_AkademChassis");
    for (const TCHAR* Name : {SkeletonName, BodyName, ChassisName})
        if (FPackageName::DoesPackageExist(Base + Name))
            return {};
    constexpr EObjectFlags Flags = RF_Public | RF_Standalone | RF_Transactional;
    auto* Skeleton = NewObject<USkeleton>(CreatePackage(*(Base + SkeletonName)), SkeletonName, Flags);
    if (!FStaticToSkeletalMeshConverter::InitializeSkeletonFromStaticMesh(Skeleton, Cube, FVector(0.5)))
        return {};
    {
        FReferenceSkeletonModifier Modify(Skeleton);
        for (int32 I = 0; I < 4; ++I)
            Modify.Add(FMeshBoneInfo(WheelBones[I], WheelBones[I].ToString(), 0), FTransform(Hubs[I]));
    }
    auto* Mesh = NewObject<USkeletalMesh>(CreatePackage(*(Base + ChassisName)), ChassisName, Flags);
    Mesh->SetSkeleton(Skeleton);
    if (!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromStaticMesh(Mesh, Cube, Skeleton->GetReferenceSkeleton()))
        return {};
    Skeleton->MergeAllBonesToBoneTree(Mesh, false);
    auto* Physics = NewObject<UPhysicsAsset>(CreatePackage(*(Base + BodyName)), BodyName, Flags);
    auto* Chassis = NewObject<USkeletalBodySetup>(Physics, NAME_None, RF_Transactional);
    Chassis->BoneName = Skeleton->GetReferenceSkeleton().GetBoneName(0);
    auto Hull = [Chassis](FVector Center, FVector Size)
    {
        FKBoxElem Box(Size.X, Size.Y, Size.Z);
        Box.Center = Center;
        Chassis->AggGeom.BoxElems.Add(Box);
    };
    Hull({10, 0, -20}, {462, 192, 100});
    Hull({-61, 0, 62}, {302, 176, 64});
    Hull({-232, 0, 11}, {24, 80, 80});
    Physics->SkeletalBodySetups.Add(Chassis);
    Physics->UpdateBodySetupIndexMap();
    Physics->UpdateBoundsBodiesArray();
    Mesh->SetPhysicsAsset(Physics);
    TArray<UObject*> Assets = {Skeleton, Physics, Mesh};
    for (UObject* Asset : Assets)
    {
        FAssetRegistryModule::AssetCreated(Asset);
        Asset->MarkPackageDirty();
    }
    return Assets;
}
#endif

UAkademFrontWheel::UAkademFrontWheel(const FObjectInitializer& Init) : Super(Init)
{
    AxleType = EAxleType::Front;
    WheelRadius = 42;
    WheelWidth = 28;
    WheelMass = 34;
    bAffectedByEngine = bAffectedBySteering = bAffectedByBrake = true;
    bABSEnabled = bTractionControlEnabled = true;
    MaxSteerAngle = 35;
    MaxBrakeTorque = 2400;
    FrictionForceMultiplier = 1.65f;
    SuspensionMaxRaise = 14;
    SuspensionMaxDrop = 10;
    SpringRate = 660;
    SuspensionDampingRatio = 0.65f;
    RollbarScaling = 0.28f;
}

UAkademRearWheel::UAkademRearWheel(const FObjectInitializer& Init) : Super(Init)
{
    AxleType = EAxleType::Rear;
    bAffectedBySteering = false;
    MaxSteerAngle = 0;
    bAffectedByHandbrake = true;
    MaxBrakeTorque = 1850;
    MaxHandBrakeTorque = 4200;
}

AAkademVehicle::AAkademVehicle(const FObjectInitializer& Init) : Super(Init)
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    const FString Path = FString(VehiclePath) + ChassisName;
    // The editor loads the class before the asset production script can run.
    if (FPackageName::DoesPackageExist(Path))
        GetMesh()->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, *(Path + TEXT(".") + ChassisName)));
    GetMesh()->SetVisibility(false);
    GetMesh()->SetSimulatePhysics(true);
    auto* Movement = CastChecked<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent());
    Movement->Mass = 2600;
    Movement->ChassisHeight = Movement->ChassisWidth = 200;
    Movement->bEnableCenterOfMassOverride = true;
    Movement->CenterOfMassOverride = FVector(8, 0, -22);
    Movement->bReverseAsBrake = false;
    // A parked car has no controller and must retain braking authority.
    Movement->SetRequiresControllerForInputs(false);
    Movement->WheelSetups.SetNum(4);
    for (int32 I = 0; I < 4; ++I)
    {
        Movement->WheelSetups[I].WheelClass = I < 2 ? UAkademFrontWheel::StaticClass() : UAkademRearWheel::StaticClass();
        Movement->WheelSetups[I].BoneName = WheelBones[I];
    }
    Movement->DifferentialSetup.DifferentialType = EVehicleDifferential::AllWheelDrive;
    Movement->DifferentialSetup.FrontRearSplit = 0.6f;
    auto& Engine = Movement->EngineSetup;
    Engine.MaxTorque = 800;
    Engine.MaxRPM = 6500;
    Engine.EngineIdleRPM = 800;
    auto* Torque = Engine.TorqueCurve.GetRichCurve();
    Torque->AddKey(0, 0.38f);
    Torque->AddKey(900, 0.55f);
    Torque->AddKey(2500, 1);
    Torque->AddKey(4700, 1);
    Torque->AddKey(6500, 0.74f);
    auto& Transmission = Movement->TransmissionSetup;
    Transmission.bUseAutomaticGears = true;
    Transmission.bUseAutoReverse = false;
    Transmission.ChangeUpRPM = 5600;
    Transmission.ChangeDownRPM = 2200;
    Transmission.GearChangeTime = 0.22f;
    Transmission.FinalRatio = 3.45f;
    Transmission.ForwardGearRatios = {4.7f, 3.1f, 2.1f, 1.7f, 1.4f, 1, 0.86f, 0.72f, 0.6f};
    Transmission.ReverseGearRatios = {4.2f};
    Movement->SteeringSetup.SteeringType = ESteeringType::Ackermann;
    auto* Steering = Movement->SteeringSetup.SteeringCurve.GetRichCurve();
    Steering->Reset();
    Steering->AddKey(0, 1);
    Steering->AddKey(37.28f, 0.55f); // Steering curve takes mph, 60 km/h.
    Steering->AddKey(75, 0.23f);
    Steering->AddKey(145, 0.12f);
    Movement->ThrottleInputRate.RiseRate = 2.4f;
    Movement->ThrottleInputRate.FallRate = 8;
    Movement->SteeringInputRate.RiseRate = 2.3f;
    Movement->SteeringInputRate.FallRate = 4;

    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("ChaseArm"));
    Boom->SetupAttachment(GetMesh());
    // Keep the rear tyres and bumper visible below the spare in the 16:9 chase view.
    Boom->TargetArmLength = 730;
    Boom->TargetOffset = FVector(0, 0, 32);
    Boom->bUsePawnControlRotation = true;
    Boom->bInheritRoll = false;
    Boom->bEnableCameraLag = true;
    Boom->CameraLagSpeed = 13;
    Boom->CameraLagMaxDistance = 45;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
    Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
    Camera->SetFieldOfView(76);

    EngineVoice = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineVoice"));
    EngineVoice->SetupAttachment(GetMesh());
    EngineVoice->SetRelativeLocation(FVector(105, 0, 0));
    EngineVoice->bAutoActivate = false;
    EngineVoice->bOverrideAttenuation = true;
    EngineVoice->AttenuationOverrides.AttenuationShapeExtents = FVector(800, 0, 0);
    EngineVoice->AttenuationOverrides.FalloffDistance = 3200;
}

void AAkademVehicle::BeginPlay()
{
    Super::BeginPlay();
    if (!GetMesh()->GetSkeletalMeshAsset())
        UE_LOG(LogTemp, Error, TEXT("AKADEM_VEHICLE missing chassis. Run tools/Akadem-Vehicle.py before cooking."));
    BuildBody();
    Park();
}

float AAkademVehicle::SpeedKmh() const
{
    return GetVehicleMovementComponent()->GetForwardSpeed() * 0.036f;
}

void AAkademVehicle::SetIgnition(bool bOn)
{
    if (bRunning != bOn)
    {
        bRunning = bOn;
        IgnitionAge = 0;
        if (bOn)
        {
            // A fresh stream avoids replaying queued PCM after a fast restart.
            EngineWave = NewObject<USoundWaveProcedural>(this);
            EngineWave->SetSampleRate(24000);
            EngineWave->NumChannels = 1;
            EngineWave->Duration = INDEFINITELY_LOOPING_DURATION;
            EngineVoice->SetSound(EngineWave);
            UpdateSound(800, 0, 0, false);
            EngineVoice->Play();
        }
    }
    auto* Movement = GetVehicleMovementComponent();
    Movement->SetParked(!bOn);
    Movement->SetTargetGear(bOn ? (bReversing ? -1 : 1) : 0, true);
    Movement->SetThrottleInput(0);
    Movement->SetHandbrakeInput(!bOn);
    Movement->SetBrakeInput(bOn ? 0 : 1);
    RefreshLamps();
}

void AAkademVehicle::Park()
{
    bBraking = bReversing = false;
    GetVehicleMovementComponent()->SetSteeringInput(0);
    SetIgnition(false);
}

void AAkademVehicle::SetReverse(bool bReverse)
{
    if (GetVelocity().Size2D() > 100.0 / 3.6)
        return;
    bReversing = bReverse;
    if (bRunning)
        GetVehicleMovementComponent()->SetTargetGear(bReverse ? -1 : 1, true);
    RefreshLamps();
}

void AAkademVehicle::Drive(float Throttle, float Brake, float Steering, bool bHandbrake)
{
    auto* Movement = GetVehicleMovementComponent();
    const float ReverseSpeed = bReversing ? -SpeedKmh() : 0;
    if (bReversing)
    {
        Throttle *= FMath::Clamp((15.f - ReverseSpeed) / 5.f, 0.f, 0.55f);
        Brake = FMath::Max(Brake, FMath::Clamp((ReverseSpeed - 15) * 0.25f, 0.f, 1.f));
    }
    Movement->SetThrottleInput((!bRunning || Brake > 0 || bHandbrake) ? 0 : Throttle);
    Movement->SetBrakeInput(bRunning ? Brake : 1);
    Movement->SetHandbrakeInput(!bRunning || bHandbrake);
    Movement->SetSteeringInput(Steering);
    if (bBraking != (Brake > 0))
    {
        bBraking = Brake > 0;
        RefreshLamps();
    }
}

void AAkademVehicle::SetLights(bool bOn)
{
    bLampsOn = bOn;
    RefreshLamps();
}

void AAkademVehicle::SetDoorOpen(int32 Side, bool Open)
{
    if (Side != 0)
    {
        DoorTarget[Side > 0 ? 1 : 0] = Open;
        return;
    }
    // Recovery and a fresh spawn have no animated transition to resume.
    for (int32 I = 0; I < 2; ++I)
    {
        DoorTarget[I] = false;
        DoorProgress[I] = 0;
        if (FrontDoors[I]) FrontDoors[I]->SetRelativeRotation(FRotator::ZeroRotator);
    }
}

bool AAkademVehicle::DoorReady(int32 Side, bool Open) const
{
    if (Side == 0) return DoorReady(-1, Open) && DoorReady(1, Open);
    const int32 I = Side > 0 ? 1 : 0;
    return DoorTarget[I] == Open && DoorProgress[I] == (Open ? 1.f : 0.f);
}

void AAkademVehicle::RefreshLamps()
{
    if (Instruments)
        Instruments->SetScalarParameterValue(TEXT("Glow"), bRunning ? 1.6f : 0.f);
    for (const auto& Beam : Beams)
        Beam->SetVisibility(bLampsOn);
    if (Headlamps)
        Headlamps->SetScalarParameterValue(TEXT("Glow"), bLampsOn ? 5.f : 0.f);
    if (RearLamps)
        RearLamps->SetScalarParameterValue(TEXT("Glow"), bBraking ? 12.f : (bLampsOn ? 2.5f : 0.f));
    if (BrakeLamp)
        BrakeLamp->SetScalarParameterValue(TEXT("Glow"), bBraking ? 12.f : 0.f);
    if (ReverseLamps)
        ReverseLamps->SetScalarParameterValue(TEXT("Glow"), bRunning && bReversing ? 4.f : 0.f);
}

// Mono, 24 kHz PCM, matching the project's existing procedural audio path.
// A four-stroke V8 fires four times per crank revolution. Keep phase continuous
// across changing rpm and smooth the throttle and contact noise per sample.
void AAkademVehicle::UpdateSound(float Rpm, float Throttle, float Contact, bool bSkidding)
{
    if (!bRunning && IgnitionAge > 0.55f)
    {
        if (EngineVoice->IsPlaying())
            EngineVoice->Stop();
        return;
    }
    constexpr float Dt = 1.f / 24000.f;
    const float Speed = FMath::Abs(SpeedKmh());
    const float Road = Contact * FMath::Clamp(Speed / 90.f, 0.f, 1.f);
    const float Skid = bSkidding ? FMath::Clamp(Speed / 30.f, 0.f, 1.f) : 0;
    // Three blocks cover typical 30 Hz frames plus mixer scheduling jitter.
    for (int32 Block = 0; Block < 3 && EngineWave->GetAvailableAudioByteCount() < 4608; ++Block)
    {
        int16 Samples[768];
        for (int16& Sample : Samples)
        {
            IgnitionAge += Dt;
            const float Crank = bRunning ? FMath::Max(0.f, 1.f - IgnitionAge * 4.f) : 0.f;
            const float Target = bRunning ? FMath::Max(800.f, Rpm) + 450.f * Crank : 0.f;
            Revs += (Target - Revs) * 0.00075f;
            Load += (Throttle - Load) * 0.0007f;
            EngineGain += ((bRunning ? 1.f : 0.f) - EngineGain) * (bRunning ? 0.002f : 0.00062f);
            RoadGain += (Road - RoadGain) * 0.001f;
            SkidGain += (Skid - SkidGain) * 0.002f;
            const float White = 2.f * Noise.FRand() - 1.f;
            LowNoise += (White - LowNoise) * 0.032f;
            HighNoise += (White - HighNoise) * 0.36f;
            Phase += 2.f * UE_PI * Dt * (Revs / 60.f) * (1.f + LowNoise * 0.035f);
            if (Phase >= 2.f * UE_PI)
                Phase -= 2.f * UE_PI;
            const float Firing = FMath::Sin(4.f * Phase) + 0.40f * FMath::Sin(8.f * Phase)
                + 0.22f * FMath::Sin(12.f * Phase) + 0.36f * FMath::Sin(2.f * Phase);
            const float Engine = (0.07f + 0.09f * Load + 0.065f * Crank)
                * (Firing + 1.1f * LowNoise + (Crank + 0.13f * Load) * HighNoise);
            const float Rubber = RoadGain * (0.25f * LowNoise + 0.08f * HighNoise)
                + SkidGain * (HighNoise - LowNoise) * 0.25f;
            Sample = int16(32767.f * FMath::Clamp(EngineGain * Engine + Rubber, -0.94f, 0.94f));
        }
        EngineWave->QueueAudio(reinterpret_cast<const uint8*>(Samples), sizeof(Samples));
    }
}

void AAkademVehicle::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    for (int32 I = 0; I < 2; ++I)
    {
        const float Target = DoorTarget[I] ? 1.f : 0.f;
        float& T = DoorProgress[I];
        if (T == Target) continue;
        T = FMath::FInterpConstantTo(T, Target, DeltaSeconds, 1.f / .35f);
        const float Swing = T * T * (3.f - 2.f * T);
        if (FrontDoors[I])
            FrontDoors[I]->SetRelativeRotation(FRotator(0, (I ? -65. : 65.) * Swing, 0));
    }
    auto* Movement = CastChecked<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent());
    if (Movement->PhysicsVehicleOutput() && Movement->Wheels.Num() == 4 && Tyres.Num() == 4)
    {
        int32 Grounded = 0;
        bool bSkidding = false;
        for (int32 I = 0; I < 4; ++I)
        {
            const auto* Wheel = Movement->Wheels[I].Get();
            const FVector Hub = Hubs[I] - Wheel->GetSuspensionAxis() * Wheel->GetSuspensionOffset();
            Tyres[I]->SetRelativeLocationAndRotation(Hub, FRotator(Wheel->GetRotationAngle(), Wheel->GetSteerAngle(), 0));
            const auto& State = Movement->GetWheelState(I);
            if (State.bInContact)
            {
                ++Grounded;
                bSkidding |= State.bIsSkidding || State.bIsSlipping;
            }
        }
        UpdateSound(Movement->GetEngineRotationSpeed(), Movement->GetThrottleInput(), Grounded * 0.25f, bSkidding);
        WheelRoll = Movement->Wheels[0]->GetSteerAngle() * 8;
        if (SteeringWheel)
            SteeringWheel->SetRelativeRotation(FRotator(-20, 0, WheelRoll));
        const float Readings[] = {FMath::Abs(SpeedKmh()) / 220.f, Movement->GetEngineRotationSpeed() / 7000.f};
        const float Inputs[] = {Movement->GetBrakeInput(), Movement->GetThrottleInput()};
        for (int32 I = 0; I < 2; ++I)
        {
            if (Needles[I])
                Needles[I]->SetRelativeRotation(FRotator(0, 0, bRunning ? 260. * FMath::Clamp(Readings[I], 0.f, 1.f) - 130. : -130.));
            if (Pedals[I])
                Pedals[I]->SetRelativeRotation(FRotator(-15. + (bRunning ? 19. * Inputs[I] : 0.), 0, 0));
        }
    }
    if (IsPlayerControlled())
    {
        const float Fov = 76.f + FMath::Clamp(FMath::Abs(SpeedKmh()) / 12.f, 0.f, 10.f);
        Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, Fov, DeltaSeconds, 4));
        Boom->TargetOffset.Z = FMath::FInterpTo(Boom->TargetOffset.Z, bReversing ? 61.0 : 32.0, DeltaSeconds, 5.0);
    }
}

namespace
{
// One section per finish, not one component per trim piece. Clockwise winding
// from outside is required by UE's procedural mesh component.
struct FCoachwork
{
    explicit FCoachwork(FVector Pivot = FVector::ZeroVector) : Origin(Pivot) {}
    FVector Origin;
    TArray<FVector> Vertices, Normals;
    TArray<int32> Indices;
    TArray<FColor> Colours;

    void Face(FVector A, FVector B, FVector C, FVector D, FVector Out, FColor Colour)
    {
        const int32 Base = Vertices.Num();
        const FVector N = Out.GetSafeNormal();
        if (FVector::DotProduct((B - A) ^ (C - A), N) > 0)
            Swap(B, D);
        Vertices.Append({A - Origin, B - Origin, C - Origin, D - Origin});
        Normals.Append({N, N, N, N});
        Colours.Append({Colour, Colour, Colour, Colour});
        if (A != B && B != C)
            Indices.Append({Base, Base + 1, Base + 2});
        if (C != D && D != A)
            Indices.Append({Base, Base + 2, Base + 3});
    }

    // A panel with planar chamfers catches the light at its perimeter.
    void Panel(FVector Centre, FVector Size, FColor Colour, double Bevel = 0, FRotator Angles = FRotator::ZeroRotator)
    {
        const FQuat Q = Angles.Quaternion();
        const FVector U[] = {Q.GetAxisX(), Q.GetAxisY(), Q.GetAxisZ()};
        Bevel = FMath::Min(Bevel, Size.GetMin() * 0.48);
        const FVector R = Size * 0.5 - FVector(Bevel);
        for (int32 I = 0; I < 3; ++I)
        {
            const int32 J = (I + 1) % 3, K = (I + 2) % 3;
            const FVector V = U[J] * R[J], W = U[K] * R[K];
            for (double S : {-1., 1.})
            {
                const FVector N = U[I] * S;
                const FVector P = Centre + N * (R[I] + Bevel);
                Face(P - V - W, P + V - W, P + V + W, P - V + W, N, Colour);
                if (Bevel > 0)
                    for (double T : {-1., 1.})
                    {
                        const FVector A = P + V * T;
                        const FVector B = A + (U[J] * T - N) * Bevel;
                        Face(A - W, A + W, B + W, B - W, N + U[J] * T, Colour);
                    }
            }
        }
        if (Bevel > 0)
            for (double X : {-1., 1.})
                for (double Y : {-1., 1.})
                    for (double Z : {-1., 1.})
                    {
                        const FVector N(X, Y, Z), P = Centre + Q.RotateVector(R * N);
                        const FVector C = P + U[2] * (Bevel * Z);
                        Face(P + U[0] * (Bevel * X), P + U[1] * (Bevel * Y), C, C, Q.RotateVector(N), Colour);
                    }
    }

    // Cylinders, rims, trim rings and the tyre shoulders all use a shared axis.
    void Ring(FVector Centre, FVector Axis, double Outer, double Inner, double Depth, FColor Colour)
    {
        FVector U, V;
        Axis.FindBestAxisVectors(U, V);
        const FVector Half = Axis * (Depth * 0.5);
        constexpr int32 Slices = 40;
        FVector A = U;
        for (int32 I = 1; I <= Slices; ++I)
        {
            const double Theta = 2.0 * UE_DOUBLE_PI * I / Slices;
            const FVector B = U * FMath::Cos(Theta) + V * FMath::Sin(Theta);
            const FVector P = Centre + A * Outer, Q = Centre + B * Outer;
            const FVector R = Centre + A * Inner, S = Centre + B * Inner;
            Face(P - Half, P + Half, Q + Half, Q - Half, A + B, Colour);
            if (Inner > 0)
                Face(R - Half, R + Half, S + Half, S - Half, -A - B, Colour);
            Face(P + Half, Q + Half, S + Half, R + Half, Axis, Colour);
            Face(P - Half, Q - Half, S - Half, R - Half, -Axis, Colour);
            A = B;
        }
    }

    // Out points towards the viewer. The three arms meet along a raised
    // ridge, with a separate normal on each facet to catch the garage lights.
    void StarBadge(FVector Centre, FVector Out, double Radius)
    {
        const FColor Silver(194, 205, 217), Light(238, 243, 250), Shadow(97, 113, 134);
        const FVector Across = Out ^ FVector::UpVector;
        auto Radial = [&](double A)
        {
            return FVector::UpVector * FMath::Cos(A) + Across * FMath::Sin(A);
        };
        const FVector Lift = Out * Radius;
        Ring(Centre - Lift * .017, Out, 1.01 * Radius, 0, .034 * Radius, FColor(2, 3, 4));
        Ring(Centre + Lift * .027, Out, Radius, .895 * Radius, .057 * Radius, Shadow);
        Ring(Centre + Lift * .050, Out, .983 * Radius, .911 * Radius, .061 * Radius, Silver);
        Ring(Centre + Lift * .080, Out, .964 * Radius, .939 * Radius, .011 * Radius, Light);
        const FVector Hub = Centre + Lift * .187;
        for (int32 I = 0; I < 3; ++I)
        {
            const double A = I * 2. * UE_DOUBLE_PI / 3.;
            const FVector Tip = Centre + Radial(A) * (.94 * Radius) + Lift * .082;
            for (double Sign : {-1., 1.})
            {
                const FVector Joint = Centre + Radial(A + Sign * UE_DOUBLE_PI / 3.) * (.185 * Radius) + Lift * .028;
                const FVector N = ((Tip - Hub) ^ (Joint - Hub)) * Sign;
                Face(Hub, Tip, Joint, Joint, N, Sign > 0 ? Light : Silver);
                Face(Tip, Joint, Joint - Lift * .03, Tip - Lift * .08,
                     (Out ^ (Tip - Joint)) * Sign, Shadow);
            }
        }
    }

    void Apply(UProceduralMeshComponent* Part, UMaterialInterface* Finish) const
    {
        const int32 Slot = Part->GetNumSections();
        Part->CreateMeshSection(Slot, Vertices, Indices, Normals, {}, Colours, {}, false);
        Part->SetMaterial(Slot, Finish);
    }
};
}

void AAkademVehicle::BuildBody()
{
    auto* Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Akadem/Vehicles/M_AkademFinish.M_AkademFinish"));
    auto* Window = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Akadem/Vehicles/M_AkademGlass.M_AkademGlass"));
    if (!Surface || !Window)
    {
        UE_LOG(LogTemp, Error, TEXT("AKADEM_VEHICLE missing finish materials."));
        return;
    }
    auto Part = [this](FName Name)
    {
        auto* Component = NewObject<UProceduralMeshComponent>(this, Name);
        Component->SetupAttachment(GetMesh());
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCanEverAffectNavigation(false);
        Component->RegisterComponent();
        return Component;
    };
    auto Material = [this, Surface](float Metal, float Rough)
    {
        auto* Mat = UMaterialInstanceDynamic::Create(Surface, this);
        Mat->SetScalarParameterValue(TEXT("Metal"), Metal);
        Mat->SetScalarParameterValue(TEXT("Rough"), Rough);
        return Mat;
    };
    auto* Lacquer = Material(0.38f, 0.24f);
    auto* Satin = Material(0.65f, 0.32f);
    auto* Rubber = Material(0, 0.80f);
    Headlamps = Material(0.2f, 0.22f);
    RearLamps = Material(0.1f, 0.24f);
    BrakeLamp = Material(0.1f, 0.24f);
    ReverseLamps = Material(0.1f, 0.24f);
    Instruments = Material(0, 0.42f);

    // Linear vertex colours. Preserve subtle separation between black paint,
    // graphite trim, rubber, glass and the dark upholstery.
    const FColor Black(6, 7, 9), Edge(11, 13, 16), Seal(2, 2, 3), Tyre(4, 4, 5);
    const FColor Alloy(88, 93, 101), DarkAlloy(25, 28, 31), Bright(164, 177, 181);
    const FColor Hide(8, 7, 7), Stitch(54, 20, 14), Tint(19, 36, 46);
    const FColor Red(53, 1, 1), Amber(200, 62, 3), White(217, 234, 255);
    const FVector X = FVector::ForwardVector, Y = FVector::RightVector;
    auto* Body = Part(TEXT("G63Coachwork"));
    FCoachwork Paint, Trim, Cabin, Glass, Front, Stop, HighStop, Backup, Display;
    Paint.Panel({4, 0, -55}, {431, 119, 25}, Black, 5);
    Paint.Panel({157, 0, 12}, {149, 173, 40}, Black, 6);
    Paint.Panel({155, 0, 34}, {140, 133, 9}, Edge, 4);
    Paint.Panel({-59, 0, 94}, {316, 180, 9}, Black, 4);
    for (int32 Rib = -2; Rib <= 2; ++Rib)
        Paint.Panel({-90, Rib * 30., 98.6}, {207, 4, 2.6}, Black, 1.2);
    Trim.Panel({44, 0, 98.7}, {79, 119, 1}, Seal, 0.4);
    Paint.Panel({44, 0, 99.3}, {74, 114, 1}, Edge, 0.4);
    Paint.Panel({-210, 0, -3}, {17, 180, 83}, Black, 4);
    Paint.Panel({-211, 0, 36}, {12, 170, 7}, Edge, 2);
    Glass.Panel({-210, 0, 64}, {1, 162, 52}, Tint);
    Glass.Panel({100, 0, 62}, {1, 159, 65}, Tint, 0, FRotator(14, 0, 0));
    Paint.Panel({-1, 0, -40}, {190, 176, 12}, Black, 3);
    Paint.Panel({-149, 0, 11}, {123, 179, 39}, Black, 4);
    Paint.Panel({-211, 0, -32}, {21, 185, 49}, Black, 3);
    // Raised dual display, milled vent surrounds and a padded centre console.
    Cabin.Panel({85, 0, 17}, {31, 162, 26}, Hide, 5);
    Cabin.Panel({81, 0, 30}, {18, 163, 5}, Black, 2);
    Trim.Panel({73, -22, 39}, {6, 90, 20}, Seal, 1.7);
    Display.Panel({69.8, -22, 39}, {.5, 86, 16}, FColor(3, 6, 10));
    Trim.Panel({69, -22, 39}, {.6, 1, 16}, DarkAlloy);
    Trim.Panel({69.5, 0, 20}, {1, 158, 2}, Alloy, .4);
    Display.Panel({69.4, 0, 18.5}, {.7, 158, .5}, Stitch);
    Cabin.Panel({68, 51, 23}, {6, 37, 4}, Black, 1.75);
    Trim.Panel({65, 51, 23}, {.5, 33, 1.2}, Alloy);
    Cabin.Panel({82, 0, 84}, {3, 4, 15}, Seal, 1);
    Trim.Panel({80, 0, 76}, {4, 25, 7}, Edge, 1.5);
    Trim.Panel({77.9, 0, 76}, {.6, 22, 5}, Alloy, .2);
    for (int32 I = 0; I < 2; ++I)
    {
        const FVector Dial(69.3, -53. + I * 18, 39);
        Display.Ring(Dial, X, 7.3, 7, .3, Alloy);
        for (int32 J = -10; J <= 10; ++J)
        {
            const FRotator Mark(0, 0, 13. * J);
            Display.Panel(Dial + Mark.RotateVector({-.1, 0, 6.1}), {.14, .16, J % 2 ? .6 : 1.2},
                          J > 7 ? Amber : White, 0, Mark);
        }
        auto* Needle = Part(I ? TEXT("RevsPointer") : TEXT("SpeedPointer"));
        Needle->SetRelativeLocation(Dial - X * .5);
        FCoachwork Pointer;
        Pointer.Panel({0, 0, 2.65}, {.25, .28, 6.4}, FColor(192, 21, 4));
        Pointer.Ring({}, X, .78, 0, .55, Alloy);
        Pointer.Apply(Needle, Instruments);
        Needles[I] = Needle;

        auto* Pedal = Part(I ? TEXT("ThrottlePedal") : TEXT("BrakePedal"));
        Pedal->SetRelativeLocation({87, I ? -33. : -49., -5});
        FCoachwork Pad;
        Pad.Panel({0, 0, -8}, {2, 2, 16}, DarkAlloy, .6);
        Pad.Panel({-1.5, 0, -17}, {2, I ? 6. : 11., I ? 14. : 8.}, Alloy, .8);
        for (int32 J = -1; J <= 1; ++J)
            Pad.Panel({-2.6, 0, -17. + J * 2}, {.35, I ? 5. : 10., .7}, Seal);
        Pad.Apply(Pedal, Satin);
        Pedals[I] = Pedal;
    }
    for (int32 I = 0; I < 4; ++I)
    {
        const double U = -15. + I * 10.;
        Display.Ring({69, U, 39}, X, 3.25, 2.95, .3, I == 1 ? Amber : Alloy);
        Display.Panel({69, U, 34}, {.2, 6.1, .38}, Alloy);
    }
    Cabin.Panel({39, 0, -11}, {84, 23, 35}, Hide, 5);
    Cabin.Panel({10, 0, 6}, {29, 23, 9}, Black, 3);
    Trim.Panel({46, 0, 7}, {41, 21, 3}, DarkAlloy, 1);
    Trim.Panel({37, 0, 8.8}, {16, 11, 1.7}, Seal, .7);
    for (double S : {-1., 1.})
    {
        Trim.Ring({56, S * 5, 8.5}, FVector::UpVector, 4.5, 3.9, 1.2, Alloy);
        Cabin.Ring({56, S * 5, 8.6}, FVector::UpVector, 3.9, 0, .45, Seal);
        for (int32 J = -2; J <= 2; ++J)
            Trim.Panel({37. + J * 3.2, S * 8, 8.8}, {2.4, 3, .8}, Alloy, .3);
    }
    for (double U : {-72., -18., -6., 6., 18., 72.})
    {
        Trim.Ring({68, U, 12}, X, 4.8, 4, 3.4, Alloy);
        Cabin.Ring({68, U, 12}, X, 4, 0, 2.7, Seal);
        for (int32 V = -1; V <= 1; ++V)
            Trim.Panel({66.4, U, 12. + V * 1.7}, {1, 7, .47}, DarkAlloy);
    }

    for (double Side : {-1., 1.})
    {
        Paint.Panel({-56, Side * 87, 91}, {314, 8, 6}, Edge, 2);
        Paint.Panel({100, Side * 83, 62}, {10, 12, 68}, Black, 3, FRotator(14, 0, 0));
        for (double Pillar : {-207., -118., -31.})
            Paint.Panel({Pillar, Side * 85, 61}, {Pillar == -207 ? 21. : 10., 11, 63}, Black, 2);
        // Rear side light and fixed quarter glass. No fixed panel crosses the
        // opening between the upright B pillar and the front hinge.
        Glass.Panel({-115, Side * 85, 61}, {172, 1, 59}, Tint);
        Glass.Face({81, Side * 85, 31}, {108, Side * 85, 31}, {93, Side * 85, 90},
                   {81, Side * 85, 90}, Y * Side, Tint);
        Paint.Panel({-116.5, Side * 86, 30}, {179, 12, 6}, Edge, 2);
        Paint.Panel({94, Side * 86, 30}, {28, 12, 6}, Edge, 2);
        Paint.Panel({-60, Side * 85, -13}, {66, 12, 86}, Black, 2);
        Paint.Panel({87, Side * 85, -13}, {14, 12, 86}, Black, 2);
        Paint.Panel({26.5, Side * 85, -55}, {109, 12, 6}, Black, 1);
        // Continuous seals close the reveal at the chamfered panel edges.
        for (double U : {-28., 81.})
            Cabin.Panel({U, Side * 85, 17}, {4.5, 10, 143}, Seal, .75);
        Cabin.Panel({26.5, Side * 85, 88}, {109, 8, 2}, Seal);
        Cabin.Panel({26.5, Side * 85, -52}, {109, 9, 3}, Seal);
        Paint.Panel({211, Side * 83, -20}, {36, 16, 75}, Black, 4);
        Paint.Panel({-203, Side * 83, -20}, {24, 16, 72}, Black, 3);
        Trim.Panel({-119, Side * 92, 0}, {184, 3, 6}, Seal, 1);
        Trim.Panel({-119, Side * 94, 0}, {183, 1, 1.2}, DarkAlloy);
        Trim.Panel({147.5, Side * 92, 0}, {135, 3, 6}, Seal, 1);
        Trim.Panel({147.5, Side * 94, 0}, {134, 1, 1.2}, DarkAlloy);
        Trim.Panel({0, Side * 94, -60}, {186, 13, 7}, Alloy, 2);
        Cabin.Panel({0, Side * 94, -56}, {179, 10, 2}, Seal);
        Trim.Panel({-125, Side * 94, 12}, {18, 6, 4}, DarkAlloy, 1.8);
        for (double U : {-28., 80.})
        {
            for (double Level : {18., -28.})
            {
                Paint.Panel({U + 2, Side * 92, Level}, {6, 3, 6}, Edge, 1);
                Trim.Ring({U, Side * 93, Level}, FVector::UpVector, 1.4, 0, 7.2, DarkAlloy);
            }
        }

        // The whole front door, including the mirror and window, rotates as
        // one visual component. The controller checks the swing before entry.
        const FVector Hinge(80, Side * 93, 0);
        auto* Door = Part(Side < 0 ? TEXT("FrontDoorLeft") : TEXT("FrontDoorRight"));
        Door->SetRelativeLocation(Hinge);
        FrontDoors[Side < 0 ? 0 : 1] = Door;
        FCoachwork Shell(Hinge), Hardware(Hinge), Lining(Hinge), Pane(Hinge);
        Shell.Panel({26.5, Side * 85, -12.5}, {106.4, 12, 81}, Black, 1.75);
        Shell.Panel({26.5, Side * 86, 30}, {106.4, 12, 6}, Edge, 1.15);
        Shell.Panel({26.5, Side * 86, 85.5}, {106.4, 8, 5}, Black, 1);
        for (double U : {-23.5, 76.5})
            Shell.Panel({U, Side * 86, 58}, {6.6, 8, 57}, Black, 1);
        Pane.Panel({26.5, Side * 85, 58}, {96, 1, 53}, Tint);
        Lining.Panel({26.5, Side * 92, 0}, {106.4, 3, 6}, Seal, 1);
        Hardware.Panel({26.5, Side * 94, 0}, {105.4, 1, 1.2}, DarkAlloy);
        Hardware.Panel({-17, Side * 95, 12}, {18, 5, 4}, DarkAlloy, 1.8);
        for (double U : {-24., -10.})
            Shell.Panel({U, Side * 92, 12}, {3.8, 6, 4.7}, Edge, 1);
        for (double Level : {18., -28.})
            Shell.Panel({76, Side * 92, Level}, {7, 3, 5}, Edge, 1);
        Shell.Panel({72, Side * 93, 38}, {9, 16, 7}, Black, 2);
        Shell.Panel({72, Side * 102, 45}, {13, 16, 16}, Black, 4);
        Hardware.Panel({65, Side * 102, 45}, {1, 14, 12}, Alloy, .4);
        Hardware.Panel({79, Side * 102, 45}, {1, 13, 2}, Bright);
        Lining.Panel({26, Side * 78.5, -9}, {96, 4, 69}, Hide, 1.7);
        Lining.Panel({26, Side * 76, 2}, {56, 8, 7}, Black, 3);
        Hardware.Panel({26, Side * 76, 14}, {88, 1.5, 1.5}, Alloy, .6);
        Hardware.Panel({44, Side * 75, 10}, {11, 2, 2}, Alloy, .6);
        Lining.Panel({26, Side * 76, 12}, {87, 1.5, .65}, Stitch);
        Hardware.Ring({57, Side * 76, -25}, Y, 8, 7, 2, DarkAlloy);
        Lining.Ring({57, Side * 76, -25}, Y, 7, 0, 1.7, Seal);
        Shell.Apply(Door, Lacquer);
        Hardware.Apply(Door, Satin);
        Lining.Apply(Door, Rubber);
        Pane.Apply(Door, Window);

        for (double Axle : {-144.5, 144.5})
        {
            // Continuous shoulders over each wheel well leave the inner arc open.
            for (int32 Arc = -3; Arc <= 3; ++Arc)
            {
                const double Angle = Arc * 22.5;
                const double Radians = FMath::DegreesToRadians(Angle);
                const FVector Centre(Axle + 55 * FMath::Sin(Radians), Side * 84, -58 + 55 * FMath::Cos(Radians));
                Paint.Panel(Centre, {24, 32, 9}, Black, 1.2, FRotator(-Angle, 0, 0));
            }
            Paint.Panel({Axle, Side * 84, 12}, {101, 20, 27}, Black, 3);
        }
        for (double Row : {20., -78.})
        {
            const double Sy = Side * 44;
            Cabin.Panel({Row + 7, Sy, -15}, {51, 51, 14}, Hide, 6);
            Cabin.Panel({Row - 19, Sy, 19}, {14, 49, 60}, Hide, 6, FRotator(10, 0, 0));
            Cabin.Panel({Row - 23, Sy, 56}, {13, 31, 20}, Hide, 5);
            for (double S : {-1., 1.})
            {
                Cabin.Panel({Row - 13., Sy + S * 20, 18}, {13, 11, 53}, Black, 5, FRotator(10, 0, 0));
                Cabin.Panel({Row + 8., Sy + S * 20, -10}, {42, 11, 12}, Black, 5);
                Cabin.Panel({Row - 6.7, Sy + S * 18, 19}, {1.2, .75, 39}, Stitch, .25, FRotator(10, 0, 0));
                Trim.Ring({Row - 23., Sy + S * 8, 49}, FVector::UpVector, 1, 0, 8, DarkAlloy);
            }
        }
    }

    // Rounded headlamps and upright grille, short overhangs and running boards.
    Paint.Panel({232, 0, -3}, {12, 180, 65}, Black, 4);
    Paint.Panel({230, 0, -47}, {30, 195, 28}, Edge, 5);
    Cabin.Panel({239, 0, 7}, {4, 110, 40}, Seal, 1);
    for (double Level : {-13., 27.})
        Trim.Panel({242, 0, Level}, {3, 109, 1.6}, DarkAlloy, .6);
    for (int32 I = -6; I <= 6; ++I)
        Trim.Panel({242, 8.0 * I, 7}, {4, 2.5, 36}, Alloy, 0.8);
    Trim.Ring({244.5, 0, 8}, X, 13.2, 0, 2, DarkAlloy);
    Trim.StarBadge({245.6, 0, 8}, X, 13);
    Cabin.Panel({240, 0, -23}, {12, 185, 20}, Black, 3);
    Trim.Panel({246, 0, -23}, {2, 54, 13}, DarkAlloy, .7);
    Trim.Panel({245, 0, -44}, {2, 100, 21}, Seal, .9);
    for (int32 I = -2; I <= 2; ++I)
        Trim.Panel({246, 0, -44. + I * 3.6}, {1, 96, .85}, DarkAlloy);
    Trim.Panel({244, 0, -59}, {3, 124, 3}, Alloy, 1);
    Paint.Panel({-220, 0, -48}, {25, 194, 27}, Black, 5);
    Paint.Panel({-222, 0, -59}, {20, 167, 8}, Edge, 2);
    Trim.Panel({-232, 0, -61}, {2, 123, 3}, DarkAlloy, .75);
    Trim.Panel({-233, 0, -47}, {2, 56, 15}, Seal);
    Trim.Panel({-234.5, 0, -47}, {1.5, 52, 12}, Bright);
    Trim.Panel({-235.5, 12, -47}, {0.7, .6, 12}, Seal);
    // Fictional garage tag, town code 54, made of raised metal strokes.
    auto Digit = [&](double Y0, uint8 Segments, double Scale)
    {
        constexpr double YPos[] = {0, 2, 2, 0, -2, -2, 0};
        constexpr double ZPos[] = {4, 2, -2, -4, -2, 2, 0};
        for (int32 N = 0; N < 7; ++N)
        {
            if (!(Segments & (1 << N))) continue;
            const bool Horizontal = N % 3 == 0;
            Trim.Panel({-235.6, Y0 + YPos[N] * Scale, -47 + ZPos[N] * Scale},
                FVector(0.6, Horizontal ? 4.4 : 1.1, Horizontal ? 1.1 : 4.4) * Scale, Seal);
        }
    };
    Digit(-20, 0x77, 1);
    Digit(-12, 0x3f, 1);
    Digit(-4, 0x7d, 1);
    Digit(4, 0x4f, 1);
    Digit(16, 0x6d, 0.73);
    Digit(22, 0x66, 0.73);
    Trim.Panel({-214, 14, 46}, {3, 65, 2}, Seal, 0.5);
    Trim.Panel({-216, -23, 42}, {4, 15, 3}, Seal, 1, FRotator(0, 0, -22));
    Trim.Panel({-221, -65, 18}, {6, 19, 4.5}, DarkAlloy, 1.2);
    for (double Z : {-11., 26.})
        Paint.Panel({-220, 76, Z}, {5.5, 13, 5}, Edge, 1);
    HighStop.Panel({-218, 0, 86}, {3, 39, 4}, Red, 1);
    for (double Side : {-1., 1.})
    {
        const double Sy = Side * 71;
        Trim.Panel({-220, Side * 80, 1}, {3, 1.3, 62}, Seal);
        Trim.Ring({239, Sy, 11}, X, 15, 0, 6, Seal);
        Trim.Ring({241, Sy, 11}, X, 15, 14, 3, DarkAlloy);
        Front.Ring({242, Sy, 11}, X, 13, 11, 3, White);
        Front.Ring({242, Sy, 11}, X, 6, 0, 3, Bright);
        Trim.Panel({214, Sy, 33}, {18, 8, 5}, Amber, 2);
        Trim.Panel({245, Sy, -43}, {3, 34, 18}, Seal, 1);
        for (double Level : {-48., -43., -38.})
            Trim.Panel({246, Sy, Level}, {2, 32, 1}, DarkAlloy);
        Trim.Panel({-232, Sy, -39}, {4, 40, 16}, Seal, 1.5);
        Stop.Panel({-235, Sy, -38}, {3, 35, 10}, Red, 1);
        Trim.Panel({-237, Sy, -39}, {1, 32, 1}, Seal);
        Backup.Panel({-237, Sy - Side * 10, -41}, {2, 10, 3.5}, Alloy);
        for (int32 I = 0; I < 5; ++I)
            Stop.Panel({-237, Sy + Side * (I * 3.6 - 1.), -41}, {1.3, 2.3, 2.6}, Red);
        Trim.Panel({-232.5, Side * 72, -54}, {2, 22, 2.2}, Red, .6);
        // Vertical defroster feeds sit inside the perimeter of the rear glass.
        Trim.Panel({-210.7, Side * 80, 64}, {1, 1, 49}, Seal);
        Trim.Panel({-211, Side * 36, 89.5}, {1, 71, 1.5}, Edge);
        for (double Pos : {-69., -57.})
            Trim.Ring({Pos, Side * 91, -69}, Y, 5, 3.6, 17, Alloy);
        auto* Beam = NewObject<USpotLightComponent>(this);
        Beam->SetupAttachment(GetMesh());
        Beam->SetRelativeLocationAndRotation(FVector(247, Sy, 11), FRotator(-6, 0, 0));
        Beam->SetCastShadows(false);
        Beam->SetInnerConeAngle(13);
        Beam->SetOuterConeAngle(26);
        Beam->SetLightColor(FLinearColor(0.91f, 0.95f, 1.f));
        Beam->SetSourceRadius(7);
        Beam->SetVisibility(false);
        Beam->SetAttenuationRadius(3100);
        Beam->SetIntensity(16000);
        Beam->RegisterComponent();
        Beams.Add(Beam);
    }
    Cabin.Ring({-231, 0, 13}, X, 43, 0, 25, Tyre);
    Trim.Ring({-232, 0, 13}, X, 43.7, 42, 20, Alloy);
    Paint.Ring({-243, 0, 13}, X, 40, 0, 4, Black);
    Trim.Ring({-244, 0, 13}, X, 39, 37.5, 3, DarkAlloy);
    Paint.Ring({-245, 0, 13}, X, 34, 0, 1.5, Edge);
    Trim.StarBadge({-246, 0, 13}, -X, 11);
    Paint.Apply(Body, Lacquer);
    Trim.Apply(Body, Satin);
    Cabin.Apply(Body, Rubber);
    Glass.Apply(Body, Window);
    Front.Apply(Body, Headlamps);
    Stop.Apply(Body, RearLamps);
    HighStop.Apply(Body, BrakeLamp);
    Backup.Apply(Body, ReverseLamps);
    Display.Apply(Body, Instruments);

    SteeringWheel = Part(TEXT("SteeringWheel"));
    SteeringWheel->SetRelativeLocation(FVector(59, -44, 30));
    FCoachwork Rim;
    Rim.Ring({}, X, 19, 16, 3.5, Hide);
    Rim.Panel({}, {5, 34, 4}, DarkAlloy, 1.5);
    Rim.Panel({0, 0, -8}, {4, 4, 17}, DarkAlloy, 1);
    Rim.Ring({}, X, 7, 0, 7, Seal);
    FCoachwork WheelBadge;
    WheelBadge.StarBadge({-3.6, 0, 0}, -X, 3.2);
    WheelBadge.Apply(SteeringWheel, Satin);
    Rim.Panel({0, 0, 17.5}, {3.7, 1.7, 3.1}, Stitch, .35);
    for (double S : {-1., 1.})
    {
        Rim.Panel({-2.5, 10.5 * S, 0}, {1.3, 8, 5}, DarkAlloy, .6);
        Rim.Panel({-3, 10.5 * S, 0}, {1, 7, 4}, Black, .4);
        Rim.Panel({-3.6, 10.5 * S, 0}, {.4, 3.5, .75}, Alloy, .15);
    }
    Rim.Apply(SteeringWheel, Rubber);
    for (int32 I = 0; I < 4; ++I)
    {
        auto* Wheel = Part(WheelBones[I]);
        Wheel->SetRelativeLocation(Hubs[I]);
        const double S = Hubs[I].Y < 0 ? -1. : 1.;
        FCoachwork Tread, Spokes;
        Tread.Ring({}, Y, 42, 27, 25, Tyre);
        Tread.Ring({}, Y, 40, 27, 28, Tyre);
        Tread.Ring({0, S * 14, 0}, Y, 37, 36, 1, Edge);
        Spokes.Ring({}, Y, 27.5, 25, 29, Alloy);
        Spokes.Ring({0, S * 7, 0}, Y, 22, 0, 2, DarkAlloy);
        Spokes.Ring({0, S * 12, 0}, Y, 7, 0, 7, Alloy);
        Spokes.Ring({0, S * 15.5, 0}, Y, 3.6, 0, 1, Seal);
        Spokes.StarBadge({0, S * 16.05, 0}, Y * S, 3.15);
        for (int32 J = 0; J < 10; ++J)
        {
            const double A = J * 36.;
            const FRotator R(A, 0, 0);
            Spokes.Panel(R.RotateVector({15, S * 13, 0}), {21, 4, 3.1}, Alloy, 1, R);
            if (J % 2 == 0)
                Spokes.Ring(R.RotateVector({5.3, S * 15.5, 0}), Y, .91, 0, 1, DarkAlloy);
        }
        Tread.Apply(Wheel, Rubber);
        Spokes.Apply(Wheel, Satin);
        Tyres.Add(Wheel);
    }
}
