#include "RusGameMode.h"
#include "Performance.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Components/EditableTextBox.h"
#include "Components/LightComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Components/TextBlock.h"
#include "Kismet/KismetSystemLibrary.h"
#include "IWebSocket.h"
#include "Sound/SoundWaveProcedural.h"
#include "Framework/Application/SlateApplication.h"

namespace Walk = RusStreet;
static FString RoomAt(const FVector &Pos)
{
    const double X = Pos.X * .01, Y = Pos.Y * .01;
    if (X >= 8 && X <= 26 && Y >= -27 && Y <= -14)
        return TEXT("store");
    if (X >= 13 && X <= 30 && Y >= 15 && Y <= 29)
        return TEXT("cafe");
    if (X >= 39 && X <= 57 && Y >= -12 && Y <= 6)
        return X > 44 ? TEXT("flat") : TEXT("hall");
    return X < -36 ? TEXT("metro") : X < 6 ? TEXT("street") : TEXT("yard");
}
static const TCHAR *Levels[] = {TEXT("A2"), TEXT("B1"), TEXT("B2"), TEXT("C1")};
void ARusGameMode::BeginPlay()
{
    Super::BeginPlay();
    PC = GetWorld()->GetFirstPlayerController();
    if (!PC)
        return;
    BuildDistrict();
    FActorSpawnParameters Spawn;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Walker = GetWorld()->SpawnActor<ARusAvatar>(ARusAvatar::StaticClass(), FVector(-4700, 0, 97),
                                                FRotator::ZeroRotator, Spawn);
    PC->Possess(Walker);
    PC->SetControlRotation(FRotator(-9, 0, 0));
    PC->SetInputMode(FInputModeGameOnly());
    BuildCast();
    Background = NewObject<USoundWaveProcedural>(this);
    Background->SetSampleRate(24000);
    Background->NumChannels = 2;
    Background->Duration = INDEFINITELY_LOOPING_DURATION;
    Bed = UGameplayStatics::SpawnSound2D(this, Background, 1, 1, 0, nullptr, false, false);
    Screen = CreateWidget<URusScreen>(PC, URusScreen::StaticClass());
    Screen->Build();
    Screen->AddToViewport();
    Launch();
    ReportFolder = FPlatformMisc::GetEnvironmentVariable(TEXT("RUS_AUDIT_DIR"));
    if (!ReportFolder.IsEmpty() && FParse::Value(FCommandLine::Get(), TEXT("RusAudit="), Duration))
    {
        Duration = FMath::Clamp(Duration, 18, 1800);
        StoryTest = FParse::Param(FCommandLine::Get(), TEXT("RusStory")) &&
            FPaths::IsSamePath(FPlatformMisc::GetEnvironmentVariable(TEXT("GAME_DATA_DIR")),ReportFolder/TEXT("data"));
        FFileHelper::SaveStringToFile(TEXT("seconds,scene,fps,slowFrames,worstMs,memoryMiB,revision\n"),
                                      *(ReportFolder / TEXT("frametimes.csv")),
                                      FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    else
        Duration = 0;
}
void ARusGameMode::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!Walker || !PC || !Screen || Leaving)
        return;
    Elapsed += Dt;
    if (Quitting && (!Waiting || Elapsed > CloseAfter))
    {
        UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
        return;
    }
    if (!Joining && (!Channel || !Channel->IsConnected()) && Elapsed > NextTry)
    {
        if (Service.IsValid() && FPlatformProcess::IsProcRunning(Service))
            Connect();
        else
        {
            if (Service.IsValid())
                FPlatformProcess::CloseProc(Service);
            Launch();
            NextTry = Elapsed + 3;
        }
    }
    if (Waiting && Elapsed - SinceConnect > 45)
    {
        Interrupt();
        Http(TEXT("state"));
    }
    if (Speech && !Waiting && Speech->GetAvailableAudioByteCount() == 0 && Elapsed - SpeechStart > .25f)
        StopVoice();
    if (!State)
    {
        Screen->Nearby->SetText(FText::FromString(Status));
        Screen->Nearby->SetVisibility(ESlateVisibility::HitTestInvisible);
        Screen->TrackingPanel->SetVisibility(ESlateVisibility::Collapsed);
        if (Duration && Elapsed > 40)
            UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
        return;
    }
    UpdateFocus();
    if (Duration)
        RunAudit(Dt);
    else
        HandleKeys();
    auto Feet = Walker->GetActorLocation() * .01;
    Streets.update({float(Feet.X), float(Feet.Y), 0}, FMath::DegreesToRadians(float(PC->GetControlRotation().Yaw)),
                   Elapsed);
    if (Bed && Background->GetAvailableAudioByteCount() < 9600)
    {
        int16 Samples[4096];
        Streets.render(Samples, 2048, Partner || Menu);
        Background->QueueAudio(reinterpret_cast<const uint8 *>(Samples), sizeof(Samples));
    }
    if (!Duration && !Menu && !Partner && !Quitting)
    {
        const FVector P = Walker->GetActorLocation();
        float X = 0, Y = 0;
        PC->GetInputMouseDelta(X, Y);
        auto Rotation = PC->GetControlRotation();
        Rotation.Yaw += X * .14;
        Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) - Y * .14, -49., 24.);
        PC->SetControlRotation(Rotation);
        const bool Indoors = Walk::indoor({float(P.X * .01), float(P.Y * .01), 0});
        Walker->Arm->TargetArmLength = FMath::FInterpTo(Walker->Arm->TargetArmLength, Indoors ? 165.f : 315.f, Dt, 6);
        const bool Cargo = City->GetBoolField(TEXT("carrying"));
        Walker->GetCharacterMovement()->MaxWalkSpeed =
            Cargo ? 167 : (PC->IsInputKeyDown(EKeys::LeftShift) ? 445 : 254);
        const auto Yaw = FRotator(0, Rotation.Yaw, 0);
        FVector Move = Yaw.RotateVector(FVector(PC->IsInputKeyDown(EKeys::W) - PC->IsInputKeyDown(EKeys::S),
                                                PC->IsInputKeyDown(EKeys::D) - PC->IsInputKeyDown(EKeys::A), 0));
        if (FMath::Abs(P.X) > 19800 && P.X * Move.X > 0)
            Move.X = 0;
        if (FMath::Abs(P.Y) > 19800 && P.Y * Move.Y > 0)
            Move.Y = 0;
        if (!City->GetBoolField(TEXT("seat")))
            Walker->AddMovementInput(Move.GetSafeNormal());
        LastTime += Dt;
        if (!Waiting && LastTime > 40)
        {
            Send(TEXT("clock"));
            LastTime = 0;
        }
        else if (!Waiting && Elapsed - LastSave > 3 && !Move.IsNearlyZero())
        {
            Send(TEXT("walk"));
            LastSave = Elapsed;
        }
    }
    if (Menu != 3)
        Animate(Dt);
    const double Dusk = FMath::Clamp((State->GetNumberField(TEXT("minute")) - 985.) / 270., 0., 1.);
    Sun->GetLightComponent()->SetIntensity(float(4.4 - Dusk * 3.98));
    Present();
}
void ARusGameMode::EndPlay(const EEndPlayReason::Type Why)
{
    Leaving = true;
    Record(false);
    Interrupt();
    if (Bed)
        Bed->Stop();
    if (Channel)
    {
        Channel->Close();
        Channel.Reset();
    }
    if (Service.IsValid())
    {
        FPlatformProcess::TerminateProc(Service, true);
        FPlatformProcess::CloseProc(Service);
    }
    Super::EndPlay(Why);
}
void ARusGameMode::UpdateFocus()
{
    if (Partner)
        return;
    Nearby = 0;
    Action = -1;
    Prompt.Reset();
    if (City->GetBoolField(TEXT("seat")))
    {
        for (int32 I=0; I<int32(std::size(Walk::Actions)); ++I)
            if (FString(UTF8_TO_TCHAR(Walk::Actions[I].id)) == TEXT("seat")) Action = I;
        Prompt = TEXT("E    Встать   ·   起身");
        return;
    }
    auto P = Walker->GetActorLocation();
    const auto Area = RoomAt(P);
    FString Lv;
    City->GetObjectField(TEXT("sceneLevels"))->TryGetStringField(Area, Lv);
    Level = Lv == TEXT("C1") ? 3 : Lv == TEXT("B2") ? 2 : Lv == TEXT("B1") ? 1 : 0;
    double Best = 305;
    for (int32 I = 1; I < Actors.Num(); ++I)
    {
        auto Q = Actors[I]->GetActorLocation();
        auto D = FVector::Dist2D(P, Q);
        if (D < Best && RoomAt(Q) == Area && FVector::Dist2D(P, Goals[I]) < 350)
        {
            Nearby = I;
            Best = D;
            Prompt = TEXT("E    Поговорить   ·   ") + FString(UTF8_TO_TCHAR(Walk::Cast[I].name));
        }
    }
    for (int32 I = 0; I < int32(std::size(Walk::Actions)); ++I)
    {
        const auto &A = Walk::Actions[I];
        FString Id = UTF8_TO_TCHAR(A.id);
        if (Id == TEXT("door") && City->GetBoolField(TEXT("homeOpen")))
            continue;
        if (Id == TEXT("drop") && City->GetBoolField(TEXT("dropped")))
            continue;
        if (Id == TEXT("pickup") && (!City->GetBoolField(TEXT("collecting")) || City->GetBoolField(TEXT("carrying"))))
            continue;
        if (Id == TEXT("unload") && !City->GetBoolField(TEXT("carrying")))
            continue;
        if (Id == TEXT("shoot") && City->GetStringField(TEXT("photo")) != TEXT("booked"))
            continue;
        double D = FVector::Dist2D(P, FVector(A.point.x, A.point.y, 0) * 100);
        if (D < (Id == TEXT("unload") ? 297 : 229) && (D < Best || Id == TEXT("unload") || Id == TEXT("shoot")))
        {
            Action = I;
            Best = D;
            Nearby = 0;
            Prompt = TEXT("E    ") + FString(UTF8_TO_TCHAR(A.name));
        }
    }
}
void ARusGameMode::FrameSpeaker(int32 I)
{
    const FVector Head = Actors[I]->GetActorLocation() + FVector(0, 0, Walk::Cast[I].female ? 147 : 153);
    FVector Front = (Walker->GetActorLocation() - Head).GetSafeNormal2D();
    FVector Lens = Head + Front * 125 + Front.RotateAngleAxis(90, FVector::UpVector) * 10 + FVector(0, 0, 13);
    Closeup->SetActorLocationAndRotation(Lens, (Head - Lens).Rotation());
    PC->SetViewTargetWithBlend(Closeup, .45f, VTBlend_EaseInOut, 2);
}
void ARusGameMode::BeginConversation(int32 I)
{
    Partner = I;
    ShowHints = Level < 2;
    Choice = 0;
    Reply.Reset();
    Heard.Reset();
    Translation.Reset();
    MessageUntil = 0;
    Walker->GetCharacterMovement()->StopMovementImmediately();
    FrameSpeaker(I);
    Send(TEXT("start"));
}
void ARusGameMode::EndConversation()
{
    Partner = 0;
    Record(false);
    Interrupt();
    HideEditor();
    Cards.Reset();
    ShowTranslation = false;
    PC->SetViewTargetWithBlend(Walker, .4f, VTBlend_EaseInOut, 2);
}
void ARusGameMode::ShowEditor(const FString &Text)
{
    Interrupt();
    Writing = true;
    Screen->Editor->SetVisibility(ESlateVisibility::Visible);
    Screen->Editor->SetText(FText::FromString(Text));
    FInputModeGameAndUI UI;
    UI.SetWidgetToFocus(Screen->Editor->TakeWidget());
    PC->SetInputMode(UI);
    Screen->Editor->SetKeyboardFocus();
}
void ARusGameMode::HideEditor()
{
    Writing = false;
    Screen->Editor->SetVisibility(ESlateVisibility::Collapsed);
    PC->SetInputMode(FInputModeGameOnly());
    FSlateApplication::Get().SetAllUserFocusToGameViewport();
}
void ARusGameMode::Submit(const FString &Line)
{
    if (!Writing)
        return;
    HideEditor();
    if (Partner && !Line.TrimStartAndEnd().IsEmpty())
        Send(TEXT("talk"), Line.TrimStartAndEnd());
}
void ARusGameMode::HandleKeys()
{
    auto Key = [this](FKey K) { return PC->WasInputKeyJustPressed(K); };
    if (Quitting)
        return;
    if (Writing)
    {
        if (Key(EKeys::Escape))
            HideEditor();
        return;
    }
    if (Key(EKeys::Escape))
    {
        if (Menu)
            Menu = 0;
        else if (Partner)
            EndConversation();
        else
            Menu = 3;
        return;
    }
    if (IsRecording)
    {
        if (!PC->IsInputKeyDown(EKeys::V))
            Record(false);
        return;
    }
    if (Key(EKeys::Tab))
    {
        Menu = Menu == 1 ? 0 : 1;
        return;
    }
    if (Key(EKeys::M))
    {
        Menu = Menu == 2 ? 0 : 2;
        return;
    }
    if (Menu)
    {
        if (Menu == 3 && Key(EKeys::F1))
            Http(TEXT("health"));
        if (Menu == 3 && Key(EKeys::I) && AllowImport)
            Http(TEXT("import"));
        if (Menu == 3 && Key(EKeys::Q))
        {
            Quitting = true;
            CloseAfter = Elapsed + 2;
            if (!Waiting)
                Send(TEXT("walk"));
        }
        if (Key(EKeys::Right))
            PhonePage = (PhonePage + 1) % 7;
        if (Key(EKeys::Left))
            PhonePage = (PhonePage + 6) % 7;
        return;
    }
    if (Key(EKeys::F))
    {
        Interrupt();
        Send(TEXT("letter"));
    }
    if (Key(EKeys::G) || Key(EKeys::R))
    {
        if (Key(EKeys::G))
            VoiceRate = VoiceRate == 1 ? .78f : 1;
        Interrupt();
        Send(TEXT("replay"));
    }
    if (Key(EKeys::B))
        Send(TEXT("word"));
    if (Key(EKeys::T))
        ShowTranslation = !ShowTranslation;
    if (!Partner)
    {
        if (!Waiting && Key(EKeys::E))
        {
            if (Nearby)
                BeginConversation(Nearby);
            else if (Action >= 0)
            {
                FString Name = UTF8_TO_TCHAR(Walk::Actions[Action].id);
                if (Name == TEXT("locker"))
                {
                    Menu = 1;
                    PhonePage = 3;
                }
                else
                    Send(Name == TEXT("rest") ? TEXT("rest") : TEXT("interact"), Name);
            }
        }
        return;
    }
    if (Key(EKeys::V))
    {
        Record(true);
        return;
    }
    if (Key(EKeys::Enter))
    {
        ShowEditor(TEXT(""));
        return;
    }
    if (Key(EKeys::Y) && !Heard.IsEmpty())
    {
        ShowEditor(Heard);
        return;
    }
    if (Key(EKeys::H))
        ShowHints = !ShowHints;
    if (Key(EKeys::L) && !Waiting)
    {
        Level = (Level + 1) % 4;
        ShowHints = Level < 2;
        Send(TEXT("level"), Levels[Level]);
    }
    if (ShowHints && Cards.Num())
    {
        if (Key(EKeys::Down))
            Choice = (Choice + 1) % Cards.Num();
        if (Key(EKeys::Up))
            Choice = (Choice + Cards.Num() - 1) % Cards.Num();
        if (Key(EKeys::SpaceBar))
        {
            FString Text = Cards[Choice]->AsObject()->GetStringField(TEXT("ru"));
            if (Level)
            {
                int32 End;
                if (Text.FindChar(' ', End))
                    Text.LeftInline(End + 1);
            }
            ShowEditor(Text);
        }
    }
}
