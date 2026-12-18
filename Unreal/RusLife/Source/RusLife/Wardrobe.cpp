#include "Akadem/AkademGameMode.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
// Each profile is swept around the joints of the finished pose. All coordinates
// are in skeletal component space, matching the mesh attachment below.
struct FCloth
{
    static constexpr int32 Steps = 24;
    TArray<FVector> Vertices, Normals;
    TArray<int32> Indices;
    void Ring(FVector Center, FVector Front, FVector Right, double Length, double Width, bool First = false,
              double Slope = 0, bool ToeBox = false)
    {
        const int32 Start = Vertices.Num();
        for (int32 N = 0; N < Steps; ++N)
        {
            double Angle = N * (2 * UE_DOUBLE_PI / Steps);
            FVector A = Front * FMath::Cos(Angle), B = Right * FMath::Sin(Angle);
            // Round the front corners of a shoe without widening the heel.
            const double Flare = ToeBox ? FMath::Max(0.,FMath::Cos(Angle)) : 0.;
            Vertices.Add(Center + A * Length + B * (Width * (1. + .65*Flare*Flare)));
            Normals.Add(((A * Width + B * Length).GetSafeNormal() + (Front^Right)*Slope).GetSafeNormal());
            if (!First)
            {
                int32 I = Start + N, J = Start + (N + 1) % Steps;
                Indices.Append({I-Steps, J-Steps, I, J-Steps, J, I});
            }
        }
    }
    void Submit(UProceduralMeshComponent* Mesh, int32 Section)
    {
        if (Mesh->GetNumSections() <= Section || Mesh->GetProcMeshSection(Section)->ProcVertexBuffer.IsEmpty())
            Mesh->CreateMeshSection(Section, Vertices, Indices, Normals, {}, {}, {}, false);
        else
            Mesh->UpdateMeshSection(Section, Vertices, Normals, {}, {}, {});
    }
};

