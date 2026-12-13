#include "RusGameMode.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "RusPerformance.h"
#include "Animation/AnimSequence.h"
#include "StreetPlan.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void ARusGameMode::RunAudit(float Dt)
{
    const double Now = FPlatformTime::Seconds();
    if (!RunStart)
    {
        RunStart = FrameStart = Previous = Now;
        FFileHelper::SaveStringToFile(TEXT("kind,actor,requestToPlaybackMs\n"), *(ReportFolder/TEXT("speech.csv")),
                                      FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FString CastReport = TEXT("actor,body,face,pose\n");
        for (int32 i = 0; i < Bodies.Num(); ++i)
            CastReport += FString::Printf(TEXT("%s,%s,%s,%s\n"), UTF8_TO_TCHAR(RusStreet::Cast[i].id),
                *GetNameSafe(Bodies[i] ? Bodies[i]->GetSkeletalMeshAsset() : nullptr),
                *GetNameSafe(Faces[i] ? Faces[i]->GetSkelMeshComponent()->GetSkeletalMeshAsset() : nullptr),
                *GetNameSafe(Faces[i].Get()));
        for (const auto& Clip : Clips)
            CastReport += FString::Printf(TEXT("motion,%s,,\n"), *GetNameSafe(Clip.Get()));
        FFileHelper::SaveStringToFile(CastReport, *(ReportFolder / TEXT("cast.csv")),
                                      FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    const double Clock = Now - RunStart;
    const double Ms = (Now - Previous) * 1000;
    Previous = Now;
    WorstMs = FMath::Max(WorstMs, Ms);
    SlowCount += Ms > 35;
    ++FrameCount;
    if (Now - FrameStart >= 1)
    {
        auto Memory = FPlatformMemory::GetStats();
        auto Line = FString::Printf(
            TEXT("%.2f,%d,%.2f,%d,%.2f,%llu,%d\n"), Clock, Scene, FrameCount / (Now - FrameStart), SlowCount, WorstMs,
            static_cast<uint64>(Memory.UsedPhysical >> 20), State->GetIntegerField(TEXT("revision")));
        FFileHelper::SaveStringToFile(Line, *(ReportFolder / TEXT("frametimes.csv")),
                                      FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(),
                                      FILEWRITE_Append);
        FrameCount = SlowCount = 0;
        WorstMs = 0;
        FrameStart = Now;
    }
    if (Clock >= Duration)
    {
        UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
        return;
    }
    if (StoryTest)
    {
        WalkStory();
        return;
    }
    const double Section = Duration < 72 ? Duration / 6. : 12.;
    const int32 Loop = int32(Clock / Section) / 6;
    const int32 Part = int32(Clock / Section) % 6;
    const double Progress = FMath::Fmod(Clock, Section) / Section;
    if (Part != Scene)
    {
        if (Partner)
            EndConversation();
        if (Waiting)
            Interrupt();
        Scene = Part;
        static const FVector Starts[] = {{-4700, 0, 96},    {-800, 0, 96},    {1600, -1530, 96},
                                         {1800, -2000, 96}, {2000, 1570, 96}, {3400, -300, 96}};
        const auto Facing = FRotator(-10, Part == 2 || Part == 3 ? -90 : Part == 4 ? 90 : 0, 0);
        FVector Start = Starts[Part];
        int32 Speaker = 1 + Loop%3;
        if(Part==3 && Speaker==2)Start={800,490,96};
        if(Part==3 && Speaker==3)Start={2200,1900,96};
        Walker->SetActorLocationAndRotation(Start, FRotator(0, Facing.Yaw, 0), false, nullptr,
                                            ETeleportType::TeleportPhysics);
        PC->SetControlRotation(Facing);
        if (Part == 3)
            BeginConversation(Speaker);
    }
    else if (!Partner && Progress < .68)
    {
        Walker->GetCharacterMovement()->MaxWalkSpeed = Part < 2 ? 170 : 60;
        Walker->AddMovementInput(PC->GetControlRotation().Vector().GetSafeNormal2D());
    }
    if (Duration > 72 && Part == 3 && Progress > .5 && CurrentKind == TEXT("start") && !Waiting)
        Send(TEXT("talk"),TEXT("Как вас зовут?"));
    if (Progress > .61 && Shot < Part && Duration < 1800)
    {
        Shot = Part;
        FScreenshotRequest::RequestScreenshot(ReportFolder / FString::Printf(TEXT("scene-%d.png"), Shot), true,
                                              false);
    }
}

// Exercise the actual character controller, proximity prompts, voice channel,
// rules and SQLite save without moving the pawn through walls or setting quest flags.
void ARusGameMode::WalkStory()
{
    if (Waiting || Joining || Elapsed < StoryWait) return;
    struct Step
    {
        double X,Y;
        int32 Speaker = 0;
        const TCHAR* Line = nullptr;
    };
    static const Step Walk[] = {
        {7,0},{16,-7},{16,-16},{18,-19.9,1},
        {18,-19.9,1,TEXT("Здравствуйте! Можно забрать ключи?")},
        {18,-19.9,1,TEXT("Дайте, пожалуйста, буханку хлеба.")},
        {18,-19.9,1,TEXT("Вам помочь с коробками?")},
        {18,-19.9,1,TEXT("Сегодня не могу. Помогу завтра.")},
        {16,-16},{16,-11},{20,7},{20,16.5},{22,19.8,3},
        {22,19.8,3,TEXT("Я люблю фотографировать.")},
        {20,16.5},{20,12},{28,0},{36,-3},{43,-3,0,TEXT("door")},
        {47,-2.8,0,TEXT("drop")},{49,-4.5},{51,-4.5},{54,-6.7,0,TEXT("rest")},
        {51,-4.5},{49,-4.5},{46,-3},{36,-3},{23,-5},{16,-11},{16,-16},{18,-19.9,1},
        {18,-19.9,1,TEXT("Я сам отнесу коробки в магазин.")},
        {16,-16},{16,-10},{9,1,0,TEXT("pickup")},
        {16,-10},{16,-16},{18,-19.9,0,TEXT("unload")},
        {16,-16},{16,-10},{23,1},{29,6.6,3},{29,6.6,3,TEXT("Да, я могу снять концерт.")},
        {21,11},{20,16.5},{20,22},{24,24.6,0,TEXT("shoot")},
        {25,22.2,3},{25,22.2,3,TEXT("Вот фотографии с концерта.")},
    };
    auto LogStep = [this](const FString& Text) {
        FFileHelper::SaveStringToFile(Text+TEXT("\n"),*(ReportFolder/TEXT("route.txt")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    };
    if (StoryStep >= int32(std::size(Walk)))
    {
        const bool Passed = State->GetIntegerField(TEXT("day"))==2 && State->GetIntegerField(TEXT("money"))==2331 &&
            State->GetStringField(TEXT("cargo"))==TEXT("done") && City->GetStringField(TEXT("photo"))==TEXT("paid");
        LogStep(Passed ? TEXT("PASS day=2 balance=2331") : TEXT("FAIL check receipts"));
        UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
        return;
    }
    const Step& S=Walk[StoryStep];
    if(Partner && Partner!=S.Speaker)
        EndConversation();
    const auto At=Walker->GetActorLocation();
    const FVector Delta=FVector(S.X*100,S.Y*100,At.Z)-At;
    if(Delta.Size2D()>24)
    {
        const auto Yaw = Delta.Rotation().Yaw;
        PC->SetControlRotation(FRotator(-12,Yaw,0));
        Walker->GetCharacterMovement()->MaxWalkSpeed=FMath::Clamp(float(Delta.Size2D()*2.6),68.f,
            City->GetBoolField(TEXT("carrying")) ? 167.f : 305.f);
        Walker->AddMovementInput(Delta.GetSafeNormal2D());
        StoryWait=Elapsed+.005f;
        return;
    }
    Walker->GetCharacterMovement()->StopMovementImmediately();
    const FString ActionId=Action>=0 ? FString(UTF8_TO_TCHAR(RusStreet::Actions[Action].id)) : FString();
    if (S.Speaker)
    {
        if (!S.Line)
        {
            if(Nearby!=S.Speaker)return;
            BeginConversation(Nearby);
        }
        else if (Partner==S.Speaker)
        {
            // Capture the actual previous response as the next line is requested.
            if (FString(S.Line)==TEXT("Сегодня не могу. Помогу завтра.") ||
                (State->GetIntegerField(TEXT("day"))==2 && CurrentKind==TEXT("start") &&
                 (S.Speaker==1 || City->GetStringField(TEXT("photo"))==TEXT("invited"))))
            {
                const FString Portrait=State->GetIntegerField(TEXT("day"))==1 ? TEXT("offer") :
                    S.Speaker==1 ? TEXT("promise") : TEXT("friend");
                ShowTranslation=true;
                FScreenshotRequest::RequestScreenshot(ReportFolder/(Portrait+TEXT(".png")),true,false);
            }
            Send(TEXT("talk"), S.Line);
        }
        else return;
    }
    else if (S.Line)
    {
        if(ActionId!=S.Line)return;
        Send(ActionId==TEXT("rest") ? TEXT("rest") : TEXT("interact"),ActionId);
    }
    LogStep(FString::Printf(TEXT("%d  %.1f %.1f  actor=%d  %s  day=%d  balance=%d"),StoryStep,At.X*.01,At.Y*.01,
        S.Speaker,S.Line?S.Line:TEXT(""),State->GetIntegerField(TEXT("day")),State->GetIntegerField(TEXT("money"))));
    if (ActionId==TEXT("drop") || ActionId==TEXT("rest") || ActionId==TEXT("shoot"))
        FScreenshotRequest::RequestScreenshot(ReportFolder/(ActionId+TEXT(".png")),true,false);
    StoryWait=Elapsed+(S.Line||S.Speaker ? .75f : .04f);
    Scene=++StoryStep;
}
