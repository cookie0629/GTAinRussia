#pragma once

#include "CoreMinimal.h"
#include "ChaosVehicleWheel.h"
#include "WheeledVehiclePawn.h"
#include "AkademVehicle.generated.h"

class UAudioComponent;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USpotLightComponent;
class USpringArmComponent;
class USoundWaveProcedural;

UCLASS()
class UAkademFrontWheel : public UChaosVehicleWheel
{
    GENERATED_BODY()
public:
    explicit UAkademFrontWheel(const FObjectInitializer& Init);
};

UCLASS()
class UAkademRearWheel : public UAkademFrontWheel
{
    GENERATED_BODY()
public:
    explicit UAkademRearWheel(const FObjectInitializer& Init);
};

UCLASS()
class AAkademVehicle : public AWheeledVehiclePawn
{
    GENERATED_BODY()
public:
    explicit AAkademVehicle(const FObjectInitializer& Init);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void Drive(float Throttle, float Brake, float Steering, bool bHandbrake);
    void Park();
    void SetIgnition(bool bOn);
    void SetReverse(bool bReverse);
    void SetLights(bool bOn);
    // Side -1 is the driver, +1 the passenger. Side 0 resets both doors.
    void SetDoorOpen(int32 Side, bool Open);
    bool DoorReady(int32 Side, bool Open) const;
    float SteeringRoll() const { return WheelRoll; }
    float SpeedKmh() const;
    FVector SeatLocal() const { return FVector(20, -44, -4); } // Hip pivot in chassis space.

#if WITH_EDITOR
    UFUNCTION(BlueprintCallable, Category="Akadem|Assets")
    static TArray<UObject*> CreateChassisAssets();
#endif

private:
    void BuildBody();
    void RefreshLamps();
    void UpdateSound(float Rpm, float Throttle, float Contact, bool bSkidding);
    UPROPERTY() TObjectPtr<USoundWaveProcedural> EngineWave;
    UPROPERTY() TObjectPtr<UAudioComponent> EngineVoice;
    UPROPERTY() TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Tyres;
    UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Beams;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> SteeringWheel;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> FrontDoors[2];
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Pedals[2];
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Needles[2];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Instruments;
    float WheelRoll = 0;
    float DoorProgress[2] = {};
    bool DoorTarget[2] = {};
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Headlamps;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> RearLamps;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BrakeLamp;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ReverseLamps;
    FRandomStream Noise{632021};
    float IgnitionAge = 1, Phase = 0, Revs = 0, Load = 0, EngineGain = 0;
    float RoadGain = 0, SkidGain = 0, LowNoise = 0, HighNoise = 0;
    bool bRunning = false;
    bool bReversing = false;
    bool bLampsOn = false;
    bool bBraking = false;
};
