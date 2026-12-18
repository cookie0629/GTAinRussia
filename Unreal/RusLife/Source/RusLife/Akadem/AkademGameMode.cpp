#include "AkademGameMode.h"
#include "AkademDistrict.h"
#include "AkademNavigation.h"
#include "AkademVehicle.h"
#include "AkademHome.h"
#include "ChaosVehicleMovementComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AAkademGameMode::AAkademGameMode()
{
    DefaultPawnClass = AAkademCharacter::StaticClass();
    PlayerControllerClass = AAkademPlayerController::StaticClass();
    HUDClass = AAkademHUD::StaticClass();
}

static void AkademLight(UWorld* World)
{
    auto* Sun=World->SpawnActor<ADirectionalLight>();
    auto* Key=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    Key->SetMobility(EComponentMobility::Movable);
    Sun->SetActorRotation(FRotator(-32,51,0));
    Key->SetAtmosphereSunLight(true);
    Key->SetLightColor(FLinearColor(1,.87f,.71f));
    Key->SetIntensity(5.3f);
    auto* Sky=NewObject<USkyAtmosphereComponent>(Sun);
    Sky->RegisterComponent();
    auto* Fill=World->SpawnActor<ASkyLight>()->GetLightComponent();
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(1.6f);
    auto* Mist=World->SpawnActor<AExponentialHeightFog>()->GetComponent();
    Mist->SetFogDensity(.012f);
    for(int32 I=0;I<3;++I)
    {
        auto* Bounce=World->SpawnActor<ADirectionalLight>();
        auto* Light=CastChecked<UDirectionalLightComponent>(Bounce->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->SetAtmosphereSunLight(false);
        Bounce->SetActorRotation(FRotator(I==2 ? 40 : -42, 124*I+22,0));
        Light->SetLightColor(I==2 ? FLinearColor(1,.78f,.61f) : FLinearColor(.66f,.81f,1));
        Light->SetIntensity(I==2 ? .58f : 1.1f);
    }
    Fill->RecaptureSky();
}

void AAkademGameMode::StartPlay()
{
    Super::StartPlay();
    if(auto* PC=Cast<AAkademPlayerController>(GetWorld()->GetFirstPlayerController()))
        PC->StartSession();
}

void AAkademPlayerController::StartSession()
{
    Hero=CastChecked<AAkademCharacter>(GetPawn());
    UWorld* World=GetWorld();
    Test=FPlatformMisc::GetEnvironmentVariable(TEXT("AKADEM_AUDIT_TEST"));
    ReportDir=FPlatformMisc::GetEnvironmentVariable(TEXT("AKADEM_AUDIT_DIR"));
    if (ReportDir.IsEmpty() || (Test!=TEXT("Drive") && Test!=TEXT("Smoke") && Test!=TEXT("Tour") &&
        Test!=TEXT("Garage") && Test!=TEXT("ResumePark") && Test!=TEXT("Doors") && Test!=TEXT("Slalom") &&
        Test!=TEXT("Brake") && Test!=TEXT("Brake30") && Test!=TEXT("Grade") &&
        Test!=TEXT("LongTour") && Test!=TEXT("ParkTour") && Test!=TEXT("Sights")))
    {
        ReportDir.Reset();
        Test.Reset();
    }
    if (!Hero->HasAvatar())
    {
        if (!Test.IsEmpty())
        {
            Report(TEXT("FAIL missing local avatar or motion assets"));
            UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        }
        SetPause(true);
        return;
    }
    // Only automated physics checks add a temporary straight or slope.
    // All runs start in the same Akadem level.
    InLab=Test==TEXT("Drive") || Test==TEXT("Slalom") || Test==TEXT("Grade") || Test.StartsWith(TEXT("Brake"));
    AkademLight(World);
    if (!InLab) AkademDistrict::Build(World);
    const FTransform Placement(InLab ? FRotator::ZeroRotator : FRotator(0,-37.345365,0),
        InLab ? FVector::ZeroVector : FVector(36477,54913,0));
    Home=World->SpawnActorDeferred<AAkademHome>(AAkademHome::StaticClass(),Placement);
    Home->Lab=InLab;
    Home->FinishSpawning(Placement);
    ReadSave();
    FVector Spawn=InLab ? Home->Point(0,-210,99) : Home->Point(-43,-675,417);
    float Yaw=Home->GetActorRotation().Yaw;
    FVector AutoPos=Home->Point(0,0,102);
    float AutoYaw=Yaw;
    if (Test==TEXT("Grade"))
    {
        // Isolated fixture on the middle of the existing 8% lab ramp.
        AutoPos={11000,1650,194};
        Spawn={10600,1660,166};
    }
    if (Test.StartsWith(TEXT("Brake"))) GEngine->SetMaxFPS(Test==TEXT("Brake30") ? 30 : 0);
    if (Snapshot)
    {
        AutoPos=Snapshot->Car;
        AutoYaw=Snapshot->CarYaw;
        Spawn=Snapshot->Foot;
        Yaw=Snapshot->Yaw;
        Headlights=Snapshot->Lights;
        // Spawn with moving leaves out of the way. Re-check their saved
        // positions only after the actual car and character are in place.
        Home->Restore(15);
        FCollisionQueryParams IgnorePlayer(NAME_None,false,Hero);
        const FQuat Heading=FRotator(0,AutoYaw,0).Quaternion();
        auto FreeSpace=[&](FVector At)
        {
            if (World->OverlapBlockingTestByChannel(At,Heading,ECC_Vehicle,
                FCollisionShape::MakeBox(FVector(224,95,70)),IgnorePlayer)) return false;
            FHitResult Floor;
            if (!World->LineTraceSingleByChannel(Floor,At,At-FVector(0,0,131),ECC_Visibility,IgnorePlayer)
                || Floor.ImpactNormal.Z<.85 || Floor.Distance<70) return false;
            const FVector Human=Heading.UnrotateVector(Spawn-At);
            return Snapshot->InCar || FMath::Abs(Human.Z)>190 || FMath::Abs(Human.X)>265 || FMath::Abs(Human.Y)>129;
        };
        if (!FreeSpace(AutoPos))
        {
            const FVector Offsets[]={{135,0,0},{-135,0,0},{0,145,0},{0,-145,0},
                {300,0,0},{-300,0,0},{0,300,0},{0,-300,0}};
            AutoPos=Home->Point(0,0,102);
            AutoYaw=Home->GetActorRotation().Yaw;
            Show(TEXT("原车位被占用，车辆已回到车库"));
            for (const FVector& Offset : Offsets)
            {
                const FVector Near=Snapshot->Car+Heading.RotateVector(Offset);
                if (!FreeSpace(Near)) continue;
                AutoPos=Near;
                AutoYaw=Snapshot->CarYaw;
                Show(TEXT("原车位被占用，车辆已移至附近"));
                break;
            }
        }
    }
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const double Pitch=Test==TEXT("Grade") ? 4.574 : 0;
    Vehicle=World->SpawnActor<AAkademVehicle>(AAkademVehicle::StaticClass(),AutoPos,FRotator(Pitch,AutoYaw,0),Params);
    Vehicle->SetLights(Headlights);
    if (!Hero->TeleportTo(Spawn,FRotator(0,Yaw,0)))
        Hero->TeleportTo(Home->Point(0,-205,95),FRotator(0,AutoYaw,0));
    LastStand=Hero->GetActorLocation();
    SetControlRotation(FRotator(-12,Yaw,0));
    SetInputMode(FInputModeGameOnly());
    PlayerCameraManager->ViewPitchMin=-65;
    PlayerCameraManager->ViewPitchMax=47;
    if (Snapshot && Snapshot->InCar) FinishSwitch();
    if (Snapshot)
    {
        Home->Restore(Snapshot->Doors);
        if (Home->RecheckDoors()) Show(TEXT("门口有遮挡，已为你打开"));
    }
    if (!Test.IsEmpty())
    {
        Initial=Hero->GetActorLocation();
        Report(FString::Printf(TEXT("map=%s avatar=%d start=%s"),*World->GetMapName(),Hero->HasAvatar(),*Initial.ToString()));
        FFileHelper::SaveStringToFile(TEXT("seconds,ms,speed,phase,car_x_cm,car_y_cm,car_z_cm,yaw_deg\n"),*(ReportDir/TEXT("frametimes.csv")));
    }
}

bool AAkademPlayerController::Driving() const { return Vehicle && GetPawn()==Vehicle; }

static int32 MapSelection(FKey Key)
{
    const FKey Choices[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    for (int32 I=0; I<UE_ARRAY_COUNT(Choices); ++I) if (Key==Choices[I]) return I;
    return INDEX_NONE;
}

void AAkademPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    auto* Input=CastChecked<UEnhancedInputComponent>(InputComponent);
    Common=NewObject<UInputMappingContext>(this,TEXT("IMC_Common"));
    Foot=NewObject<UInputMappingContext>(this,TEXT("IMC_Foot"));
    Wheel=NewObject<UInputMappingContext>(this,TEXT("IMC_Drive"));
    auto Register=[&](UInputMappingContext* Context,FKey Key,bool Axis=false)
    {
        auto* Act=NewObject<UInputAction>(Context);
        Act->ValueType=Axis ? EInputActionValueType::Axis1D : EInputActionValueType::Boolean;
        Act->bTriggerWhenPaused=(Key==EKeys::M || Key==EKeys::Escape || Key==EKeys::Q || Key==EKeys::Home || MapSelection(Key)>=0);
        Context->MapKey(Act,Key);
        if (Axis)
        {
            Input->BindActionValueLambda(Act,ETriggerEvent::Triggered,[this,Key](const FInputActionValue& Value)
            {
                if (MapOpen || Transition>0) return;
                const float Delta=Value.Get<float>();
                if (Key==EKeys::MouseX) AddYawInput(Delta*.16f);
                else AddPitchInput(-Delta*.16f);
                if (FMath::Abs(Delta)>.05f) LastLook=1.45f;
            });
        }
        else if (Key==EKeys::W || Key==EKeys::A || Key==EKeys::S || Key==EKeys::D ||
            Key==EKeys::LeftShift || (Key==EKeys::SpaceBar && Context==Wheel))
        {
            Input->BindActionValue(Act);
            (Context==Foot ? FootAxes : DriveAxes).Add(Key,Act);
        }
        else
            Input->BindActionValueLambda(Act,ETriggerEvent::Started,[this,Key](const FInputActionValue&){ Action(Key); });
    };
    for (FKey Key : {EKeys::F,EKeys::E,EKeys::M,EKeys::Escape,EKeys::Q,EKeys::F5,EKeys::Home,
        EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero}) Register(Common,Key);
    for (FKey Key : {EKeys::W,EKeys::S,EKeys::A,EKeys::D,EKeys::SpaceBar})
    {
        Register(Foot,Key);
        Register(Wheel,Key);
    }
    Register(Foot,EKeys::LeftShift);
    for (FKey Key : {EKeys::I,EKeys::R,EKeys::L}) Register(Wheel,Key);
    Register(Common,EKeys::MouseX,true);
    Register(Common,EKeys::MouseY,true);
    auto* Sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
    Sub->AddMappingContext(Common,1);
    Sub->AddMappingContext(Foot,0);
}

void AAkademPlayerController::Show(const FString& Text)
{
    Notice=Text;
    NoticeTime=2.6f;
}

void AAkademPlayerController::Action(FKey Key)
{
    if (Hero && !Hero->HasAvatar() && (Key==EKeys::Escape || Key==EKeys::Q))
    {
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        return;
    }
    if (!Hero || !Vehicle || !Home) return;
    if (Key==EKeys::Escape || Key==EKeys::M)
    {
        MapOpen=!MapOpen;
        SetPause(MapOpen);
        FlushPressedKeys();
        return;
    }
    if (MapOpen)
    {
        const int32 Selection=MapSelection(Key);
        if (Selection>=0 && !InLab)
        {
            Destination=Key==EKeys::Zero ? INDEX_NONE : Selection;
            RouteStage=0;
        }
        if (Key==EKeys::Home && !Saving && Transition<=0)
        {
            if (AkademNavigation::IsLoop(Destination)) Destination=INDEX_NONE;
            RouteStage=0;
            MapOpen=false;
            SetPause(false);
            FlushPressedKeys();
            const FRotator Facing=Home->GetActorRotation();
            LastStand=Home->Point(0,-195,96);
            if (!Driving())
            {
                Hero->GetCharacterMovement()->StopMovementImmediately();
                Hero->SetActorLocationAndRotation(LastStand,Facing,false,nullptr,ETeleportType::TeleportPhysics);
            }
            Vehicle->GetVehicleMovementComponent()->ResetVehicle();
            Vehicle->SetActorLocationAndRotation(Home->Point(0,0,105),Facing,false,nullptr,ETeleportType::TeleportPhysics);
            Vehicle->Park();
            Vehicle->SetLights(false);
            EngineOn=Reverse=Headlights=PendingSave=false;
            Stopped=LastLook=0;
            SetControlRotation(FRotator(-12,Facing.Yaw,0));
            Show(TEXT("已回到车库，按 F5 可保存"));
        }
        if (Key==EKeys::Q && !Saving)
            UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        return;
    }
    if (Transition>0 && Key!=EKeys::F5) return;
    if (Key==EKeys::F) ToggleVehicle();
    if (Key==EKeys::F5) Save();
    if (Key==EKeys::E)
    {
        int32 I=Home->Nearest(GetPawn()->GetActorLocation(),Driving(),GetControlRotation().Vector());
        if (I==AAkademHome::Bed) Save();
        else if(I>=0) Home->Operate(I);
    }
    if (!Driving())
    {
        if (Key==EKeys::SpaceBar) Hero->Jump();
        return;
    }
    if (Key==EKeys::L) Vehicle->SetLights(Headlights=!Headlights);
    if (Key==EKeys::I)
    {
        if (Stopped<.5f) { Show(TEXT("停稳后才可切换点火")); return; }
        EngineOn=!EngineOn;
        if (EngineOn) Vehicle->SetIgnition(true);
        else { Vehicle->Park(); Reverse=false; Save(); }
    }
    if (Key==EKeys::R)
    {
        if (Stopped<.5f || !EngineOn || !IsInputKeyDown(EKeys::S))
            Show(TEXT("点火后踩住 S 刹车，停稳再按 R 换挡"));
        else Vehicle->SetReverse(Reverse=!Reverse);
    }
}

void AAkademPlayerController::Move(float Forward, float Side, bool Sprint, bool Handbrake)
{
    if (Driving())
        Vehicle->Drive(FMath::Max(Forward,0.f),FMath::Max(-Forward,0.f),Side,Handbrake);
    else
    {
        Hero->GetCharacterMovement()->MaxWalkSpeed=Sprint ? 450.f : 155.f;
        Hero->AddMovementInput(FRotator(0,GetControlRotation().Yaw,0).Vector(),Forward);
        Hero->AddMovementInput(FRotator(0,GetControlRotation().Yaw+90,0).Vector(),Side);
    }
}

void AAkademPlayerController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!Hero || !Vehicle || !Home || MapOpen) return;
    if ((NoticeTime-=Dt)<=0) Notice.Reset();
    if (Vehicle->GetVelocity().Size()<27.7f) Stopped+=Dt;
    else Stopped=0;
    if (Transition>0) UpdateTransfer(Dt);
    else if (Driving()) Hero->SeatPose(1,Vehicle->SteeringRoll());
    if (PendingSave && !Saving && Transition<=0 && !Home->Moving()) Save();
    auto* Input=CastChecked<UEnhancedInputComponent>(InputComponent);
    auto Pressed=[&](FKey Key) -> float
    {
        const auto& Axes=Driving() ? DriveAxes : FootAxes;
        auto* Act=Axes.Find(Key);
        return Act && Input->GetBoundActionValue(*Act).Get<bool>() ? 1.f : 0.f;
    };
    if (Driving() && AkademNavigation::Advance(FVector2D(Vehicle->GetActorLocation()),Destination,RouteStage))
    {
        Show(Destination==AkademNavigation::ShortLoop ? TEXT("首圈完成，欢迎回家") : TEXT("长圈完成，欢迎回家"));
        Destination=AkademNavigation::Villa;
    }
    if (!Test.IsEmpty()) Audit(Dt);
    if (Test!=TEXT("Tour") && Test!=TEXT("LongTour") && Test!=TEXT("ParkTour") &&
        Test!=TEXT("Garage") && Test!=TEXT("ResumePark") && Test!=TEXT("Doors") && Test!=TEXT("Slalom") &&
        !Test.StartsWith(TEXT("Brake")) && Transition<=0)
    {
        const float Gas=Pressed(EKeys::W), Brake=Pressed(EKeys::S);
        Move(Driving() && Brake ? -1.f : Gas-Brake,Pressed(EKeys::D)-Pressed(EKeys::A),Pressed(EKeys::LeftShift)>0,Pressed(EKeys::SpaceBar)>0);
    }
    const FVector Position=GetPawn()->GetActorLocation();
    auto InHouse=Home->GetActorTransform().InverseTransformPosition(Position);
    Hero->Arm->TargetArmLength=FMath::FInterpTo(Hero->Arm->TargetArmLength,
        Test==TEXT("Smoke") && Step>=4 ? 76.f :
        FMath::Abs(InHouse.X)<475 && InHouse.Y>-1700 && InHouse.Y<410 ? 166.f : 315.f,Dt,10);
    if (Driving() && (LastLook-=Dt)<=0 && FMath::Abs(Vehicle->SpeedKmh())>2)
        SetControlRotation(FMath::RInterpTo(GetControlRotation(),
            FRotator(Reverse ? -20 : -12,Vehicle->GetActorRotation().Yaw,0),Dt,4.f));
    int32 Target=Home->Nearest(Position,Driving(),GetControlRotation().Vector());
    Hint=Home->Prompt(Target);
    if (!Driving() && CanEnter()) Hint+=(Hint.IsEmpty() ? TEXT("F   坐进驾驶席") : TEXT("     /     F   坐进驾驶席"));
    else if (Driving() && Hint.IsEmpty() && !EngineOn) Hint=TEXT("I   点火     /     F   下车");
    if (Driving() && Stopped>=.5f && Home->IsParked(Vehicle))
        Hint=TEXT("已入库     ")+(Hint.IsEmpty() ? FString(TEXT("I   熄火     /     F   下车")) : Hint);
    if (Transition>0) Hint=Driving()?TEXT("正在下车"):TEXT("正在上车");
}

bool AAkademPlayerController::CanEnter() const
{
    const FVector Where=Hero->GetActorLocation();
    const FVector Handle=Vehicle->GetActorTransform().TransformPosition(FVector(-17,-96,12));
    if (FVector::Dist(Where,Handle)>160 || Vehicle->GetActorTransform().InverseTransformPosition(Where).Y>-96) return false;
    FCollisionQueryParams Skip(NAME_None,false,Hero);
    Skip.AddIgnoredActor(Vehicle);
    return !GetWorld()->LineTraceTestByChannel(Where,Handle,ECC_Visibility,Skip);
}
