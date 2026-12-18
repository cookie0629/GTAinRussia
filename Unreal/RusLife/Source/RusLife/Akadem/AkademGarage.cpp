#include "AkademGameMode.h"
#include "AkademVehicle.h"
#include "AkademHome.h"
#include "Components/BoxComponent.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

void AAkademPlayerController::Garage(float Dt)
{
    const FVector P=GetPawn()->GetActorLocation();
    const FVector Local=Home->GetActorTransform().InverseTransformPosition(P);
    const float Speed=Vehicle->SpeedKmh();
    auto Next=[&](int32 Target,bool Image=false)
    {
        Report(FString::Printf(TEXT("step=%d cycle=%d elapsed=%.2f local=%s kmh=%.2f transition=%.2f"),
            Step,Cycles,Elapsed,*Local.ToString(),Speed,Transition));
        if (Image) FScreenshotRequest::RequestScreenshot(ReportDir/FString::Printf(TEXT("garage-%02d.png"),Step),true,false);
        StepTime=0;
        Step=Target;
    };
    auto Fail=[&](const TCHAR* Why)
    {
        Report(Why);
        Next(101,true);
    };
    auto Walk=[&](double X,double Y)
    {
        const FVector Dir=Home->Point(X,Y)-P;
        if (Dir.Size2D()<16) { Next(Step+1); return; }
        SetControlRotation(FRotator(-14,Dir.Rotation().Yaw,0));
        Move(1,0,false,false);
    };
    auto BrakeKey=[&](bool Down)
    {
        InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
            EKeys::S,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    const bool Busy=Transition>0 || Saving || PendingSave;
    switch (Step)
    {
    case 11:
        if (!Home->IsOpen(0) || Home->Moving() || Stopped<.6f) return;
        if (!Driving() || !EngineOn || !Vehicle->DoorReady(0,false)) return Fail(TEXT("Invalid garage start"));
        // These test-only obstacles intersect the rotating doors, not the parked body.
        for (int32 I=0; I<2; ++I)
        {
            auto* Box=NewObject<UBoxComponent>(Home.Get());
            DoorBlocks[I]=Box;
            Box->SetupAttachment(Home->GetRootComponent());
            Box->InitBoxExtent({18,10,62});
            Box->SetRelativeLocation({26,I ? 154. : -154.,110});
            Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetGenerateOverlapEvents(false);
            Box->SetCanEverAffectNavigation(false);
            Box->RegisterComponent();
        }
        Next(12);
        return;
    case 12:
    {
        FVector Spot;
        if (DoorClear(-1,Spot) || DoorClear(1,Spot)) return Fail(TEXT("Missed door obstruction"));
        Action(EKeys::F);
        if (Busy || Transition>0 || !Driving() || !EngineOn) return Fail(TEXT("Blocked exit changed driving state"));
        DoorBlocks[1]->DestroyComponent();
        DoorBlocks[1]=nullptr;
        Next(13,true);
        return;
    }
    case 13:
        Action(EKeys::F);
        Action(EKeys::F);
        Action(EKeys::F5);
        if (Transition<=0 || DoorSide!=1 || EngineOn || !PendingSave || Saving)
            return Fail(TEXT("Right exit or deferred save failed"));
        Next(14);
        return;
    case 14:
        if (!Vehicle->DoorReady(1,true) || Phase!=ETransfer::Cross || PhaseAge<.8f) return;
        if (!PendingSave || Saving || !Vehicle->DoorReady(-1,false)) return Fail(TEXT("Invalid right transfer"));
        Next(15,true);
        return;
    case 15:
        if (Busy) return;
        if (Driving() || Local.Y<130 || !Vehicle->DoorReady(0,false) || !Snapshot ||
            Snapshot->InCar || FVector::Dist2D(P,Snapshot->Foot)>25 || Snapshot->Revision!=1)
            return Fail(TEXT("Right exit not saved on foot"));
        DoorBlocks[0]->DestroyComponent();
        DoorBlocks[0]=nullptr;
        Next(16,true);
        return;
    case 16: Walk(-332,170); return;
    case 17: Walk(-332,-195); return;
    case 18: Walk(0,-195); return;
    case 19:
    case 23:
        if (!Hero->GetCharacterMovement()->IsMovingOnGround()) return;
        Action(EKeys::F);
        Action(EKeys::F);
        if (Transition<=0 || DoorSide!=-1 || Driving()) return Fail(TEXT("Left entry failed"));
        if (Step==19)
        {
            Action(EKeys::F5);
            if (!PendingSave || Saving) return Fail(TEXT("Entry save did not wait"));
        }
        Next(Step+1);
        return;
    case 20:
        if (!Vehicle->DoorReady(-1,true) || Phase!=ETransfer::Cross || PhaseAge<.28f) return;
        Next(21,Cycles==0);
        if (Cycles==1)
        {
            Action(EKeys::M);
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this,P,Age=Transition](float)
            {
                const bool Frozen=MapOpen && UGameplayStatics::IsGamePaused(this) && Transition==Age &&
                    Phase==ETransfer::Cross && Hero->GetActorLocation().Equals(P,.1) &&
                    Vehicle->DoorReady(-1,true) && PendingSave && !Saving;
                if (MapOpen) Action(EKeys::M);
                if (!Frozen || UGameplayStatics::IsGamePaused(this))
                {
                    Report(TEXT("Transfer did not pause and resume correctly"));
                    Step=101;
                }
                else Report(TEXT("Paused transfer preserved character, door and pending save"));
                return false;
            }),.75f);
        }
        return;
    case 21:
        if (Busy) return;
        if (!Driving() || Hero->GetAttachParentActor()!=Vehicle.Get() || Hero->GetActorEnableCollision() ||
            !Vehicle->DoorReady(0,false) || !Snapshot || !Snapshot->InCar || Snapshot->Revision!=2*Cycles+2)
            return Fail(TEXT("Driver attachment or in-car save failed"));
        Action(EKeys::F);
        Action(EKeys::F);
        if (Transition<=0 || DoorSide!=-1 || !Driving()) return Fail(TEXT("Left exit failed"));
        Next(22);
        return;
    case 22:
    {
        if (Busy) return;
        if (GetPawn()!=Hero.Get() || Hero->GetAttachParentActor() || !Hero->GetActorEnableCollision() ||
            Local.Y>-125 || !Vehicle->DoorReady(0,false) || !Snapshot || Snapshot->InCar ||
            Snapshot->Revision!=2*Cycles+3 || FVector::Dist2D(P,Snapshot->Foot)>25)
            return Fail(TEXT("Left exit or automatic save failed"));
        if (++Cycles<20) return Next(19);
        int32 People=0,Cars=0,Controllers=0;
        for (TActorIterator<AAkademCharacter> It(GetWorld()); It; ++It) ++People;
        for (TActorIterator<AAkademVehicle> It(GetWorld()); It; ++It) ++Cars;
        for (TActorIterator<AAkademPlayerController> It(GetWorld()); It; ++It) ++Controllers;
        if (People!=1 || Cars!=1 || Controllers!=1) return Fail(TEXT("Duplicate actors"));
        Next(23,true);
        return;
    }
    case 24:
        if (Busy) return;
        Action(EKeys::I);
        if (!Driving() || !EngineOn || Reverse) return Fail(TEXT("Restart after transfers failed"));
        Next(25);
        return;
    case 25:
        Move(Local.X<300 ? .3f : -1.f,0,false,false);
        if (Local.X<300 || Stopped<.6f) return;
        if (!Home->IsBlocked(0) || Home->Nearest(P,true)!=0) return Fail(TEXT("Missed overhead door sensor"));
        Action(EKeys::E);
        Next(26);
        return;
    case 26:
        if (StepTime<.6f) return;
        if (!Home->IsBlocked(0) || !Home->IsOpen(0) || Home->Moving()) return Fail(TEXT("Garage door closed on car"));
        Next(27,true);
        return;
    case 27:
        Move(Local.X<755 ? .3f : -1.f,0,false,false);
        if (Local.X<755 || Stopped<.65f) return;
        if (Home->IsBlocked(0) || Home->IsParked(Vehicle) || Home->Nearest(P,true)!=0)
            return Fail(TEXT("Garage not clear after exit"));
        Action(EKeys::E);
        Next(28,true);
        return;
    case 28:
        if (Home->Moving()) return;
        if (Home->IsOpen(0)) return Fail(TEXT("Door stayed open after obstruction cleared"));
        Action(EKeys::E);
        Next(29,true);
        return;
    case 29:
        if (Home->Moving()) return;
        if (!Home->IsOpen(0)) return Fail(TEXT("Garage did not reopen"));
        BrakeKey(true);
        Next(30);
        return;
    case 30:
        if (!IsInputKeyDown(EKeys::S)) return;
        Action(EKeys::R);
        BrakeKey(false);
        if (!Reverse) return Fail(TEXT("Reverse not engaged"));
        Next(31);
        return;
    case 31:
        // Slow down before reaching the painted parking bay.
        Move(Local.X>210 ? .55f : Local.X>34 ? FMath::Clamp((5.f+Speed)*.13f,-.65f,.45f) : -1.f,0,false,false);
        if (Local.X>34 || Stopped<.65f) return;
        if (!Home->IsParked(Vehicle) || Home->IsBlocked(0)) return Fail(TEXT("Reverse parking outside bay"));
        Action(EKeys::E);
        Action(EKeys::I);
        if (EngineOn || Reverse || !PendingSave || Saving) return Fail(TEXT("Save did not wait for garage door"));
        Next(32,true);
        return;
    case 32:
        if (Busy || Home->Moving()) return;
        Snapshot=nullptr;
        ReadSave();
        if (Home->IsOpen(0) || !Home->IsParked(Vehicle) || !Snapshot || !Snapshot->InCar ||
            !Snapshot->ValidSnapshot() || Snapshot->Revision!=42 || Snapshot->Doors!=Home->State() ||
            FVector::Dist2D(Snapshot->Car,P)>25) return Fail(TEXT("Parked state not saved"));
        Next(100,true);
        return;
    }
}
