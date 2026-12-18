#pragma once
#include "CoreMinimal.h"
#include "../RusGameMode.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "AkademGameMode.generated.h"

class UInputMappingContext;
class UAnimSequence;
class URusBodyPose;
class AAkademVehicle;
class AAkademHome;

UCLASS()
class AAkademGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAkademGameMode();
    virtual void StartPlay() override;
};

UCLASS()
class AAkademCharacter : public ARusAvatar
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    bool HasAvatar() const;
    bool HasPortrait() const { return Portrait != nullptr; }
    double FringeBendCm() const { return FringeBend.Size(); }
    void SeatPose(float Weight, float Roll=0);
    void ReachDoor(int32 Side, const FVector& Grip, float Weight);
private:
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Portrait;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Skin;
    void BindPortrait(USkeletalMeshComponent* Torso);
    void UpdateFringe(float Dt);
    FVector FringeBend=FVector::ZeroVector, FringeSpeed=FVector::ZeroVector;
    FVector PreviousVelocity=FVector::ZeroVector;
    double PreviousYaw=0, Stride=0;
    void DressAkadem(USkeletalMeshComponent* Torso);
    UPROPERTY() TObjectPtr<URusBodyPose> Body;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Clips;
    int32 Motion = -1;
    bool Seated = false;
};

UCLASS()
class UAkademSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 Schema = 1;
    UPROPERTY() int32 MapVersion = 1;
    UPROPERTY() int32 Revision = 0;
    UPROPERTY() FVector Foot;
    UPROPERTY() float Yaw = 0;
    UPROPERTY() FVector Car;
    UPROPERTY() float CarYaw = 0;
    UPROPERTY() bool InCar = false;
    UPROPERTY() bool Lights = false;
    UPROPERTY() uint8 Doors = 0;
    UPROPERTY() uint32 Checksum = 0;
    uint32 Digest() const;
    bool ValidSnapshot() const;
};

UCLASS()
class AAkademPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float Dt) override;
    void StartSession();
    bool Driving() const;
    UPROPERTY() TObjectPtr<AAkademCharacter> Hero;
    UPROPERTY() TObjectPtr<AAkademVehicle> Vehicle;
    UPROPERTY() TObjectPtr<AAkademHome> Home;
    int32 Destination = -1;
    int32 RouteStage = 0;
    FString Hint;
    FString Notice;
    bool MapOpen = false, EngineOn = false, Reverse = false, Headlights = false;
private:
    UPROPERTY() TObjectPtr<UInputMappingContext> Common;
    UPROPERTY() TObjectPtr<UInputMappingContext> Foot;
    UPROPERTY() TObjectPtr<UInputMappingContext> Wheel;
    UPROPERTY() TObjectPtr<UAkademSaveGame> Snapshot;
    bool Saving = false, ProtectedSlot = false, PendingSave = false;
    int32 ActiveSlot = -1;
    float NoticeTime = 0, Stopped = 0, LastLook = 0;
    float Transition = 0;
    FVector LastStand;
    FVector ExitSpot;
    enum class ETransfer : uint8 { Align, Open, Cross, Close };
    ETransfer Phase=ETransfer::Align;
    float PhaseAge=0, AlignDuration=0;
    int32 DoorSide=-1;
    FRotator StandRotation;
    UPROPERTY() TObjectPtr<class ACameraActor> SideView;
    bool InLab = false;
    FString ReportDir;
    FString Test;
    int32 Step = 0;
    float Elapsed = 0, StepTime = 0;
    FVector Initial;
    float PeakSpeed = 0;
    FString Slot(int32 Index) const;
    void ReadSave();
    void Save();
    void Show(const FString& Text);
    TMap<FKey,class UInputAction*> FootAxes, DriveAxes;
    bool CanEnter() const;
    void ToggleVehicle();
    void FinishSwitch();
    bool DoorClear(int32 Side,FVector& Out) const;
    void UpdateTransfer(float Dt);
    void PositionDriver(bool Inside);
    void Action(FKey Key);
    void Move(float Forward, float Side, bool Sprint, bool Handbrake);
    void Audit(float Dt);
    void Tour(float Dt);
    void Garage(float Dt);
    void DoorAudit(float Dt);
    void Slalom(float Dt);
    UPROPERTY() TObjectPtr<class UBoxComponent> DoorBlocks[2];
    int32 Cycles=0;
    TArray<FVector2D> TourPath;
    int32 PathIndex=0, NextMark=12;
    void Report(const FString& Line);
};

UCLASS()
class AAkademHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
