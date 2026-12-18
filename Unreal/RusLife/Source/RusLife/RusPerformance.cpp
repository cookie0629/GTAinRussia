#include "RusPerformance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSingleNodeInstanceProxy.h"
#include "TwoBoneIK.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

// Layer hand and foot targets onto the locomotion clip during entry and driving.
struct FRusBodyProxy : FAnimSingleNodeInstanceProxy
{
    using FAnimSingleNodeInstanceProxy::FAnimSingleNodeInstanceProxy;
    FVector Goals[2];
    float Blend[2]={};
    int32 Wrists[2]={INDEX_NONE,INDEX_NONE};
    int32 Feet[2]={INDEX_NONE,INDEX_NONE};
    float Seated = 0;
    virtual void PreUpdate(UAnimInstance* Instance, float Dt) override
    {
        FAnimSingleNodeInstanceProxy::PreUpdate(Instance, Dt);
        auto* Body=CastChecked<URusBodyPose>(Instance);
        Seated=Body->SeatWeight;
        for(int Side=0;Side<2;Side++)
        {
            Goals[Side]=Body->Hands[Side];
            Blend[Side]=Body->Reach[Side];
            Wrists[Side]=Body->GetSkelMeshComponent()->GetBoneIndex(Side ? TEXT("hand_r") : TEXT("hand_l"));
            if(Seated)Feet[Side]=Body->GetSkelMeshComponent()->GetBoneIndex(Side ? TEXT("foot_r") : TEXT("foot_l"));
        }
    }
    virtual bool Evaluate(FPoseContext& Output) override
    {
        if(!FAnimSingleNodeInstanceProxy::Evaluate(Output))return false;
        auto& Pose=Output.Pose;
        const auto& Bones=Pose.GetBoneContainer();
        if(Seated)
        {
            for(int Side=0; Side<2; ++Side)
            {
                if(Feet[Side]==INDEX_NONE)continue;
                const auto Foot=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Feet[Side]));
                if(!Foot.IsValid())continue;
                const auto Knee=Bones.GetParentBoneIndex(Foot);
                if(!Knee.IsValid())continue;
                const auto Hip=Bones.GetParentBoneIndex(Knee);
                if(!Hip.IsValid())continue;
                FTransform Base=FTransform::Identity;
                for(auto I=Bones.GetParentBoneIndex(Hip); I.IsValid(); I=Bones.GetParentBoneIndex(I))
                    Base=Base*Pose[I];
                FTransform A=Pose[Hip]*Base, B=Pose[Knee]*A, C=Pose[Foot]*B;
                const double X=Side ? -14 : 14;
                const FVector Target=FMath::Lerp(C.GetTranslation(),FVector(X,64,57),double(Seated));
                AnimationCore::SolveTwoBoneIK(A,B,C,FVector(X,70,116),Target,false,1.,1.);
                Pose[Hip].SetRotation(A.GetRelativeTransform(Base).GetRotation().GetNormalized());
                Pose[Knee].SetRotation(B.GetRelativeTransform(A).GetRotation().GetNormalized());
            }
        }
        for(int Side=0;Side<2;Side++)
        {
            if(Blend[Side]<.001f || Wrists[Side]==INDEX_NONE)continue;
            auto Hand=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Wrists[Side]));
            if(!Hand.IsValid())continue;
            const auto Elbow=Bones.GetParentBoneIndex(Hand);
            if(!Elbow.IsValid())continue;
            const auto Shoulder=Bones.GetParentBoneIndex(Elbow);
            if(!Shoulder.IsValid())continue;
            FTransform Parent=FTransform::Identity;
            for(auto I=Bones.GetParentBoneIndex(Shoulder); I.IsValid(); I=Bones.GetParentBoneIndex(I))
                Parent=Parent * Pose[I];
            FTransform A=Pose[Shoulder]*Parent, B=Pose[Elbow]*A, C=Pose[Hand]*B;
            const auto Target=FMath::Lerp(C.GetTranslation(),Goals[Side],double(Blend[Side]));
            AnimationCore::SolveTwoBoneIK(A,B,C,FVector(Side ? -54 : 54,-32,88),Target,false,1.,1.);
            Pose[Shoulder].SetRotation(A.GetRelativeTransform(Parent).GetRotation().GetNormalized());
            Pose[Elbow].SetRotation(B.GetRelativeTransform(A).GetRotation().GetNormalized());
        }
        return true;
    }
};
FAnimInstanceProxy* URusBodyPose::CreateAnimInstanceProxy(){return new FRusBodyProxy(this);}
void URusBodyPose::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FRusBodyProxy*>(Proxy);}

bool URusMotionLibrary::MakeBodyMotion(const FString& Clip,const FString& Name,USkeletalMesh* Target)
{
#if WITH_EDITOR
    if(!Target||!Target->GetSkeleton())return false;
    const FString Source=TEXT("/MetaHumanCharacter/Optional/Animation/UEFNAnimPreset/Locomotion/")+Clip+TEXT(".")+Clip;
    auto* Sequence=LoadObject<UAnimSequence>(nullptr,*Source);
    if(!Sequence)return false;
    FString Path=TEXT("/Game/RusLife/Motion/")+Name;
    if(FPackageName::DoesPackageExist(Path))return true;
    auto* Package=CreatePackage(*Path);
    auto* Result=DuplicateObject<UAnimSequence>(Sequence,Package,FName(*Name));
    Result->SetFlags(RF_Public|RF_Standalone);
    Result->SetPreviewMesh(Target);
    if(!Result->ReplaceSkeleton(Target->GetSkeleton(),false))return false;
    Result->PostEditChange();
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Standalone|RF_Public;
    FString Out=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Result,*Out,Args);
#else
    return false;
#endif
}
