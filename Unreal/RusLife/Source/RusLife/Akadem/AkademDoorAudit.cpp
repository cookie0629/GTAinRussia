#include "AkademGameMode.h"
#include "AkademHome.h"
#include "UnrealClient.h"

void AAkademPlayerController::DoorAudit(float Dt)
{
    // Start with the same bedroom, staircase and garage entrance as Tour.
    if (Step<=7) { Tour(Dt); return; }
    const FVector P=GetPawn()->GetActorLocation();
    const FVector Local=Home->GetActorTransform().InverseTransformPosition(P);
    auto Next=[&](bool Image=false)
    {
        Report(FString::Printf(TEXT("step=%d time=%.2f local=%s mask=%d garage=%.3f obstructed=%d"),
            Step,Elapsed,*Local.ToString(),Home->State(),Home->DoorProgress(0),Home->DoorObstructed(0)));
        if (Image) FScreenshotRequest::RequestScreenshot(ReportDir/FString::Printf(TEXT("doors-%02d.png"),Step),true,false);
        StepTime=0;
        ++Step;
    };
    auto Fail=[&](const TCHAR* Reason)
    {
        Report(FString::Printf(TEXT("FAIL step=%d local=%s %s"),Step,*Local.ToString(),Reason));
        Step=101;
    };
    auto Walk=[&](double X,double Y)
    {
        const FVector Dir=Home->Point(X,Y)-P;
        if (Dir.Size2D()<10) { Next(); return; }
        SetControlRotation(FRotator(-14,Dir.Rotation().Yaw,0));
        Move(1,0,false,false);
    };
    auto Use=[&](int32 Door,bool Blocked=false)
    {
        if (StepTime<.2f) return;
        if (Home->Nearest(P,false,GetControlRotation().Vector())!=Door || Home->IsBlocked(Door)!=Blocked)
            return Fail(TEXT("wrong target or threshold occupancy"));
        const uint8 Before=Home->State();
        Action(EKeys::E);
        if (Home->State()!=(Blocked ? Before : Before^(1<<Door)) ||
            Home->DoorObstructed(Door)!=Blocked || (Blocked && !Home->IsOpen(Door)))
            return Fail(TEXT("unexpected E action"));
        Next(Blocked);
    };
    switch (Step)
    {
    case 8: if (Home->IsOpen(1)) Walk(0,-187); return;
    case 9: Walk(308,-180); return;
    case 10: Walk(308,-72); return;
    case 11: Use(0); return;
    case 12: if (!Home->Moving()) Use(0); return;
    case 13:
        if (Home->DoorProgress(0)<.999f && !Home->DoorObstructed(0)) Next(true);
        return;
    case 14: Walk(387,-72); return;
    case 15:
        if (Home->Moving()) return;
        if (!Home->IsOpen(0) || !Home->DoorObstructed(0)) return Fail(TEXT("garage did not reverse"));
        Use(0,true);
        return;
    case 16: Walk(525,-72); return;
    case 17: Use(0); return;
    case 18:
        if (Home->Moving()) return;
        if (Home->DoorProgress(0)!=0.f || Home->DoorObstructed(0)) return Fail(TEXT("garage did not reclose"));
        Next(true);
        return;
    case 19: Walk(1380,0); return;
    case 20: Use(2); return;
    case 21: if (!Home->Moving()) Walk(1510,0); return;
    case 22: Use(2,true); return;
    case 23: Walk(1640,0); return;
    case 24: Walk(1380,0); return;
    case 25: Use(2); return;
    case 26: Walk(900,-660); return;
    case 27: Walk(570,-660); return;
    case 28: Use(3); return;
    case 29: if (!Home->Moving()) Walk(450,-660); return;
    case 30: Use(3,true); return;
    case 31: Walk(300,-660); return;
    case 32: Use(3); return;
    case 33: Walk(0,-479); return;
    case 34: Use(1); return;
    case 35:
        if (Home->Moving()) return;
        for (int32 I=0; I<4; ++I)
            if (Home->DoorProgress(I)!=0.f || Home->DoorObstructed(I))
                return Fail(TEXT("door not reset after walk"));
        Next(true);
        Step=100;
        return;
    }
}
