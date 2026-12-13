#include "RusGameMode.h"
#include "StreetPlan.h"
#include "Components/SkeletalMeshComponent.h"
#include "ProceduralMeshComponent.h"

namespace
{
// Each profile is swept around the joints of the finished pose. All coordinates
// are in the actor's local centimetres, including when the actor is scaled.
struct FCloth
{
    static constexpr int32 Steps = 16;
    TArray<FVector> Vertices, Normals;
    TArray<int32> Indices;
    void Ring(FVector Center, FVector Front, FVector Right, double Length, double Width, bool First = false)
    {
        const int32 Start = Vertices.Num();
        for (int32 N = 0; N < Steps; ++N)
        {
            double Angle = N * (2 * UE_DOUBLE_PI / Steps);
            FVector A = Front * FMath::Cos(Angle), B = Right * FMath::Sin(Angle);
            Vertices.Add(Center + A * Length + B * Width);
            Normals.Add((A * Width + B * Length).GetSafeNormal());
            if (!First)
            {
                int32 I = Start + N, J = Start + (N + 1) % Steps;
                Indices.Append({I-Steps, J-Steps, I, J-Steps, J, I});
            }
        }
    }
    void Submit(UProceduralMeshComponent* Mesh, int32 Section)
    {
        if (Mesh->GetNumSections() <= Section)
            Mesh->CreateMeshSection(Section, Vertices, Indices, Normals, {}, {}, {}, false);
        else
            Mesh->UpdateMeshSection(Section, Vertices, Normals, {}, {}, {});
    }
};

void PoseClothes(UProceduralMeshComponent* Mesh, USkeletalMeshComponent* Body, bool Slim, bool Backpack)
{
    const auto Joint = [Body](FName Name) {
        return Body->GetSocketTransform(Name, RTS_Actor).GetLocation();
    };
    const FVector Up(0,0,1), Forward(0,1,0), Side(-1,0,0);
    FCloth Jeans, Jacket, Boots, Sole, Bag, Trim;
    const double Fit = Slim ? .94 : 1.03;
    const FVector Waist=(Joint(TEXT("thigh_l"))+Joint(TEXT("thigh_r")))*.5;
    if(Slim)
    {
        // The long overshirt sits outside the original garment at the hips.
        Jacket.Ring(Waist+Up*17,Forward,Side,9.7,14.1,true);
        Jacket.Ring(Waist+Up*9,Forward,Side,14.9,21.4);
        Jacket.Ring(Waist+Up*2,Forward,Side,16.9,23.5);
        Jacket.Ring(Waist-Up*10,Forward,Side,18.4,26.1);
        Jacket.Ring(Waist-Up*21,Forward,Side,20.6,29);
        Jacket.Ring(Waist-Up*23,Forward,Side,20.8,29.4);
    }
    Jeans.Ring(Waist+Up*11,Forward,Side,11.2*Fit,17.8*Fit,true);
    Jeans.Ring(Waist+Up*4,Forward,Side,13.6*Fit,20.6*Fit);
    Jeans.Ring(Waist-Up*2,Forward,Side,14.6*Fit,21.2*Fit);
    Jeans.Ring(Waist-Up*7,Forward,Side,12.9*Fit,20.2*Fit);
    Jeans.Ring(Waist-Up*8,Forward,Side,4,12);
    for (int Dir : {-1,1})
    {
        const FVector Hip = Joint(Dir < 0 ? TEXT("thigh_l") : TEXT("thigh_r"));
        const FVector Knee = Joint(Dir < 0 ? TEXT("calf_l") : TEXT("calf_r"));
        const FVector Foot = Joint(Dir < 0 ? TEXT("foot_l") : TEXT("foot_r"));
        const FVector Toes = Joint(Dir < 0 ? TEXT("ball_l") : TEXT("ball_r"));
        const FVector Thigh = (Hip-Knee).GetSafeNormal(), Leg = (Knee-Foot).GetSafeNormal();
        const FVector X = (Side ^ Thigh).GetSafeNormal(), Y = (Side ^ Leg).GetSafeNormal();
        const FVector Bend = (X+Y).GetSafeNormal();
        Jeans.Ring(Hip+Up*4,X,Side,11.7*Fit,11.1*Fit,true);
        Jeans.Ring(FMath::Lerp(Hip,Knee,.14),X,Side,12.3*Fit,11.8*Fit);
        Jeans.Ring(FMath::Lerp(Hip,Knee,.33),X,Side,11.5*Fit,10.7*Fit);
        Jeans.Ring(FMath::Lerp(Hip,Knee,.56),X,Side,10.1*Fit,9.1*Fit);
        Jeans.Ring(Knee+Thigh*6,X,Side,8.4*Fit,7.6*Fit);
        Jeans.Ring(Knee+Bend*.8,Bend,Side,8.3*Fit,7.5*Fit);
        Jeans.Ring(Knee-Leg*4,Y,Side,7.8*Fit,7.1*Fit);
        Jeans.Ring(Knee-Leg*13-Y*1.4,Y,Side,8.4*Fit,7.6*Fit);
        Jeans.Ring(Foot+Leg*9,Y,Side,6.7*Fit,6.3*Fit);
        Jeans.Ring(Foot+Leg*6+Y*.6,Y,Side,7.3*Fit,6.7*Fit);
        Jeans.Ring(Foot+Leg*3,Y,Side,6.1*Fit,6.2*Fit);
        Jeans.Ring(Foot+Leg,Y,Side,6.4*Fit,6.3*Fit);
        const FVector ShoeFront = ((Toes-Foot)+Leg*5).GetSafeNormal();
        const FVector Across = (Leg ^ ShoeFront).GetSafeNormal();
        const FVector Normal = ShoeFront ^ Across;
        const FVector Center = Foot + ShoeFront*7.4;
        Boots.Ring(Foot+Normal*8,ShoeFront,Across,5.6,5.5,true);
        Boots.Ring(Foot+Normal*3,ShoeFront,Across,6.4,6);
        Boots.Ring(Center-ShoeFront*2-Normal,ShoeFront,Across,12.8*Fit,6.7*Fit);
        Boots.Ring(Center-Normal*3.6,ShoeFront,Across,16.1*Fit,7.2*Fit);
        Boots.Ring(Center-Normal*7.4,ShoeFront,Across,16.3*Fit,7.1*Fit);
        Sole.Ring(Center-Normal*6.6,ShoeFront,Across,16.5*Fit,7.4*Fit,true);
        Sole.Ring(Center-Normal*8.9,ShoeFront,Across,16.3*Fit,7.3*Fit);
        Sole.Ring(Center-Normal*9,ShoeFront,Across,.01,.01);

        const FVector Shoulder = Joint(Dir < 0 ? TEXT("upperarm_l") : TEXT("upperarm_r"));
        const FVector Elbow = Joint(Dir < 0 ? TEXT("lowerarm_l") : TEXT("lowerarm_r"));
        const FVector Wrist = Joint(Dir < 0 ? TEXT("hand_l") : TEXT("hand_r"));
        const FVector Arm = (Shoulder-Elbow).GetSafeNormal(), Cuff = (Elbow-Wrist).GetSafeNormal();
        const FVector Sleeve = (Side ^ Arm).GetSafeNormal(), WristFront = (Side ^ Cuff).GetSafeNormal();
        // The arm can extend sideways during IK. Use a cross-section normal to
        // each bone so the sleeve keeps its thickness while carrying luggage.
        const FVector UpperSide = Arm ^ Sleeve, LowerSide = Cuff ^ WristFront;
        Jacket.Ring(FMath::Lerp(Shoulder,Elbow,.08),Sleeve,UpperSide,3,3,true);
        Jacket.Ring(FMath::Lerp(Shoulder,Elbow,.19),Sleeve,UpperSide,7.7*Fit,7.65*Fit);
        Jacket.Ring(FMath::Lerp(Shoulder,Elbow,.34),Sleeve,UpperSide,8.15*Fit,8.3*Fit);
        Jacket.Ring(FMath::Lerp(Shoulder,Elbow,.50),Sleeve,UpperSide,7.8*Fit,7.84*Fit);
        Jacket.Ring(FMath::Lerp(Shoulder,Elbow,.72),Sleeve,UpperSide,7.27*Fit,7.3*Fit);
        Jacket.Ring(Elbow,(Sleeve+WristFront).GetSafeNormal(),(UpperSide+LowerSide).GetSafeNormal(),7.1*Fit,6.95*Fit);
        Jacket.Ring(Elbow-Cuff*6,WristFront,LowerSide,6.7*Fit,6.2*Fit);
        Jacket.Ring(Wrist+Cuff*7,WristFront,LowerSide,5.2*Fit,4.9*Fit);
        Jacket.Ring(Wrist+Cuff*5,WristFront,LowerSide,5.5*Fit,5.2*Fit);
        Jacket.Ring(Wrist+Cuff*4,WristFront,LowerSide,4.3*Fit,4.3*Fit);
        Jacket.Ring(Wrist+Cuff,WristFront,LowerSide,4.2*Fit,4.1*Fit);
    }
    Jeans.Submit(Mesh,0);
    Jacket.Submit(Mesh,1);
    Boots.Submit(Mesh,2);
    Sole.Submit(Mesh,3);
    if (Backpack)
    {
        const FVector P = Joint(TEXT("spine_04")) - Forward*17 - Up*4;
        Bag.Ring(P+Up*21,Forward,Side,1,3,true);
        Bag.Ring(P+Up*19,Forward,Side,7,13);
        Bag.Ring(P+Up*14,Forward,Side,9,16);
        Bag.Ring(P-Up*13,Forward,Side,11,17);
        Bag.Ring(P-Up*21,Forward,Side,10,16);
        Bag.Ring(P-Up*23,Forward,Side,3,10);
        const FVector Pocket=P-Forward*10-Up*9;
        Trim.Ring(Pocket+Up*10,Forward,Side,1,10,true);
        Trim.Ring(Pocket+Up*8,Forward,Side,3.1,12);
        Trim.Ring(Pocket-Up*8,Forward,Side,4,12.6);
        Trim.Ring(Pocket-Up*10,Forward,Side,1,11);
        Bag.Ring(Pocket+Up*6,Forward,Side,3.64,12.4,true);
        Bag.Ring(Pocket+Up*4.6,Forward,Side,3.67,12.4);
        for(int Sign : {-1,1})
        {
            const FVector Edge=P+Side*12*Sign;
            Trim.Ring(Edge+Up*25+Forward*12,Forward,Side,8,2.6,true);
            Trim.Ring(Edge+Up*20+Forward*13,Forward,Side,11,2.8);
            Trim.Ring(Edge+Up*10+Forward*15,Forward,Side,14,2.7);
            Trim.Ring(Edge-Up*14+Forward*13,Forward,Side,12,2.6);
        }
        Bag.Submit(Mesh,4);
        Trim.Submit(Mesh,5);
    }
}
}

void ARusGameMode::Dress(int32 Index)
{
    auto* Body=Bodies[Index].Get();
    auto* Outfit=NewObject<UProceduralMeshComponent>(Actors[Index].Get());
    Outfit->SetupAttachment(Actors[Index]->GetRootComponent());
    Outfit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Outfit->SetCanEverAffectNavigation(false);
    Outfit->RegisterComponent();
    Outfit->SetMaterial(0,Material(0x2a3443));
    Outfit->SetMaterial(1,Material(RusStreet::Cast[Index].coat));
    Outfit->SetMaterial(2,Material(Index%2 ? 0x49382b : 0x222329));
    Outfit->SetMaterial(3,Material(0x716b63));
    Outfit->SetMaterial(4,Material(Index ? 0xc18a2f : 0x1c292b));
    Outfit->SetMaterial(5,Material(Index ? 0x715537 : 0x354344));
    Body->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(
        Outfit,[Body,Outfit,Index]() {
            if (IsValid(Body) && !Body->GetOwner()->IsHidden())
                PoseClothes(Outfit,Body,RusStreet::Cast[Index].female,Index==0 || Index==2);
        }));
}