// The chest follows the shoulders while the hem follows the pelvis. Keeping
// the two frames independent lets the shirt twist as the arm swings forward.
void PoseAkademShirt(UProceduralMeshComponent* Mesh, USkeletalMeshComponent* Body, FVector Waist)
{
    const auto Joint = [Body](FName Bone) { return Body->GetSocketTransform(Bone,RTS_Component).GetLocation(); };
    const FVector L = Joint(TEXT("upperarm_l")), R = Joint(TEXT("upperarm_r"));
    const FVector Shoulders = (L+R)*.5;
    const FVector Up = (Shoulders-Waist).GetSafeNormal();
    const FVector Front = ((R-L)^Up).GetSafeNormal(), Right = Up^Front;
    const FVector HipSide = (Joint(TEXT("thigh_r"))-Joint(TEXT("thigh_l"))).GetSafeNormal();
    const FVector Neck = Joint(TEXT("neck_01"));
    const FVector Collar = Shoulders + Up*7.0 + Front*FVector::DotProduct(Neck-Shoulders,Front);
    FCloth Shirt, Seams, Arms;
    const FVector CollarFront = (Front-Up*.21).GetSafeNormal();
    Seams.Ring(Collar+Up*.7,CollarFront,Right,5.1,5.2,true);
    Seams.Ring(Collar+Up*.75,CollarFront,Right,7.4,7.5);
    Seams.Ring(Collar-Up*.65,CollarFront,Right,8.3,8.5);
    Shirt.Ring(Collar,CollarFront,Right,6.8,7.1,true);
    Shirt.Ring(Collar-Up*.85,CollarFront,Right,8.6,9.2);
    Shirt.Ring(Shoulders+Up*5.1,Front,Right,9.9,17.65,false,1.5);
    Shirt.Ring(Shoulders+Up*2.8,Front,Right,11.2,21.6,false,.7);
    Shirt.Ring(Shoulders-Up*1.7,Front,Right,12.35,22.4,false,.15);
    auto Chest = [&](double Height,double Depth,double Width,double Offset)
    {
        const FVector Across = FMath::Lerp(HipSide,Right,Height).GetSafeNormal();
        const FVector Out = (Across^Up).GetSafeNormal();
        Shirt.Ring(FMath::Lerp(Waist,Shoulders,Height)+Out*Offset,Out,Up^Out,Depth,Width);
    };
    // The fitted shirt rounds the upper chest, then tapers into the waist.
    Chest(.89,13.2,21.45,.65);
    Chest(.82,13.95,20.85,1.3);
    Chest(.75,13.85,20.05,1.5);
    Chest(.69,13.05,19.15,1.1);
    Chest(.60,12.15,17.95,.75);
    Chest(.49,11.45,16.35,.50);
    Chest(.41,11.1,15.70,.45);
    Chest(.34,11.4,16.0,.45);
    Chest(.31,11.85,16.5,.45);
    Chest(.25,12.35,17.3,.35);
    Chest(.21,12.0,17.4,.45);
    Chest(.15,12.85,18.0,.2);
    Chest(.09,13.35,18.45,.1);
    Chest(.03,13.75,18.7,.1);
    Chest(.02,13.4,18.5,.1);

    for (int32 Side : {-1,1})
    {
        const FVector Shoulder = Side < 0 ? L : R;
        const FVector Elbow = Joint(Side < 0 ? TEXT("lowerarm_l") : TEXT("lowerarm_r"));
        const FVector Arm = (Shoulder-Elbow).GetSafeNormal();
        const FVector Out = (Right^Arm).GetSafeNormal(UE_SMALL_NUMBER,Front);
        const FVector Across = Arm^Out;
        // The sleeve grows out of the shoulder yoke. The first ring is a
        // closed pole, so an overhead view cannot see through the sleeve.
        const FVector Cap = Shoulder-Right*(Side*3.9);
        Shirt.Ring(Cap+Up*4.9,Front,Right,0,0,true,100.);
        Shirt.Ring(Cap+Up*4.5,Front,Right,4.3,4.2,false,2.4);
        Shirt.Ring(Cap+Up*3.5+Right*(Side*1.0),Front,Right,6.1,5.8,false,1.4);
        Shirt.Ring(Cap+Up*1.8+Right*(Side*2.1),Front,Right,6.9,6.45,false,.65);
        Shirt.Ring(Shoulder-Right*(Side*.7)-Arm*.4,Out,Across,7.35,6.95,false,.3);
        Shirt.Ring(FMath::Lerp(Shoulder,Elbow,.22),Out,Across,7.3,6.95);
        Shirt.Ring(FMath::Lerp(Shoulder,Elbow,.38),Out,Across,7.05,6.75);
        const FVector End = FMath::Lerp(Shoulder,Elbow,.455);
        Shirt.Ring(End,Out,Across,6.9,6.65);
        Seams.Ring(End+Arm*.85,Out,Across,7.05,6.8,true);
        Seams.Ring(End-Arm*.55,Out,Across,7.05,6.8);
        Seams.Ring(End-Arm*.62,Out,Across,4.75,4.55);
        // Connect the cropped MetaHuman arm mesh to the inside of the cuff.
        Arms.Ring(End+Arm*2,Out,Across,5.1,4.9,true);
        Arms.Ring(End-Arm,Out,Across,5.45,5.1);
        Arms.Ring(FMath::Lerp(Shoulder,Elbow,.56)+Out*.30,Out,Across,5.60,5.18);
        Arms.Ring(FMath::Lerp(Shoulder,Elbow,.64)+Out*.44,Out,Across,5.45,5.02);
        Arms.Ring(FMath::Lerp(Shoulder,Elbow,.73)+Out*.30,Out,Across,5.0,4.65);
        Arms.Ring(FMath::Lerp(Shoulder,Elbow,.85)+Out*.04,Out,Across,4.42,4.19);
        Arms.Ring(Elbow+Arm*2,Out,Across,4.1,4.0);
    }
    Shirt.Submit(Mesh,1);
    Seams.Submit(Mesh,4);
    Arms.Submit(Mesh,5);
}

