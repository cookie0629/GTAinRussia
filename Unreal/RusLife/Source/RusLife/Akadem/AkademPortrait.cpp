#include "AkademGameMode.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"

void AAkademCharacter::BindPortrait(USkeletalMeshComponent* Torso)
{
#if WITH_EDITOR
    const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(),
        TEXT("../../.local/AkademPortrait/Hero_v05.akhead"));
#else
    const FString File = FPaths::ProjectDir() / TEXT("PrivateHero/Hero_v05.akhead");
#endif
    const FName Bone(TEXT("head"));
    if (Torso->GetBoneIndex(Bone) == INDEX_NONE || !FPaths::FileExists(File)) return;
    auto* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RusLife/Akadem/M_AvatarSurface.M_AvatarSurface"));
    TArray<uint8> Bytes;
    if (!Material || !FFileHelper::LoadFileToArray(Bytes, *File) || Bytes.Num() < 20 ||
        FMemory::Memcmp(Bytes.GetData(), "AKH2", 4) != 0) return;

    // AKH2 layout: counts, interleaved position/normal/UV, clockwise indices,
    // then one BGRA8 atlas. Bounds are checked before allocating the mesh.
    FMemoryReader Reader(Bytes);
    Reader.Seek(4);
    int32 Count, IndexCount, Width, Height;
    Reader << Count << IndexCount << Width << Height;
    if (Count <= 0 || Count > 300000 || IndexCount <= 0 || IndexCount > Count * 12 || IndexCount % 3 ||
        Width != 2048 || Height != 2048 || Bytes.Num() != 20+Count*32+IndexCount*4+Width*Height*4) return;
    TArray<FVector> Points, Normals;
    TArray<FVector2D> UV;
    TArray<FColor> Bends;
    Bends.Reserve(Count);
    Points.Reserve(Count);
    Normals.Reserve(Count);
    UV.Reserve(Count);
    for (int32 I=0; I<Count; ++I)
    {
        float V[8];
        Reader.Serialize(V, sizeof(V));
        for (float F : V) if (!FMath::IsFinite(F) || FMath::Abs(F)>100) return;
        Points.Emplace(V[0], V[1], V[2]);
        Normals.Emplace(V[3], V[4], V[5]);
        UV.Emplace(V[6], V[7]);
        // The v05 atlas has two fringe strips below the face texture.
        // Each strip runs root to tip. Anchor the roots and the rest of the head.
        const float U=V[6]*Width, T=V[7]*Height;
        const bool Lock=U>=1116 && U<1324 && T>=1584 && T<1660;
        const float Flex=Lock ? FMath::SmoothStep(1599.5f,1659.5f,T) : 0;
        const float Weight=Flex*Flex*(.84f+.16f*FMath::Sin(V[1]*1.42f));
        Bends.Emplace(FMath::RoundToInt(255*Weight),0,0,255);
    }
    TArray<int32> Indices;
    Indices.SetNumUninitialized(IndexCount);
    Reader.Serialize(Indices.GetData(), IndexCount*sizeof(int32));
    for (int32 Index : Indices) if (!Points.IsValidIndex(Index)) return;
    UTexture2D* Atlas = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8, NAME_None,
        TConstArrayView64<uint8>(Bytes.GetData()+Reader.Tell(), Width*Height*4));
    if (!Atlas) return;
    Atlas->SRGB = true;
    Atlas->UpdateResource();

    // Express the ear midpoint in the reference pose. The skeletal attachment
    // then follows the body's head bone through idle, locomotion and driving.
    const FTransform Rest(Torso->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Bone));
    const FTransform Ears(FRotator(0,90,0), Rest.GetLocation()+FVector(0,-.75,1.4),FVector(1.045));
    Portrait = NewObject<UProceduralMeshComponent>(this);
    Portrait->SetupAttachment(Torso, Bone);
    Portrait->SetRelativeTransform(Ears.GetRelativeTransform(Rest));
    Portrait->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Portrait->SetCanEverAffectNavigation(false);
    Portrait->CreateMeshSection(0, Points, Indices, Normals, UV, Bends, TArray<FProcMeshTangent>(), false);
    Skin = UMaterialInstanceDynamic::Create(Material, Portrait);
    PreviousYaw=GetActorRotation().Yaw;
    Skin->SetTextureParameterValue(TEXT("Albedo"), Atlas);
    Portrait->SetMaterial(0, Skin);
    Portrait->RegisterComponent();
}

void AAkademCharacter::UpdateFringe(float Dt)
{
    if (!Skin || Dt<=0) return;
    const double Yaw=GetActorRotation().Yaw;
    const FVector Velocity=Seated ? FVector::ZeroVector : GetVelocity();
    const FVector Accel=GetActorQuat().UnrotateVector((Velocity-PreviousVelocity)/Dt).GetClampedToMaxSize(2200.);
    const double Turn=FMath::Clamp(FRotator::NormalizeAxis(Yaw-PreviousYaw)/Dt,-400.,400.);
    PreviousVelocity=Velocity;
    PreviousYaw=Yaw;
    const double Pace=FMath::Min(Velocity.Size2D()/450.,1.);
    Stride=FMath::Fmod(Stride+Velocity.Size2D()*Dt*.039,2.*UE_DOUBLE_PI);
    // Centimetres in head space. Braking, yaw and footfalls excite a damped
    // spring. Substeps limit overshoot on a slow frame, even after a pause.
    const FVector Target=FVector(.14*Pace-.00010*Accel.X,
        .32*Pace*FMath::Sin(Stride)-.00135*Turn-.00012*Accel.Y,
        Pace*(.29+.17*FMath::Cos(2.*Stride))-.00007*Accel.Z).GetClampedToMaxSize(.78);
    for (double Left=FMath::Min(Dt,.1f);Left>0;)
    {
        const double H=FMath::Min(Left,1./120.);
        FringeSpeed+=((Target-FringeBend)*495.-FringeSpeed*26.)*H;
        FringeBend=(FringeBend+FringeSpeed*H).GetClampedToMaxSize(.95);
        Left-=H;
    }
    const FVector Shift=Portrait->GetComponentQuat().RotateVector(FringeBend);
    Skin->SetVectorParameterValue(TEXT("FringeOffset"),FLinearColor(Shift.X,Shift.Y,Shift.Z,0));
}
