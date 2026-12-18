#include "AkademGameMode.h"
#include "AkademVehicle.h"
#include "AkademHome.h"
#include "AkademNavigation.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"

void AAkademPlayerController::Tour(float Dt)
{
    const FVector P=GetPawn()->GetActorLocation();
    const bool ParkTour=Test==TEXT("ParkTour");
    const auto Local=Home->GetActorTransform().InverseTransformPosition(P);
    const float Speed=Vehicle->SpeedKmh();
    auto Next=[&](bool Image=false)
    {
        Report(FString::Printf(TEXT("step=%d time=%.2f local=%s speed=%.2f"),Step,Elapsed,*Local.ToString(),Speed));
        if (Image) FScreenshotRequest::RequestScreenshot(ReportDir/FString::Printf(TEXT("tour-%02d.png"),Step),true,false);
        StepTime=0;
        ++Step;
    };
    auto Walk=[&](double X,double Y)
    {
        const auto Dir=Home->Point(X,Y)-P;
        if (Dir.Size2D()<16) {Next(Step==4 || Step==7); return;}
        SetControlRotation(FRotator(-14,Dir.Rotation().Yaw,0));
        Move(1,0,false,false);
    };
    switch(Step)
    {
    case 1:
        if ((Test==TEXT("Tour") || Test==TEXT("LongTour")) && Destination==INDEX_NONE)
        {
            Action(EKeys::M);
            Action(Test==TEXT("LongTour") ? EKeys::Nine : EKeys::Eight);
            Action(EKeys::M);
        }
        Walk(341,-715);
        return;
    case 2: Walk(348,-1092); return;
    case 3: Walk(-377,-1092); return;
    case 4: Walk(-375,-931); return;
    case 5: Walk(0,-826); return;
    case 6: Walk(0,-479); return;
    case 7: Action(EKeys::E); Next(true); return;
    case 8: if(Home->IsOpen(1)) Walk(0,-180); return;
    case 9: Action(EKeys::F); Next(); return;
    case 10: if(Driving()) {Action(EKeys::E); Action(EKeys::I); Next();} return;
    case 11: if(Home->IsOpen(0)) Next(true); return;
    case 12:
        Move(Local.X<865 ? .39f : -1.f,0,false,false);
        if (Local.X>865 && Stopped>.6f) { Action(EKeys::E); Next(true); }
        return;
    case 13:
        if(!Home->IsOpen(2)) return;
        Next();
        break;
    case 15:
        Move(-1,0,false,false);
        if (Stopped>.65f)
        {
            if (!ParkTour && (Destination!=AkademNavigation::Villa || RouteStage!=(Test==TEXT("LongTour") ? 6 : 5)))
            {
                Report(TEXT("Circuit missed a required junction or the final garage approach"));
                Step=101;
                return;
            }
            if (!ParkTour) Action(EKeys::F);
            Next(true);
        }
        return;
    case 16:
        if (!Driving() && !Saving && Snapshot) Next(true);
        return;
    // Pass behind the parked car and retrace the landings up to the bed.
    case 17: Walk(-332,Local.Y); return;
    case 18: Walk(-332,-218); return;
    case 19: Walk(0,-210); return;
    case 20: Walk(0,-491); return;
    case 21: Action(EKeys::E); Next(); return;
    case 22: Walk(0,-826); return;
    case 23: Walk(-375,-931); return;
    case 24: Walk(-377,-1092); return;
    case 25: Walk(348,-1092); return;
    case 26: Walk(341,-715); return;
    case 27: Walk(-60,-675); return;
    case 28: Action(EKeys::E); Next(true); return;
    case 29:
        if (StepTime>1 && !Saving)
        {
            Snapshot=nullptr;
            ReadSave();
            const bool AtHome=Snapshot && Snapshot->Revision>=2 && !Driving() &&
                Home->Nearest(P,false)==AAkademHome::Bed && !Home->IsOpen(1) &&
                FVector::Dist2D(Snapshot->Car,Home->GetActorLocation())<170 &&
                FVector::Dist2D(P,Snapshot->Foot)<30 && FVector::Dist2D(Snapshot->Car,Vehicle->GetActorLocation())<25;
            Report(AtHome ? TEXT("PASS ")+Test : FString(TEXT("FAIL home or save")));
            for (int32 I=0; I<2; ++I) if (UGameplayStatics::DoesSaveGameExist(Slot(I),0))
                UGameplayStatics::DeleteGameInSlot(Slot(I),0);
            UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        }
        return;
    }
    if (TourPath.IsEmpty())
    {
        TArray<FVector2D> Corners;
        if (ParkTour)
        {
            // Follow the very same road and driveway projections as the HUD.
            Destination=2;
            auto Route=AkademNavigation::FindRoute(FVector2D(P),Destination);
            Report(FString::Printf(TEXT("ParkTour to Akadempark: %.1f m, %d vertices"),Route.Metres,Route.Points.Num()));
            Corners=MoveTemp(Route.Points);
            if (Corners.Num()<2) { Next(); return; }
        }
        else
        {
            // Follow the exact itinerary previewed by 8/9, including the
            // junction with the driveway and the final return to the garage.
            const auto Route=AkademNavigation::Guidance(FVector2D(P),Destination,RouteStage);
            if (!AkademNavigation::IsLoop(Destination) || RouteStage!=0 || Route.Points.Num()<2)
            {
                Step=101;
                return;
            }
            Report(FString::Printf(TEXT("Circuit key=%d, %.1f m from gate, %d vertices"),
                Destination+1,Route.Metres,Route.Points.Num()));
            Corners=Route.Points;
        }
        for(int32 I=1; I<Corners.Num(); ++I)
        {
            const FVector2D AB=Corners[I]-Corners[I-1];
            int32 N=FMath::CeilToInt(AB.Size()/150);
            for(int32 K=1; K<=N; ++K) TourPath.Add(Corners[I-1]+AB*(double(K)/N));
        }
    }
    const FVector2D Here(P);
    const int32 End=TourPath.Num()-1;
    // A turning circle cuts inside a sharp corner. Progress by projection onto
    // nearby segments, without chasing a point that is now behind the vehicle.
    int32 Closest=PathIndex;
    double Distance=FVector2D::Distance(Here,TourPath[Closest]);
    for (int32 I=PathIndex+1; I<=FMath::Min(End,PathIndex+9); ++I)
    {
        const double Delta=FVector2D::Distance(Here,TourPath[I]);
        if(Delta<Distance) { Closest=I; Distance=Delta; }
    }
    if(Closest>PathIndex && Distance<730) { PathIndex=Closest; StepTime=0; }
    while (PathIndex<End && (TourPath[PathIndex]-Here).Size()<195) {++PathIndex; StepTime=0;}
    if (PathIndex==End && (TourPath[End]-Here).Size()<110) { Next(); return; }
    auto Aim=[&](int32 Offset)
    {
        const auto Dir=TourPath[FMath::Min(End,PathIndex+Offset)]-Here;
        const double DesiredYaw=FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X));
        return FRotator::NormalizeAxis(DesiredYaw-Vehicle->GetActorRotation().Yaw);
    };
    const double Yaw=Aim(3);
    const double Turn=FMath::Abs(FRotator::NormalizeAxis(Aim(17)-Yaw));
    const float Wanted=(End-PathIndex<12) ? 8.f : (Turn>16 || FMath::Abs(Yaw)>13 ? 17.f : Speed>20 && Turn>5 ? 32.f : 54.f);
    const float Power=FMath::Clamp((Wanted-Speed)*.095f,-.85f,.7f);
    Move(Power,FMath::Clamp(float(Yaw/32),-1.f,1.f),false,false);
    if (PathIndex>=NextMark)
    {
        const auto Route=AkademNavigation::Guidance(Here,Destination,RouteStage);
        const auto Instruction=AkademNavigation::NextTurn(Route,FVector2D(Vehicle->GetActorForwardVector()));
        Report(FString::Printf(TEXT("route %d/%d at %s kmh %.1f stage=%d remaining=%.1f turn=%s %.1fm"),
            PathIndex,End,*P.ToString(),Speed,RouteStage,Route.Metres,Instruction.Text,Instruction.Metres));
        FScreenshotRequest::RequestScreenshot(ReportDir/FString::Printf(TEXT("street-%04d.png"),PathIndex),true,false);
        // Capture the towers on the final approach as well as at the stop.
        NextMark+=ParkTour && End-PathIndex<350 ? 68 : 380;
    }
}