void PoseClothes(UProceduralMeshComponent* Mesh, USkeletalMeshComponent* Body)
{
    const auto Joint = [Body](FName Name) {
        return Body->GetSocketTransform(Name, RTS_Component).GetLocation();
    };
    const FVector Up(0,0,1), Side(-1,0,0);
    FCloth Jeans, Boots, Sole;
    const FVector Waist=(Joint(TEXT("thigh_l"))+Joint(TEXT("thigh_r")))*.5;
    const FVector Hips = Joint(TEXT("thigh_r"))-Joint(TEXT("thigh_l"));
    const FVector Facing = (Hips^Up).GetSafeNormal();
    const FVector HipSide = Up^Facing;
    Jeans.Ring(Waist+Up*7,Facing,HipSide,9.2,14.8,true);
    Jeans.Ring(Waist+Up*3,Facing,HipSide,11.5,16.1);
    Jeans.Ring(Waist-Up*1,Facing,HipSide,12.4,18.0);
    Jeans.Ring(Waist-Up*6,Facing,HipSide,12.8,19.85);
    Jeans.Ring(Waist-Up*9,Facing,HipSide,10.75,18.3);
    Jeans.Ring(Waist-Up*11,Facing,HipSide,3.5,10);
    for (int Dir : {-1,1})
    {
        const FVector Hip = Joint(Dir < 0 ? TEXT("thigh_l") : TEXT("thigh_r"));
        const FVector Knee = Joint(Dir < 0 ? TEXT("calf_l") : TEXT("calf_r"));
        const FVector Foot = Joint(Dir < 0 ? TEXT("foot_l") : TEXT("foot_r"));
        const FVector Toes = Joint(Dir < 0 ? TEXT("ball_l") : TEXT("ball_r"));
        const FVector Thigh = (Hip-Knee).GetSafeNormal(), Leg = (Knee-Foot).GetSafeNormal();
        const FVector X = (Side ^ Thigh).GetSafeNormal(), Y = (Side ^ Leg).GetSafeNormal();
        const FVector Bend = (X+Y).GetSafeNormal();
        const FVector ShoeFront = ((Toes-Foot)+Leg*5).GetSafeNormal();
        const FVector Across = (Leg ^ ShoeFront).GetSafeNormal();
        const FVector Normal = ShoeFront ^ Across;
        // Keep the leg perpendicular to its bone as the driver sits.
        // Join the two axes at a bisecting cross section at the knee.
        const FVector Upper = Thigh^X, Lower = Leg^Y;
        Jeans.Ring(Hip+Thigh*2,X,Upper,5.5,5.6,true);
        Jeans.Ring(FMath::Lerp(Hip,Knee,.14),X,Upper,11.5,10.35);
        Jeans.Ring(FMath::Lerp(Hip,Knee,.32)+X*.7,X,Upper,10.8,9.8);
        Jeans.Ring(FMath::Lerp(Hip,Knee,.54)+X*.8,X,Upper,9.45,8.85);
        Jeans.Ring(FMath::Lerp(Hip,Knee,.74)+X*.6,X,Upper,8.55,7.95);
        Jeans.Ring(Knee+Thigh*6,X,Upper,7.8,7.2);
        Jeans.Ring(Knee+Bend*.65,Bend,(Upper+Lower).GetSafeNormal(),7.65,6.95);
        Jeans.Ring(Knee-Leg*6-Y*.7,Y,Lower,7.45,6.8);
        Jeans.Ring(Knee-Leg*13-Y*1.2,Y,Lower,7.75,7.05);
        Jeans.Ring(Knee-Leg*20-Y*1.05,Y,Lower,7.55,6.9);
        Jeans.Ring(Foot+Leg*11,Y,Lower,6.5,6.05);
        Jeans.Ring(Foot+Leg*6+Y*.45,Y,Lower,6.7,6.3);
        Jeans.Ring(Foot+Leg*3,Y,Lower,6.2,6.0);
        Jeans.Ring(Foot+Leg,Y,Lower,6.5,6.15);
        const FVector Midsole = Foot + ShoeFront*7.7;
        Boots.Ring(Foot+Normal*8,ShoeFront,Across,5.2,5.15,true);
        Boots.Ring(Foot+Normal*3,ShoeFront,Across,5.9,5.6);
        Boots.Ring(Midsole-ShoeFront*2-Normal,ShoeFront,Across,13.0,6.35,false,.35,true);
        Boots.Ring(Midsole-Normal*3.6,ShoeFront,Across,15.2,6.45,false,.18,true);
        Boots.Ring(Midsole-Normal*7.4,ShoeFront,Across,15.35,6.4,false,0,true);
        Sole.Ring(Midsole-Normal*6.6,ShoeFront,Across,15.65,6.75,true,0,true);
        Sole.Ring(Midsole-Normal*8.9,ShoeFront,Across,15.45,6.65,false,0,true);
        Sole.Ring(Midsole-Normal*9,ShoeFront,Across,.01,.01);
    }
    Jeans.Submit(Mesh,0);
    PoseAkademShirt(Mesh,Body,Waist);
    Boots.Submit(Mesh,2);
    Sole.Submit(Mesh,3);
}
}

void AAkademCharacter::DressAkadem(USkeletalMeshComponent* Torso)
{
    auto* Fabric = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RusLife/Street/M_Fabric.M_Fabric"));
    if (!Fabric) return;
    // Keep hidden joints in the animation pose for the trousers and seated
    // IK, but omit the underlying skin when the skeletal mesh is rendered.
    Torso->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Torso->HideBoneByName(TEXT("thigh_l"),PBO_None);
    Torso->HideBoneByName(TEXT("thigh_r"),PBO_None);
    auto* Outfit = NewObject<UProceduralMeshComponent>(this);
    Outfit->SetupAttachment(Torso);
    Outfit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Outfit->SetCanEverAffectNavigation(false);
    Outfit->RegisterComponent();

    const FColor Palette[] = { FColor(40,44,52), FColor(24,25,29), FColor(28,29,33),
                               FColor(84,84,87), FColor(36,37,40), FColor(224,169,144) };
    int32 MaterialIndex = 0;
    for (const FColor& Shade : Palette)
    {
        auto* Dye = UMaterialInstanceDynamic::Create(Fabric,Outfit);
        Dye->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Shade));
        Outfit->SetMaterial(MaterialIndex++,Dye);
    }
    // The procedural upper arms and the original forearms share one material.
    for (int32 I=0; I<Torso->GetNumMaterials(); ++I)
        Torso->SetMaterial(I,Outfit->GetMaterial(5));

    Torso->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(
        Outfit,[Torso,Outfit]() {
            if (IsValid(Torso) && !Torso->GetOwner()->IsHidden())
                PoseClothes(Outfit,Torso);
        }));
}
