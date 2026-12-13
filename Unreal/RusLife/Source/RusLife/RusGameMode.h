#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameModeBase.h"
#include "AudioCaptureCore.h"
#include "Ambience.h"
#include "Dom/JsonObject.h"
#include "RusGameMode.generated.h"

class UTextBlock;
class UEditableTextBox;
class UAudioComponent;
class USoundWaveProcedural;
class UCameraComponent;
class USpringArmComponent;
class IWebSocket;

UCLASS()
class ARusMap : public AHUD
{
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
    TArray<FVector> Marks;
    int32 Page = 0;
    bool Conversing = false;
};

UCLASS()
class ARusAvatar : public ACharacter
{
    GENERATED_BODY()
  public:
    ARusAvatar();
    UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
    UPROPERTY() TObjectPtr<UCameraComponent> Eye;
};

UCLASS()
class URusScreen : public UUserWidget
{
    GENERATED_BODY()
  public:
    void Build();
    UPROPERTY() TObjectPtr<UWidget> Dialogue;
    UPROPERTY() TObjectPtr<UWidget> FocusPanel;
    UPROPERTY() TObjectPtr<UWidget> TrackingPanel;
    UPROPERTY() TObjectPtr<UTextBlock> Speaker;
    UPROPERTY() TObjectPtr<UTextBlock> Caption;
    UPROPERTY() TObjectPtr<UTextBlock> Context;
    UPROPERTY() TObjectPtr<UTextBlock> Suggestion;
    UPROPERTY() TObjectPtr<UTextBlock> Controls;
    UPROPERTY() TObjectPtr<UTextBlock> Nearby;
    UPROPERTY() TObjectPtr<UTextBlock> Clock;
    UPROPERTY() TObjectPtr<UTextBlock> Objective;
    UPROPERTY() TObjectPtr<UTextBlock> Shortcuts;
    UPROPERTY() TObjectPtr<UTextBlock> Panel;
    UPROPERTY() TObjectPtr<UEditableTextBox> Editor;
    UFUNCTION() void OnSubmit(const FText &Value, ETextCommit::Type How);
};

UCLASS()
class ARusGameMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    ARusGameMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
    void Submit(const FString &Line);
    void HideEditor();

  private:
    void BuildDistrict();
    void BuildCast();
    void Dress(int32 Index);
    void Animate(float DeltaSeconds);
    void Connect();
    void Http(const FString &Path);
    void Launch();
    void BeginConversation(int32 Index);
    void ShowEditor(const FString &Text);
    void EndConversation();
    void Receive(const FString &Data);
    void Send(const FString &Kind, const FString &Target = TEXT(""), const FString &PCM = TEXT(""));
    void Interrupt();
    void Record(bool Start);
    void Present();
    void HandleKeys();
    void RunAudit(float DeltaSeconds);
    void WalkStory();
    bool StoryTest = false;
    int32 StoryStep = 0;
    float StoryWait = 0;
    FString ReportFolder;
    double RunStart = 0, FrameStart = 0, Previous = 0, WorstMs = 0;
    int32 Duration = 0, Shot = -1, Scene = -1, FrameCount = 0, SlowCount = 0;
    void UpdateFocus();
    void FrameSpeaker(int32 Speaker);
    void StopVoice();
    void ConsumeState(TSharedPtr<FJsonObject> Message);
    UMaterialInterface *Material(uint32 Color);
    UStaticMeshComponent *Shape(AActor *ShapeOwner, UStaticMesh *Model, uint32 Color, FVector Size);
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Bodies;
    UPROPERTY() TArray<TObjectPtr<class URusSpeechPose>> Faces;
    UPROPERTY() TArray<TObjectPtr<class UAnimSequence>> Clips;
    TArray<int32> MotionIndex;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TMap<uint32, TObjectPtr<UMaterialInterface>> Palette;
    UPROPERTY() TObjectPtr<ARusAvatar> Walker;
    UPROPERTY() TObjectPtr<APlayerController> PC;
    UPROPERTY() TObjectPtr<URusScreen> Screen;
    UPROPERTY() TObjectPtr<AActor> Stage;
    UPROPERTY() TObjectPtr<class ACameraActor> Closeup;
    UPROPERTY() TObjectPtr<class ADirectionalLight> Sun;
    UPROPERTY() TArray<TObjectPtr<AActor>> Actors;
    UPROPERTY() TArray<TObjectPtr<AActor>> Cars;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Door;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Parcel;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Suitcase;
    RusStreet::Ambience Streets;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Background;
    UPROPERTY() TObjectPtr<UAudioComponent> Bed;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Speech;
    UPROPERTY() TObjectPtr<UAudioComponent> Player;
    TArray<TArray<UStaticMeshComponent *>> Rigs;
    TArray<FVector> Mouth;
    TArray<FVector> Goals;
    TSharedPtr<IWebSocket> Channel;
    FProcHandle Service;
    FString Token, RequestID, SocketAddress, Reply, Translation, Status, Hint, HintZH, Intent, Prompt;
    TSharedPtr<FJsonObject> State, City;
    TArray<TSharedPtr<FJsonValue>> Cards;
    Audio::FAudioCapture Recorder;
    double CapturePhase = 0;
    double RequestStartedAt = 0;
    float CaptureSum = 0;
    int32 CaptureCount = 0;
    FString CurrentKind, CurrentTarget, Heard, Costs;
    float MessageUntil = 0, CloseAfter = 0, NextTry = 0;
    bool Joining = false, AllowImport = false, Writing = false, Leaving = false, Quitting = false;
    int32 PhonePage = 0;
    FCriticalSection CaptureLock;
    TArray<int16> Recording;
    float SpeechStart = 0, VoiceRate = 1, LastSave = 0, LastTime = 0, Elapsed = 0, SinceConnect = 0, ChatTime = 0,
          Stride = 0;
    int32 Nearby = 0, Action = -1, Partner = 0, Menu = 0, Choice = 0, Level = 0, Port = 0;
    bool Waiting = false, IsRecording = false, ShowTranslation = false, ShowHints = true, Pointing = false,
         FirstSync = true;
};
