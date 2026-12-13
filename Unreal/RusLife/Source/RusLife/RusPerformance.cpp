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

// Keep the locomotion clip and apply only the arm chain needed by a prop or gesture.
struct FRusBodyProxy : FAnimSingleNodeInstanceProxy
{
    using FAnimSingleNodeInstanceProxy::FAnimSingleNodeInstanceProxy;
    FVector Goals[2];
    float Blend[2]={};
    int32 Wrists[2]={INDEX_NONE,INDEX_NONE};
    virtual void PreUpdate(UAnimInstance* Instance, float Dt) override
    {
        FAnimSingleNodeInstanceProxy::PreUpdate(Instance, Dt);
        auto* Body=CastChecked<URusBodyPose>(Instance);
        for(int Side=0;Side<2;Side++)
        {
            Goals[Side]=Body->Hands[Side];
            Blend[Side]=Body->Reach[Side];
            Wrists[Side]=Body->GetSkelMeshComponent()->GetBoneIndex(Side ? TEXT("hand_r") : TEXT("hand_l"));
        }
    }
    virtual bool Evaluate(FPoseContext& Output) override
    {
        if(!FAnimSingleNodeInstanceProxy::Evaluate(Output))return false;
        auto& Pose=Output.Pose;
        const auto& Bones=Pose.GetBoneContainer();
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

// Copy the body chain on the game thread, then add speech curves before the
// MetaHuman post-process RigLogic pass. Evaluation never dereferences an actor.
struct FRusFaceProxy : public FAnimInstanceProxy
{
    explicit FRusFaceProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    float Jaw=0, Funnel=0, Blink=0, Smile=0, Eye=0;
    TArray<TPair<int32,FTransform>> Spine;
    virtual void PreUpdate(UAnimInstance* Instance, float Seconds) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,Seconds);
        auto* Source=CastChecked<URusSpeechPose>(Instance);
        Jaw=Source->Jaw;Funnel=Source->Funnel;Blink=Source->Blink;Smile=Source->Smile;Eye=Source->Eye;
        Spine.Reset();
        USkeletalMeshComponent* Body=Source->Body.Get();
        auto* Face=Source->GetSkelMeshComponent();
        if(!Body||!Face)return;
        auto Bones=Body->GetBoneSpaceTransformsView();
        static const FName Names[]={TEXT("root"),TEXT("pelvis"),TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),
          TEXT("spine_04"),TEXT("spine_05"),TEXT("neck_01"),TEXT("neck_02"),TEXT("head")};
        for(auto Bone:Names){
            int32 Index=Body->GetBoneIndex(Bone),OutputIndex=Face->GetBoneIndex(Bone);
            if(Bones.IsValidIndex(Index)&&OutputIndex>=0)Spine.Emplace(OutputIndex,Bones[Index]);
        }
    }
    virtual bool Evaluate(FPoseContext& Output) override
    {
        Output.ResetToRefPose();
        for(const auto& Item:Spine){
            auto Index=Output.Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Item.Key));
            if(Index.IsValid())Output.Pose[Index]=Item.Value;
        }
        auto Curve=[&Output](FName Name,float Value){Output.Curve.Set(Name,Value);};
        Curve(TEXT("CTRL_expressions_jawOpen"),Jaw*.57f);
        Curve(TEXT("CTRL_expressions_mouthFunnelDL"),Funnel);
        Curve(TEXT("CTRL_expressions_mouthFunnelDR"),Funnel);
        Curve(TEXT("CTRL_expressions_mouthFunnelUL"),Funnel);
        Curve(TEXT("CTRL_expressions_mouthFunnelUR"),Funnel);
        Curve(TEXT("CTRL_expressions_eyeBlinkL"),Blink);
        Curve(TEXT("CTRL_expressions_eyeBlinkR"),Blink);
        Curve(TEXT("CTRL_expressions_mouthCornerPullL"),Smile);
        Curve(TEXT("CTRL_expressions_mouthCornerPullR"),Smile);
        Curve(TEXT("CTRL_expressions_eyeLookLeftL"),FMath::Max(0.f,Eye));
        Curve(TEXT("CTRL_expressions_eyeLookLeftR"),FMath::Max(0.f,Eye));
        Curve(TEXT("CTRL_expressions_eyeLookRightL"),FMath::Max(0.f,-Eye));
        Curve(TEXT("CTRL_expressions_eyeLookRightR"),FMath::Max(0.f,-Eye));
        return true;
    }
};
FAnimInstanceProxy* URusSpeechPose::CreateAnimInstanceProxy(){return new FRusFaceProxy(this);}
void URusSpeechPose::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FRusFaceProxy*>(Proxy);}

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
