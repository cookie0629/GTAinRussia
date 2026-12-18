#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RusPerformance.generated.h"

UCLASS(Transient)
class URusBodyPose : public UAnimSingleNodeInstance
{
    GENERATED_BODY()
public:
    FVector Hands[2] = {FVector::ZeroVector,FVector::ZeroVector};
    float Reach[2] = {0,0};
    float SeatWeight = 0;
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};

UCLASS()
class URusMotionLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="RusLife")
    static bool MakeBodyMotion(const FString& Clip, const FString& Name, USkeletalMesh* Target);
};
