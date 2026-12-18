#include "RusGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

ARusAvatar::ARusAvatar()
{
    GetCapsuleComponent()->InitCapsuleSize(31, 90);
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0, 540, 0);
    bUseControllerRotationYaw = false;
    Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Shoulder"));
    Arm->SetupAttachment(RootComponent);
    Arm->SetRelativeLocation(FVector(0, 0, 59));
    Arm->TargetArmLength = 310;
    Arm->SocketOffset = FVector(0, 46, 36);
    Arm->bUsePawnControlRotation = true;
    Arm->bEnableCameraLag = true;
    Arm->CameraLagSpeed = 14;
    Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("StreetCamera"));
    Eye->SetupAttachment(Arm, USpringArmComponent::SocketName);
    Eye->SetFieldOfView(77);
}
