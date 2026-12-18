#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameModeBase.h"
#include "RusGameMode.generated.h"

class UCameraComponent;
class USpringArmComponent;

UCLASS()
class ARusAvatar : public ACharacter
{
    GENERATED_BODY()
public:
    ARusAvatar();
    UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
    UPROPERTY() TObjectPtr<UCameraComponent> Eye;
};
