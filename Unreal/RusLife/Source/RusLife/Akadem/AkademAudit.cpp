#include "AkademGameMode.h"
#include "AkademVehicle.h"
#include "AkademHome.h"
#include "AkademDistrict.h"
#include "AkademNavigation.h"
#include "Camera/CameraActor.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void AAkademPlayerController::Report(const FString& Line)
{
    FFileHelper::SaveStringToFile(Line+TEXT("\n"),*(ReportDir/TEXT("route.txt")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
}

void AAkademPlayerController::Audit(float Dt)
{
    Elapsed+=Dt;
    StepTime+=Dt;
    const float Speed=Vehicle->SpeedKmh();
    PeakSpeed=FMath::Max(PeakSpeed,Speed);
    const FVector P=GetPawn()->GetActorLocation();
    const auto AutoPos=Vehicle->GetActorLocation();
    FFileHelper::SaveStringToFile(FString::Printf(TEXT("%.4f,%.4f,%.2f,%d,%.1f,%.1f,%.1f,%.2f\n"),
        Elapsed,Dt*1000.f,Speed,Step,AutoPos.X,AutoPos.Y,AutoPos.Z,Vehicle->GetActorRotation().Yaw),
        *(ReportDir/TEXT("frametimes.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    auto Finish=[&](bool Pass)
    {
        for(int32 I=0;I<2;++I) if (UGameplayStatics::DoesSaveGameExist(Slot(I),0))
            UGameplayStatics::DeleteGameInSlot(Slot(I),0);
        Report(Pass ? TEXT("PASS ")+Test : FString::Printf(TEXT("FAIL %s step=%d pos=%s velocity=%f peak=%.2f yaw=%.2f"),
            *Test,Step,*P.ToString(),Speed,PeakSpeed,Vehicle->GetActorRotation().Yaw));
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
    };
    auto Next=[&](bool Capture=false)
    {
        Report(FString::Printf(TEXT("step=%d elapsed=%.2f pos=%s speed=%.2f yaw=%.2f"),Step,Elapsed,
            *P.ToString(),Speed,Vehicle->GetActorRotation().Yaw));
        if(Capture)
            FScreenshotRequest::RequestScreenshot(ReportDir/FString::Printf(TEXT("step-%02d.png"),Step),true,false);
        StepTime=0;
        ++Step;
    };
    if(StepTime>(Test==TEXT("Grade") ? 66 : 22) || P.Z < -100 || !Hero->HasAvatar()) {Finish(false); return;}
    auto Key=[&](FKey Button,bool Down)
    {
        InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
            Button,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    if (Step==0)
    {
        if (Elapsed<2) return;
        int32 Players=0,Cars=0;
        for(TActorIterator<AAkademCharacter> A(GetWorld()); A; ++A) ++Players;
        for(TActorIterator<AAkademVehicle> V(GetWorld()); V; ++V) ++Cars;
        if(Players!=1 || Cars!=1 || !Stopped || Driving()) { Finish(false); return; }
        Report(FString::Printf(TEXT("portrait=%d"),Hero->HasPortrait()));
        if (Test==TEXT("Smoke")) Key(EKeys::W,true);
        if (Test==TEXT("Drive")) Key(EKeys::D,true);
        Next(true);
        return;
    }
    if(Test==TEXT("Slalom") || Test==TEXT("Doors"))
    {
        if (Step>=100) Finish(Step==100);
        else if (Test==TEXT("Slalom")) Slalom(Dt);
        else DoorAudit(Dt);
        return;
    }
    if(Test==TEXT("Grade") || Test.StartsWith(TEXT("Brake")))
    {
        auto* M=CastChecked<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent());
        if (M->GetNumWheels()!=4) {Finish(false);return;}
        int32 Contacts=0;
        for (int32 I=0;I<4;++I) Contacts+=M->GetWheelState(I).bInContact;
        if (Test==TEXT("Grade"))
        {
            if (Step==1) {Initial=Vehicle->GetActorLocation();Next(true);return;}
            const double Drift=FVector::Dist(Initial,Vehicle->GetActorLocation());
            if (Contacts!=4 || Drift>=10 || Vehicle->GetActorRotation().Pitch<4 || StepTime>=60)
            {
                Report(FString::Printf(TEXT("8%% parked %.2fs drift %.3f cm pitch %.3f contacts %d"),
                    StepTime,Drift,Vehicle->GetActorRotation().Pitch,Contacts));
                Finish(Contacts==4 && Drift<10 && Vehicle->GetActorRotation().Pitch>=4 && StepTime>=60);
            }
            return;
        }
        if (Step==1)
        {
            Action(EKeys::F);
            Next();
            return;
        }
        if (Step==2)
        {
            if (!Driving()) return;
            Action(EKeys::I);
            FFileHelper::SaveStringToFile(TEXT("t,kmh,gear,steer,contacts,fl_rad_s,fr_rad_s,rl_rad_s,rr_rad_s,brake\n"),
                *(ReportDir/TEXT("wheels.csv")));
            Next();
            return;
        }
        if (!EngineOn || !Driving() || P.X>23000) {Finish(false);return;}
        FFileHelper::SaveStringToFile(FString::Printf(TEXT("%.4f,%.3f,%d,%.3f,%d,%.3f,%.3f,%.3f,%.3f,%.3f\n"),
            Elapsed,Speed,M->GetCurrentGear(),M->Wheels[0]->GetSteerAngle(),Contacts,
            M->Wheels[0]->GetWheelAngularVelocity(),M->Wheels[1]->GetWheelAngularVelocity(),
            M->Wheels[2]->GetWheelAngularVelocity(),M->Wheels[3]->GetWheelAngularVelocity(),M->GetBrakeInput()),
            *(ReportDir/TEXT("wheels.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
        if (Step%2)
        {
            if (Speed<40) {Move(.9f,0,false,false);return;}
            Initial=P;
            Move(-1,0,false,false);
            Next();
            return;
        }
        Move(-1,0,false,false);
        if (Stopped<.6f) return;
        const double Distance=FVector::Dist2D(P,Initial)*.01;
        Report(FString::Printf(TEXT("braking %d/5 distance %.3f m contact %d"),(Step-2)/2,Distance,Contacts));
        if (Contacts!=4 || Distance<8 || Distance>16) {Finish(false);return;}
        if (Step==12) Finish(true);
        else Next();
        return;
    }
    if(Test==TEXT("Garage") && Step>=11)
    {
        if (Step>=100) Finish(Step==100);
        else Garage(Dt);
        return;
    }
    if(Test==TEXT("Sights"))
    {
        // These stationary checks move a spectator camera, never the hero or
        // vehicle. Driving continuity is checked separately in Tour/LongTour.
        if(Step==1)
        {
            int32 Blocked=0;
            for(const auto& Road:AkademDistrict::Roads())
            {
                const FVector A(Road.Start,114), B(Road.End,114);
                FHitResult Hit;
                if (GetWorld()->SweepSingleByChannel(Hit,A,B,(B-A).Rotation().Quaternion(),ECC_Vehicle,
                    FCollisionShape::MakeBox(FVector(10,96,87))))
                {
                    Report(FString::Printf(TEXT("Blocked %s -> %s hit %s at %s"),*A.ToString(),*B.ToString(),
                        *GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString()));
                    ++Blocked;
                }
            }
            Report(FString::Printf(TEXT("Road clearance %d segments; %d obstructions"),AkademDistrict::Roads().Num(),Blocked));
            if (Blocked!=0) {Finish(false); return;}
            const auto Stops=AkademNavigation::Stops();
            for(int32 A=0; A<Stops.Num(); ++A)
                for(int32 B=0; B<Stops.Num(); ++B)
                {
                    const auto Path=AkademNavigation::FindRoute(Stops[A].Position,B);
                    const auto Back=AkademNavigation::FindRoute(Stops[B].Position,A);
                    if(Path.Points.IsEmpty() || !Path.Points.Last().Equals(Stops[B].Position,1.)
                        || Path.Arrived()!=(A==B) || FMath::Abs(Path.Metres-Back.Metres)>.1)
                    { Finish(false);return; }
                    if(A==4) Report(FString::Printf(TEXT("to %s: %.1f metres"),Stops[B].Name,Path.Metres));
                }
            if (!AkademNavigation::FindRoute(FVector2D(P),-1).Points.IsEmpty()) {Finish(false);return;}
            Action(EKeys::M);
            if(!MapOpen || !UGameplayStatics::IsGamePaused(this)) {Finish(false); return;}
            const FKey Selections[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
            for (int32 I : {1,2,3,4,5,6,7,0,3})
            {
                Action(Selections[I]);
                if(Destination!=I-1) {Finish(false); return;}
            }
            if (Stops.Num()!=7) {Finish(false);return;}
            Report(TEXT("49 route pairs and map selection passed"));
            const FVector2D GarageXY(Home->GetActorLocation());
            for (const auto Button : {EKeys::Eight,EKeys::Nine})
            {
                Action(Button);
                const bool Long=Button==EKeys::Nine;
                const auto Route=AkademNavigation::Guidance(GarageXY,Destination,RouteStage);
                const auto First=AkademNavigation::NextTurn(Route,FVector2D(Home->GetActorForwardVector()));
                Report(FString::Printf(TEXT("Circuit %d: %.2f m, %d nodes, first turn %d at %.1f m"),
                    Destination+1,Route.Metres,Route.Points.Num(),First.Side,First.Metres));
                int32 Stage=0;
                if (Destination!=(Long ? AkademNavigation::LongLoop : AkademNavigation::ShortLoop)
                    || RouteStage!=0 || Route.Arrived() || First.Side!=-1 || FMath::Abs(First.Metres-44.)>1.
                    || FMath::Abs(Route.Metres-(Long ? 5696.35 : 3282.33)-88.)>1.
                    || !Route.Points.Last().Equals(GarageXY,1.)
                    || AkademNavigation::Advance(GarageXY,Destination,Stage) || Stage!=0)
                {Finish(false);return;}
                auto Outbound=AkademNavigation::Guidance(FVector2D(Home->Point(4400,0)),Destination,1);
                const auto NextCorner=AkademNavigation::NextTurn(Outbound,FVector2D(-.607,-.795));
                const auto WrongWay=AkademNavigation::NextTurn(Outbound,FVector2D(.607,.795));
                if (NextCorner.Side!=1 || NextCorner.Metres<640 || NextCorner.Metres>680 ||
                    !NextCorner.Street || FCString::Strcmp(NextCorner.Street,TEXT("улица Ильича"))!=0 ||
                    WrongWay.Side!=2) {Finish(false);return;}
                const auto Away=AkademNavigation::Guidance(Stops[2].Position,Destination,Stage);
                if (Away.Metres<=Route.Metres || !Away.Points.Last().Equals(GarageXY,1.))
                {Finish(false);return;}
                for (int32 I=0; I<Route.Points.Num(); ++I)
                {
                    const bool Done=AkademNavigation::Advance(Route.Points[I],Destination,Stage);
                    if (Done!=(I==Route.Points.Num()-1)) {Finish(false);return;}
                }
                if (Stage!=(Long ? 6 : 5)) {Finish(false);return;}
                Action(EKeys::Zero);
                if (Destination!=INDEX_NONE || RouteStage!=0) {Finish(false);return;}
            }
            Action(EKeys::Eight);
            Report(TEXT("Both circuits, turn at driveway, distant approach, completion and cancellation passed"));
            Next(true);
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float)
            {
                Action(EKeys::M);
                return false;
            }),.85f);
            return;
        }
        const FVector Focus=Hero->GetActorLocation()-FVector(0,0,2);
        const auto Place=[&](FVector V){return Focus+Home->GetActorRotation().RotateVector(V);};
        auto Villa=[&](FVector V){ return Home->Point(V.X,V.Y,V.Z); };
        auto SUV=[&](FVector V){ return Vehicle->GetActorTransform().TransformPosition(V); };
        struct FView {FVector Eye,Target;float Angle;};
        const FView Views[]={
            {Place({355,0,16}),Focus,57},
            {Place({18,-355,16}),Focus,57},
            {Place({-193,-264,22}),Focus,61},
            {Place({147,-45,72}),Focus+FVector(0,0,65),39},
            {{70400,-53400,350},{74950,-61880,2350},74},
            {{71360,-56200,200},{74030,-60000,760},71},
            {{233780,58200,300},{241300,68350,2790},78},
            {{230450,62800,760},{241300,68350,2510},77},
            {{275200,30100,320},{269000,30200,815},73},
            {{258900,29200,255},{263800,28820,837},72},
            {{111300,-57300,280},{113610,-52600,730},79},
            {{120900,-56200,3800},{123400,-49100,620},88},
            {{124100,-47700,235},{122840,-44250,710},75},
            {{130300,-56600,250},{132520,-52530,765},85},
            {{1602,2095,330},{-3908,4690,550},77},
            {{32167,-23402,425},{32414,-30504,470},88},
            {{-1157,2198,207},{-4200,3654,410},75},
            {{42281,-32238,226},{36929,-33818,420},77},
            {Villa({1370,190,285}),Villa({160,-720,300}),87},
            {Villa({982,-476,160}),Villa({450,-663,145}),73},
            {Villa({335,238,180}),Villa({-42,0,115}),86},
            {Villa({244,-915,489}),Villa({-317,-624,420}),74},
            {SUV({-310,-325,123}),SUV({0,-37,14}),78},
            {SUV({40,46,56}),SUV({67,-31,24}),95},
            {SUV({353,-31,33}),SUV({246,0,8}),52},
            {SUV({-356,34,38}),SUV({-247,0,13}),55},
            {SUV({18,-34,48}),SUV({55,-44,31.5}),62},
            {SUV({161,-191,-34}),SUV({144.5,-100,-58}),56},
            {{52649,-40246,183},{54312,-40385,151},65},
            {{120226,-57907,176},{121614,-57235,145},72},
            {{222989,-12672,183},{220628,-10821,160},76},
            {{175909,22512,185},{174094,22427,148},65},
            {{26975,-20812,180},{29416,-22558,164},77}
        };
        const int32 Index=Step-2;
        if(Index>=UE_ARRAY_COUNT(Views))
        {
            if(StepTime>1) Finish(!MapOpen && FVector::Dist2D(P,Initial)<10);
            return;
        }
        auto* Review=Cast<ACameraActor>(GetViewTarget());
        if (!Review)
        {
            Review=GetWorld()->SpawnActor<ACameraActor>();
            SetViewTarget(Review);
            GetHUD()->bShowHUD=false;
        }
        const FView& View=Views[Index];
        Review->SetActorLocationAndRotation(View.Eye,(View.Target-View.Eye).Rotation());
        Review->GetCameraComponent()->SetFieldOfView(View.Angle);
        if(StepTime>1.25f) Next(true);
        return;
    }
    if(Test==TEXT("Smoke"))
    {
        if(Step==1)
        {
            if(FVector::Dist2D(Initial,P)>95)
            {
                const double Bend=Hero->FringeBendCm();
                Report(FString::Printf(TEXT("walking fringe response %.3f cm"),Bend));
                if (Bend<.01 || Bend>.951) {Finish(false);return;}
                Key(EKeys::W,false);
                Save();
                Next();
            }
        }
        else if(Step==2 && !Saving && Snapshot)
        {
            Save();
            Next(true);
        }
        else if(Step==3 && StepTime>1 && !Saving)
        {
            const bool OK=Snapshot && Snapshot->Revision==2 && ActiveSlot==1;
            Snapshot=nullptr;
            ReadSave();
            if (!OK || !Snapshot || Snapshot->Revision!=2 || FVector::Dist2D(P,Snapshot->Foot)>=45)
            { Finish(false); return; }
            // Damage only the checksummed data in the newest, isolated test slot.
            Snapshot->Checksum ^= 1;
            if (!UGameplayStatics::SaveGameToSlot(Snapshot,Slot(ActiveSlot),0)) {Finish(false);return;}
            Snapshot=nullptr;
            ReadSave();
            if (!Snapshot || Snapshot->Revision!=1 || ActiveSlot!=0) {Finish(false);return;}
            Report(TEXT("Recovered previous revision after bad checksum"));
            auto* Future=DuplicateObject<UAkademSaveGame>(Snapshot,this);
            Future->Schema=2;
            Future->Revision=3;
            Future->Checksum=Future->Digest();
            if (!UGameplayStatics::SaveGameToSlot(Future,Slot(1),0)) {Finish(false);return;}
            Snapshot=nullptr;
            ReadSave();
            Save();
            const auto* Protected=Cast<UAkademSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot(1),0));
            if (!ProtectedSlot || Saving || PendingSave || !Snapshot || Snapshot->Revision!=1 ||
                !Protected || Protected->Schema!=2 || Protected->Digest()!=Future->Checksum ||
                Protected->Checksum!=Future->Checksum) {Finish(false);return;}
            Report(TEXT("Newer schema is read-only; both isolated revisions preserved"));
            Hero->Arm->SetRelativeLocation(FVector(0,0,64));
            Hero->Arm->SocketOffset=FVector::ZeroVector;
            Hero->Arm->TargetOffset=FVector::ZeroVector;
            SetControlRotation(FRotator(-3,Hero->GetActorRotation().Yaw+180,0));
            Next();
        }
        else if (Step==4 && StepTime>.8f)
        {
            Next(true);
        }
        else if (Step==5 && StepTime>.35f)
        {
            SetControlRotation(FRotator(-5,Hero->GetActorRotation().Yaw+115,0));
            Next();
        }
        else if (Step==6 && StepTime>.6f) Next(true);
        else if (Step==7 && StepTime>.6f)
        {
            Finish(true);
        }
        return;
    }
    if(Test==TEXT("Drive"))
    {
        switch (Step)
        {
        case 1: if (StepTime>.43f) {Key(EKeys::D,false); Key(EKeys::F,true); Next();} break;
        case 2:
            if (Driving())
            {
                Key(EKeys::F,false);
                Key(EKeys::I,true);
                Key(EKeys::L,true);
                SetControlRotation(FRotator(-5,169,0));
                // Review the driving pose from the passenger side before moving.
                auto* Cabin=GetWorld()->SpawnActor<ACameraActor>();
                const FTransform Frame=Vehicle->GetActorTransform();
                const FVector Eye=Frame.TransformPosition({66,65,57});
                Cabin->SetActorLocationAndRotation(Eye,(Frame.TransformPosition({33,-44,37})-Eye).Rotation());
                Cabin->GetCameraComponent()->SetFieldOfView(82);
                SetViewTarget(Cabin);
                GetHUD()->bShowHUD=false;
                Next();
            }
            break;
        case 3:
            if (EngineOn && Headlights && StepTime>.8f)
            {
                Key(EKeys::I,false);
                Key(EKeys::L,false);
                Key(EKeys::W,true);
                Next(true);
            }
            break;
        case 4:
            if (GetViewTarget()!=Vehicle)
            {
                SetViewTarget(Vehicle);
                GetHUD()->bShowHUD=true;
            }
            if (Speed>28) {Key(EKeys::F,true); Key(EKeys::D,true); Key(EKeys::W,false); Next(true);}
            break;
        case 5:
            if (!Driving() || Transition>0) { Finish(false); break; }
            if (Vehicle->GetActorRotation().Yaw>7)
            {
                Key(EKeys::F,false); Key(EKeys::D,false); Key(EKeys::S,true); Next();
            }
            break;
        case 6: if (Stopped>.6f) {Key(EKeys::R,true); Next(true);} break;
        case 7: if (Reverse) {Key(EKeys::R,false); Key(EKeys::S,false); Key(EKeys::W,true); Next();} break;
        case 8: if (Speed< -6) {Key(EKeys::W,false); Key(EKeys::S,true); Next();} break;
        case 9: if (Stopped>.55f) {Key(EKeys::S,false); Key(EKeys::F,true); Next();} break;
        case 10: if (!Driving() && !Saving && Snapshot) {Key(EKeys::F,false); Next(true);} break;
        case 11:
            if (StepTime>1)
            {
                Action(EKeys::M);
                if (!MapOpen || !UGameplayStatics::IsGamePaused(this)) {Finish(false);break;}
                Action(EKeys::Home);
                Next();
            }
            break;
        case 12:
            if (StepTime>1) Finish(!Driving() && !MapOpen && PeakSpeed>28 && Snapshot->Revision>0 &&
                Vehicle->GetActorLocation().Size2D()<10 && FVector::Dist2D(P,Home->Point(0,-195))<10);
            break;
        }
        return;
    }
    if(Test==TEXT("ParkTour") && Step==16)
    {
        if(StepTime<1) return;
        const auto Route=AkademNavigation::FindRoute(FVector2D(P),Destination);
        const double Distance=FVector2D::Distance(FVector2D(P),AkademNavigation::Stops()[2].Position);
        Report(FString::Printf(TEXT("Academpark stop: %.2f m from goal, peak %.1f km/h"),Distance/100.,PeakSpeed));
        if (!Driving() || Stopped<=.65f || PeakSpeed<=28 || Destination!=2 || !Route.Arrived() || Distance>=300)
        { Finish(false); return; }
        Save();
        Next();
        return;
    }
    if(Test==TEXT("ParkTour") && Step==17)
    {
        if(Saving) return;
        Snapshot=nullptr;
        ReadSave();
        if (!Snapshot || !Snapshot->InCar || FVector::Dist2D(Snapshot->Car,P)>=25) {Finish(false);return;}
        Action(EKeys::F);
        Next();
        return;
    }
    if(Test==TEXT("ParkTour") && Step==18)
    {
        if (Driving() || Saving || !Snapshot || Snapshot->InCar) return;
        // Walk back along the verge beside the approach, away from the car.
        SetControlRotation(FRotator(-12,Vehicle->GetActorRotation().Yaw+180,0));
        if (FVector::Dist2D(P,Vehicle->GetActorLocation())<2000) Move(1,0,true,false);
        else Next();
        return;
    }
    if(Test==TEXT("ParkTour") && Step==19)
    {
        if (StepTime>.8f) { Save(); Next(true); }
        return;
    }
    if(Test==TEXT("ParkTour") && Step==20)
    {
        if (Saving || StepTime<.8f) return;
        if (!Snapshot || Snapshot->InCar || Snapshot->Revision<3 || FVector::Dist(P,Snapshot->Foot)>10)
        {Finish(false);return;}
        Report(FString::Printf(TEXT("parked car=%s yaw=%.2f foot=%s revision=%d"),
            *Snapshot->Car.ToString(),Snapshot->CarYaw,*Snapshot->Foot.ToString(),Snapshot->Revision));
        Report(TEXT("RESTART ParkTour"));
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        return;
    }
    if(Test==TEXT("ResumePark"))
    {
        if (Step==4)
        {
            if (Transition>0) return;
            Test=TEXT("ParkTour");
            Finish(Driving() && Hero->GetAttachParentActor()==Vehicle.Get() &&
                Vehicle->DoorReady(0,false) && !EngineOn);
            return;
        }
        if (!Snapshot || Snapshot->InCar || Snapshot->Revision<3 || Driving() || EngineOn || Reverse ||
            Headlights!=Snapshot->Lights || !Vehicle->DoorReady(0,false) ||
            FVector2D::Distance(FVector2D(Snapshot->Car),AkademNavigation::Stops()[2].Position)>325)
        {Finish(false);return;}
        if (Step==1)
        {
            const double Error=FVector::Dist(Snapshot->Car,Vehicle->GetActorLocation());
            const double Angle=FMath::Abs(FRotator::NormalizeAxis(Snapshot->CarYaw-Vehicle->GetActorRotation().Yaw));
            const double FootError=FVector::Dist(P,Snapshot->Foot);
            Report(FString::Printf(TEXT("restored car %.2f cm yaw %.3f deg hero %.2f cm distance %.1f m"),
                Error,Angle,FootError,FVector::Dist2D(P,Vehicle->GetActorLocation())*.01));
            if (Error>=25 || Angle>=3 || FootError>=25 || FVector::Dist2D(P,Vehicle->GetActorLocation())<1950)
            {Finish(false);return;}
            Next();
            return;
        }
        const FVector Door=Vehicle->GetActorTransform().TransformPosition({-56,-163,0});
        SetControlRotation(FRotator(-10,(Door-P).Rotation().Yaw,0));
        if (Step==2)
        {
            if (CanEnter()) Next(true);
            else Move(1,0,false,false);
        }
        else if (Step==3 && StepTime>.6f)
        {
            if (!CanEnter()) {Finish(false);return;}
            Action(EKeys::F);
            Next();
        }
        return;
    }
    if (Step==101) {Finish(false);return;}
    Tour(Dt);
}
