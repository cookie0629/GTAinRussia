#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AkademHome.generated.h"

class AAkademVehicle;

namespace AkademAudio
{
    void Door(UWorld* World, FVector At, bool Close, float MotorSeconds=0.f);
}

UCLASS()
class AAkademHome : public AActor
{
    GENERATED_BODY()
public:
    AAkademHome();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    FVector Point(double X, double Y, double Z = 0) const;
    int32 Nearest(const FVector& P, bool InCar, const FVector& View=FVector::ZeroVector) const;
    void Operate(int32 Index);
    void Restore(uint8 Mask);
    bool RecheckDoors();
    bool IsBlocked(int32 Index) const;
    bool IsParked(const AAkademVehicle* Vehicle) const;
    uint8 State() const;
    FString Prompt(int32 Index) const;
    bool IsOpen(int32 Index) const;
    float DoorProgress(int32 Index) const { return Doors.IsValidIndex(Index) ? Alpha[Index] : 0.f; }
    bool DoorObstructed(int32 Index) const { return Doors.IsValidIndex(Index) && Obstructed[Index]; }
    bool Moving() const;
    static constexpr int32 Bed = 4;
    bool Lab = false;

private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Doors;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GaragePanels;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Signals;
    UPROPERTY() TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> Paint;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UMaterialInterface> Base;
    TArray<FVector> Origin, Travel;
    float Alpha[4] = {};
    bool Open[4] = {};
    bool Obstructed[4] = {};
    bool Paused[4] = {};
    int32 SignalState[2] = {INDEX_NONE,INDEX_NONE};
    bool Repaired = false;
    UStaticMeshComponent* Box(FVector Location, FVector Size, uint32 Color, bool Collide = true, float Pitch = 0);
    void Door(FVector Location, FVector Size, uint32 Color, FVector Delta);
    void PositionDoor(int32 Index);
    bool BlockedRegion(FVector Center, FVector Extent) const;
    void UpdateSignal(int32 Index);
    void BuildLab();
};
