#include "AkademGameMode.h"
#include "AkademVehicle.h"
#include "AkademHome.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputMappingContext.h"

// Leave room behind the swept edge of the front door for a standing capsule.
bool AAkademPlayerController::DoorClear(int32 Side,FVector& Out) const
{
    FCollisionQueryParams Skip(NAME_None,false,Vehicle);
    Skip.AddIgnoredActor(Hero);
    const auto Frame=Vehicle->GetActorTransform();
    const FVector Sill=Frame.TransformPosition({4,Side*88.,12});
    auto CanStand=[&](FVector2D Offset)
    {
        const FVector Start=Frame.TransformPosition({Offset.X,Side*Offset.Y,25});
        FHitResult Ground;
        if (!GetWorld()->LineTraceSingleByChannel(Ground,Start,Start-FVector(0,0,182),ECC_Visibility,Skip)
            || Ground.ImpactNormal.Z<.75 || FMath::Abs(Ground.ImpactPoint.Z-Frame.GetLocation().Z+96)>32)
            return false;
        Out=Ground.ImpactPoint+FVector(0,0,93);
        return !GetWorld()->SweepTestByChannel(Sill,Out,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(32,88),Skip);
    };
    if (!CanStand({-56,163}) && !CanStand({-76,145}) && !CanStand({-68,191})) return false;
    const FVector Pivot(80,Side*93.,0);
    // Padded boxes cover the panel and the protruding wing mirror between samples.
    for(int32 I=0;I<=10;++I)
    {
        const FQuat Turn=FRotator(0,-Side*6.5*I,0).Quaternion();
        auto Blocked=[&](FVector P,FVector Extent)
        {
            return GetWorld()->OverlapBlockingTestByChannel(Frame.TransformPosition(Pivot+Turn.RotateVector(P)),
                Frame.GetRotation()*Turn,ECC_Pawn,FCollisionShape::MakeBox(Extent),Skip);
        };
        if (Blocked({-53,-7.*Side,18},{56,23,73}) || Blocked({-9,5.*Side,44},{12,16,12})) return false;
    }
    return true;
}

void AAkademPlayerController::ToggleVehicle()
{
    if (Stopped<.5f) { Show(TEXT("请先停稳")); return; }
    DoorSide=-1;
    if (Driving())
    {
        if (!DoorClear(-1,ExitSpot))
        {
            if (!DoorClear(1,ExitSpot)) { Show(TEXT("两侧车门被挡，请挪车")); return; }
            DoorSide=1;
            Show(TEXT("左侧受阻，从副驾驶侧下车"));
        }
        EngineOn=Reverse=false;
        Vehicle->Park();
        Hero->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    }
    else
    {
        if (!CanEnter() || !Hero->GetCharacterMovement()->IsMovingOnGround())
        { Show(TEXT("请站在左前门旁边")); return; }
        LastStand=Hero->GetActorLocation();
        StandRotation=Hero->GetActorRotation();
        FCollisionQueryParams Skip(NAME_None,false,Hero);
        if (!DoorClear(-1,ExitSpot) || GetWorld()->SweepTestByChannel(LastStand,ExitSpot,FQuat::Identity,
            ECC_Pawn,FCollisionShape::MakeCapsule(30,87),Skip))
        { Show(TEXT("左前门空间不足，请靠近门把手")); return; }
        Hero->GetCharacterMovement()->StopMovementImmediately();
        Hero->GetCharacterMovement()->DisableMovement();
    }
    const auto Frame=Vehicle->GetActorTransform();
    const FVector Focus=Frame.TransformPosition({-18,DoorSide*98.,16});
    const FVector Eye=Frame.TransformPosition({-275,DoorSide*396.,122});
    FCollisionQueryParams Trace(NAME_None,false,Vehicle);
    Trace.AddIgnoredActor(Hero);
    FHitResult Wall;
    const bool Hit=GetWorld()->SweepSingleByChannel(Wall,Focus,Eye,FQuat::Identity,ECC_Camera,
        FCollisionShape::MakeSphere(14),Trace);
    if (!SideView) SideView=GetWorld()->SpawnActor<ACameraActor>();
    const FVector Camera=Hit ? Wall.Location : Eye;
    SideView->SetActorLocationAndRotation(Camera,(Focus-Camera).Rotation());
    SideView->GetCameraComponent()->SetFieldOfView(Hit ? 86 : 66);
    SetViewTargetWithBlend(SideView,.24f,VTBlend_Cubic,0,true);
    FlushPressedKeys();
    Transition=KINDA_SMALL_NUMBER;
    PhaseAge=0;
    Phase=ETransfer::Align;
    AlignDuration=Driving() ? .24f : FMath::Clamp(float(FVector::Dist(LastStand,ExitSpot)/210.),.32f,1.f);
}

