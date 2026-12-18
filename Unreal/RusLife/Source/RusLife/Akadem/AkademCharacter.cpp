#include "AkademGameMode.h"
#include "../RusPerformance.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

void AAkademCharacter::BeginPlay()
{
    Super::BeginPlay();
    GetCharacterMovement()->MaxWalkSpeed = 155;
    GetCharacterMovement()->JumpZVelocity = 425;
    for (const TCHAR* Clip : {TEXT("Idle"), TEXT("Walk"), TEXT("Run")})
    {
        FString Path = FString::Printf(TEXT("/Game/RusLife/Motion/%s.%s"), Clip, Clip);
        Clips.Add(LoadObject<UAnimSequence>(nullptr, *Path));
    }
    // Use only the locomotion mesh. No character blueprint or built-in face
    // can appear while the personal head is loading.
    auto* Torso=GetMesh();
    auto* Shape=LoadObject<USkeletalMesh>(nullptr,
        TEXT("/Game/MetaHumans/player/Body/SKM_player_BodyMesh.SKM_player_BodyMesh"));
    if (!Torso || !Shape) return;
    Torso->SetRelativeLocationAndRotation(FVector(0,0,-90), FRotator(0,-90,0));
    Torso->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Torso->SetSkeletalMesh(Shape);
    Torso->SetForcedLOD(3);
    Torso->SetAnimInstanceClass(URusBodyPose::StaticClass());
    Body=Cast<URusBodyPose>(Torso->GetAnimInstance());
    BindPortrait(Torso);
    if (!Body || !HasPortrait())
    {
        Torso->SetHiddenInGame(true,true);
        return;
    }
    DressAkadem(Torso);
}

bool AAkademCharacter::HasAvatar() const
{
    return Body && HasPortrait() && Clips.Num() == 3 && !Clips.Contains(nullptr);
}

void AAkademCharacter::SeatPose(float Weight, float Roll)
{
    Seated = Weight>0;
    if (!Body) return;
    Body->SeatWeight = Weight;
    // Follow the rim through one comfortable grip without crossing the wrists.
    const FRotator Wheel(-20,0,FMath::Clamp(Roll,-62.f,62.f));
    for (int32 Side=0; Side<2; ++Side)
    {
        const FVector Hand=Wheel.RotateVector(FVector(0,Side ? 17 : -17,0));
        Body->Hands[Side]=FVector(-Hand.Y,32+Hand.X,132+Hand.Z);
        Body->Reach[Side]=FMath::SmoothStep(.46f,1.f,Weight);
    }
}

void AAkademCharacter::ReachDoor(int32 Side, const FVector& Grip, float Weight)
{
    if (!Body) return;
    const FVector Local=GetActorTransform().InverseTransformPosition(Grip);
    const int32 Hand=Side<0 ? 1 : 0;
    Body->Hands[Hand]=FVector(-Local.Y,Local.X,90+Local.Z);
    Body->Reach[Hand]=Weight;
}

void AAkademCharacter::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!HasAvatar()) return;
    UpdateFringe(Dt);
    float Speed = Seated ? 0 : GetVelocity().Size2D();
    int32 Next = Speed > 280 ? 2 : Speed > 10 ? 1 : 0;
    if (Next != Motion)
    {
        Motion = Next;
        Body->SetAnimationAsset(Clips[Motion], true);
        Body->SetPlaying(true);
    }
    Body->SetPlayRate(Motion == 1 ? FMath::Clamp(Speed / 170.f, .45f, 1.5f) : 1.f);

}
