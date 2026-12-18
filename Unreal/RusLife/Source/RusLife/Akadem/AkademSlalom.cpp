#include "AkademGameMode.h"
#include "AkademVehicle.h"
#include "AkademHome.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void AAkademPlayerController::Slalom(float Dt)
{
    constexpr int32 Count=5;
    constexpr double First=4200, Interval=1600, Last=First+(Count-1)*Interval;
    constexpr double Amplitude=265, Start=2500, End=12300, Stop=13200;
    const FVector P=Vehicle->GetActorLocation();
    const float Speed=Vehicle->SpeedKmh();
    auto Next=[&](int32 State)
    {
        Step=State;
        StepTime=0;
    };
    auto Fail=[&](const TCHAR* Reason)
    {
        Report(FString::Printf(TEXT("%s run=%d phase=%d gate=%d pos=%s speed=%.2f"),
            Reason,Cycles+1,Step,NextMark,*P.ToString(),Speed));
        Next(101);
    };
    if (Step==1)
    {
        Action(EKeys::F);
        Next(2);
        return;
    }
    if (Step==2)
    {
        if (!Driving()) return;
        Action(EKeys::I);
        auto* Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
        auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if (!Cone || !Finish) return Fail(TEXT("Missing cone assets"));
        auto* Orange=UMaterialInstanceDynamic::Create(Finish,Home.Get());
        Orange->SetVectorParameterValue(TEXT("Color"),FLinearColor(1,.16f,.015f));
        for (int32 I=0;I<Count;++I)
        {
            auto* Marker=NewObject<UStaticMeshComponent>(Home.Get());
            Marker->SetupAttachment(Home->GetRootComponent());
            Marker->SetStaticMesh(Cone);
            Marker->SetMaterial(0,Orange);
            Marker->SetRelativeLocation({First+I*Interval,0,45});
            Marker->SetRelativeScale3D({.4,.4,.9});
            Marker->SetCollisionProfileName(TEXT("BlockAllDynamic"));
            Marker->SetCanEverAffectNavigation(false);
            Marker->RegisterComponent();
        }
        // Sample the desired rear-axle trace in centimetres. Both ends of
        // the wave have straight approaches for braking and changing gear.
        for (double X=0;X<=Stop+800;X+=50)
        {
            double Y=0;
            if (X>=First && X<=Last) Y=Amplitude*FMath::Cos(UE_DOUBLE_PI*(X-First)/Interval);
            else if (X>Start && X<First) Y=Amplitude*FMath::SmoothStep(Start,First,X);
            else if (X>Last && X<End) Y=Amplitude*(1.-FMath::SmoothStep(Last,End,X));
            TourPath.Emplace(X,Y);
        }
        NextMark=0;
        FFileHelper::SaveStringToFile(TEXT("t,run,phase,x_cm,y_cm,yaw,kmh,gear,steer_deg,contacts,fl_rad_s,fr_rad_s,rl_rad_s,rr_rad_s,nearest_cone_gap_cm,power,steer_input\n"),
            *(ReportDir/TEXT("slalom.csv")));
        Next(3);
        return;
    }
    if (!Driving() || !EngineOn) return Fail(TEXT("Driver lost control"));
    auto* M=CastChecked<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent());
    if (M->GetNumWheels()!=4) return Fail(TEXT("Missing wheel"));
    int32 Contacts=0;
    for (int32 I=0;I<4;++I) Contacts+=M->GetWheelState(I).bInContact;
    // Check the complete swept pass, including overhang and mirrors. The
    // padded rectangular footprint is more conservative than the Chaos hull.
    const FRotator Heading(0,Vehicle->GetActorRotation().Yaw,0);
    double Gap=DBL_MAX;
    for (int32 I=0;I<Count;++I)
    {
        const FVector Local=Heading.UnrotateVector(FVector(First+I*Interval-P.X,-P.Y,0));
        const double DX=FMath::Max(0.,FMath::Abs(Local.X)-250.);
        const double DY=FMath::Max(0.,FMath::Abs(Local.Y)-110.);
        Gap=FMath::Min(Gap,FMath::Sqrt(DX*DX+DY*DY)-20.);
    }
    auto Control=[&](float Power,float Steering)
    {
        Move(Power,Steering,false,false);
        FFileHelper::SaveStringToFile(FString::Printf(TEXT("%.4f,%d,%d,%.2f,%.2f,%.2f,%.3f,%d,%.3f,%d,%.3f,%.3f,%.3f,%.3f,%.2f,%.3f,%.3f\n"),
            Elapsed,Cycles+1,Step,P.X,P.Y,Heading.Yaw,Speed,M->GetCurrentGear(),M->Wheels[0]->GetSteerAngle(),Contacts,
            M->Wheels[0]->GetWheelAngularVelocity(),M->Wheels[1]->GetWheelAngularVelocity(),
            M->Wheels[2]->GetWheelAngularVelocity(),M->Wheels[3]->GetWheelAngularVelocity(),Gap,Power,Steering),
            *(ReportDir/TEXT("slalom.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    };
    if (Gap<=0 || Contacts!=4 || P.X>18500 || P.Y< -3800 || P.Y>455)
    {
        Control(-1,0);
        return Fail(Gap<=0 ? TEXT("Cone contact") : TEXT("Left test course or lost tyre contact"));
    }
    auto BrakeKey=[&](bool Down)
    {
        InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
            EKeys::S,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    if (Step==4 || Step==7)
    {
        Control(-1,0);
        if (Stopped<.65f) return;
        Report(FString::Printf(TEXT("run=%d %s brake=%.2f m stopped=%s"),Cycles+1,
            Reverse ? TEXT("R") : TEXT("D"),FVector::Dist2D(Initial,P)/100.,*P.ToString()));
        BrakeKey(true);
        Next(Step+1);
        return;
    }
    if (Step==5 || Step==8)
    {
        Control(-1,0);
        if (!IsInputKeyDown(EKeys::S)) return;
        Action(EKeys::R);
        BrakeKey(false);
        if (Reverse!=(Step==5)) return Fail(TEXT("Gear change failed"));
        Initial=P;
        if (!Reverse && Cycles==4)
        {
            Report(TEXT("Five physical slalom runs, 25 alternate passes and five reverse stops"));
            Next(100);
            return;
        }
        if (!Reverse)
        {
            // Return along the flat apron to the left via two half-circles.
            // The start and finish stay clear of the garage and grade lane.
            constexpr double Far=15200, R=1600;
            TourPath.SetNum(281); // Through Stop+800 at 50 cm spacing.
            for (double X=TourPath.Last().X+50;X<Far;X+=50) TourPath.Emplace(X,0.);
            for (int32 I=0;I<=100;++I)
            {
                const double A=UE_DOUBLE_PI*I/100;
                TourPath.Emplace(Far+R*FMath::Sin(A),R*(FMath::Cos(A)-1));
            }
            for (double X=Far-50;X>Start;X-=50) TourPath.Emplace(X,-2*R);
            for (int32 I=0;I<=100;++I)
            {
                const double A=UE_DOUBLE_PI*I/100;
                TourPath.Emplace(Start-R*FMath::Sin(A),-R*(1+FMath::Cos(A)));
            }
            for (int32 I=1;I<=16;++I) TourPath.Add(FVector2D(TourPath[int32(Start/50)+I]));
            PathIndex=FMath::RoundToInt((P.X-144.5)/50.);
        }
        Next(Step+1);
        return;
    }
    if (Step==6)
    {
        if (P.X<=Initial.X-300)
        {
            if (Speed>=-1 || M->GetCurrentGear()>=0) return Fail(TEXT("Reverse not confirmed"));
            Report(FString::Printf(TEXT("run=%d reverse %.2f m at %.2f km/h"),Cycles+1,(Initial.X-P.X)/100.,Speed));
            Initial=P;
            Next(7);
            Control(-1,0);
        }
        else Control(FMath::Clamp((7.f+Speed)*.13f,-.65f,.55f),0);
        return;
    }
    if (Step==9 && PathIndex>=TourPath.Num()-17)
    {
        ++Cycles;
        PathIndex=int32(Start/50);
        NextMark=0;
        Next(3);
    }
    if (Step==3 && NextMark<Count && P.X>=First+NextMark*Interval)
    {
        const double Offset=(NextMark%2 ? -P.Y : P.Y);
        Report(FString::Printf(TEXT("run=%d cone=%d y=%.1f cm error=%.1f cm speed=%.2f km/h gap=%.1f cm"),
            Cycles+1,NextMark+1,P.Y,Offset-Amplitude,Speed,Gap));
        if (Offset<150 || Offset>355 || Speed<10 || M->GetCurrentGear()<=0) return Fail(TEXT("Incorrect gate pass"));
        if (Cycles==0 && NextMark==1)
            FScreenshotRequest::RequestScreenshot(ReportDir/TEXT("slalom.png"),true,false);
        ++NextMark;
    }
    if (Step==3 && P.X>=Stop)
    {
        if (NextMark!=Count) return Fail(TEXT("Skipped a gate"));
        Initial=P;
        Control(-1,0);
        Next(4);
        return;
    }
    // Pure pursuit from the rear wheel centre, using the same input path as
    // manual driving. Only advance the cursor as measured position changes.
    const FVector2D Rear(P-Heading.Vector()*144.5);
    while (PathIndex+1<TourPath.Num() &&
        FVector2D::DistSquared(Rear,TourPath[PathIndex+1])<FVector2D::DistSquared(Rear,TourPath[PathIndex]))
    {
        ++PathIndex;
        StepTime=0;
    }
    const FVector2D Aim=TourPath[FMath::Min(PathIndex+9,TourPath.Num()-1)]-Rear;
    const double Lateral=Heading.UnrotateVector(FVector(Aim,0)).Y;
    const double Steer=FMath::RadiansToDegrees(FMath::Atan2(2*289.*Lateral,Aim.SizeSquared()));
    const float Wanted=Step==3 ? 22.f : 26.f;
    Control(FMath::Clamp((Wanted-Speed)*.10f,-.85f,.7f),FMath::Clamp(float(Steer/29.),-1.f,1.f));
}