void AAkademPlayerController::UpdateTransfer(float Dt)
{
    PhaseAge+=Dt;
    Transition+=Dt;
    const bool Leaving=Driving();
    const auto Frame=Vehicle->GetActorTransform();
    const double Yaw=Vehicle->GetActorRotation().Yaw;
    const FRotator Facing(0,Yaw-DoorSide*62.,0);
    const FVector Seat=Vehicle->SeatLocal()-FVector(0,0,8);
    const FVector Latch=Frame.TransformPosition({-14,DoorSide*99.,14});
    FVector Stand;
    if (Transition>5 || Vehicle->GetVelocity().Size()>30 || !DoorClear(DoorSide,Stand)
        || FVector::Dist(Stand,ExitSpot)>12)
    {
        Vehicle->SetDoorOpen(0,false);
        Transition=0;
        ExitSpot=LastStand;
        PositionDriver(Leaving);
        SetViewTarget(GetPawn());
        Show(TEXT("车门受阻，操作已取消"));
        return;
    }
    auto Advance=[&](ETransfer Next)
    {
        Phase=Next;
        PhaseAge=0;
    };
    switch (Phase)
    {
    case ETransfer::Align:
    {
        const float T=FMath::SmoothStep(0.f,AlignDuration,PhaseAge);
        if (!Leaving)
        {
            Hero->SetActorLocationAndRotation(FMath::Lerp(LastStand,ExitSpot,T),
                FQuat::Slerp(StandRotation.Quaternion(),Facing.Quaternion(),T));
            Hero->ReachDoor(DoorSide,Latch,T);
        }
        if (T>=1)
        {
            Vehicle->SetDoorOpen(DoorSide,true);
            AkademAudio::Door(GetWorld(),Latch,false);
            Advance(ETransfer::Open);
        }
        return;
    }
    case ETransfer::Open:
        if (!Leaving) Hero->ReachDoor(DoorSide,Latch,1-FMath::SmoothStep(0.f,.26f,PhaseAge));
        if (Vehicle->DoorReady(DoorSide,true))
        {
            Hero->SetActorEnableCollision(false);
            Advance(ETransfer::Cross);
        }
        return;
    case ETransfer::Cross:
    {
        // Interpolate a step through the open doorway, then sit. The far door
        // requires an extra slide across the console to the passenger seat.
        const bool Across=DoorSide>0;
        const float Length=Across ? 1.39f : .88f;
        const float T=FMath::Clamp(Leaving ? Length-PhaseAge : PhaseAge,0.f,Length);
        const FVector Sill=Frame.TransformPosition({-2,DoorSide*106.,6});
        const FVector NearSeat=Frame.TransformPosition({Seat.X,DoorSide*44.,Seat.Z});
        const float StepIn=FMath::SmoothStep(0.f,.43f,T);
        const float Sit=FMath::SmoothStep(.34f,.88f,T);
        const float Slide=Across ? FMath::SmoothStep(.88f,Length,T) : 0;
        const FVector Hip=FMath::Lerp(FMath::Lerp(ExitSpot,Sill,StepIn),NearSeat,Sit);
        const FVector Root=FMath::Lerp(Hip,Frame.TransformPosition(Seat),Slide);
        const float Turn=FMath::SmoothStep(0.f,.73f,T);
        Hero->SetActorLocationAndRotation(Root,FQuat::Slerp(Facing.Quaternion(),Frame.GetRotation(),Turn));
        Hero->SeatPose(FMath::SmoothStep(.16f,.83f,T),Vehicle->SteeringRoll());
        if (PhaseAge>=Length)
        {
            Vehicle->SetDoorOpen(DoorSide,false);
            Advance(ETransfer::Close);
        }
        return;
    }
    case ETransfer::Close:
        if (Leaving)
        {
            const float T=FMath::SmoothStep(0.f,.35f,PhaseAge);
            Hero->SetActorRotation(FRotator(0,Yaw-DoorSide*62.*(1-T),0));
        }
        if (Vehicle->DoorReady(DoorSide,false))
        {
            AkademAudio::Door(GetWorld(),Latch,true);
            Transition=0;
            FinishSwitch();
        }
        return;
    }
}

void AAkademPlayerController::PositionDriver(bool Inside)
{
    if (Inside)
    {
        Hero->GetCharacterMovement()->DisableMovement();
        Hero->SetActorEnableCollision(false);
        Hero->AttachToActor(Vehicle,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        Hero->SetActorRelativeLocation(Vehicle->SeatLocal()-FVector(0,0,8));
        Hero->SeatPose(1,Vehicle->SteeringRoll());
        return;
    }
    Hero->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Hero->SetActorLocationAndRotation(ExitSpot,FRotator(0,Vehicle->GetActorRotation().Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    Hero->SetActorEnableCollision(true);
    Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Hero->SeatPose(0);
}

void AAkademPlayerController::FinishSwitch()
{
    auto* Sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
    const bool Entering=!Driving();
    FlushPressedKeys();
    PositionDriver(Entering);
    Possess(Entering ? static_cast<APawn*>(Vehicle.Get()) : Hero.Get());
    if (Driving()!=Entering)
    {
        ExitSpot=LastStand;
        PositionDriver(!Entering);
        Possess(Entering ? static_cast<APawn*>(Hero.Get()) : Vehicle.Get());
        Show(TEXT("无法切换，请重试"));
        return;
    }
    if (SideView)
    {
        SetViewTarget(SideView);
        SetViewTargetWithBlend(GetPawn(),.28f,VTBlend_Cubic,0,true);
    }
    Sub->RemoveMappingContext(Entering ? Foot : Wheel);
    FModifyContextOptions Options;
    Options.bIgnoreAllPressedKeysUntilRelease=true;
    Sub->AddMappingContext(Entering ? Wheel : Foot,0,Options);
    SetControlRotation(FRotator(-12,Vehicle->GetActorRotation().Yaw,0));
    LastLook=0;
    if (!Entering) Save();
}
