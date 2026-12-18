#include "AkademGameMode.h"
#include "AkademHome.h"
#include "AkademVehicle.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/Crc.h"

uint32 UAkademSaveGame::Digest() const
{
    uint32 Value=0;
    auto Feed=[&](const auto& V){ Value=FCrc::MemCrc32(&V,sizeof(V),Value); };
    Feed(Schema); Feed(MapVersion); Feed(Revision);
    Feed(Foot); Feed(Yaw); Feed(Car); Feed(CarYaw); Feed(InCar); Feed(Lights); Feed(Doors);
    return Value;
}

bool UAkademSaveGame::ValidSnapshot() const
{
    return Schema==1 && MapVersion==1 && Revision>0 && Revision<MAX_int32 && Checksum==Digest()
        && !Foot.ContainsNaN() && !Car.ContainsNaN() && FMath::IsFinite(Yaw) && FMath::IsFinite(CarYaw)
        && FMath::Abs(Car.Z-100)<50 && Foot.Z>0 && Foot.Z<900 && Car.Size2D()<600000 && Foot.Size2D()<600000;
}

FString AAkademPlayerController::Slot(int32 Index) const
{
    const FString Prefix=Test.IsEmpty() ? TEXT("Akadem_") : TEXT("AkademTest_")+FString::FromInt(GetTypeHash(ReportDir))+TEXT("_");
    return Prefix+(InLab?TEXT("Lab_"):TEXT(""))+(Index==0?TEXT("v1_A"):TEXT("v1_B"));
}

void AAkademPlayerController::ReadSave()
{
    int32 Found=0;
    for(int32 I=0; I<2; ++I)
    {
        const auto Id=Slot(I);
        if(!UGameplayStatics::DoesSaveGameExist(Id,0)) continue;
        ++Found;
        auto* S=Cast<UAkademSaveGame>(UGameplayStatics::LoadGameFromSlot(Id,0));
        if(!S) continue;
        if(S->Schema>1 || S->MapVersion>1) ProtectedSlot=true;
        if(S->ValidSnapshot() && (!Snapshot || Snapshot->Revision<S->Revision))
        {
            Snapshot=S;
            ActiveSlot=I;
        }
    }
    if (Found && !Snapshot) ProtectedSlot=true;
    if (ProtectedSlot) Show(TEXT("存档无法兼容，已启用只读模式"));
}

void AAkademPlayerController::Save()
{
    PendingSave=false;
    if (ProtectedSlot) { Show(TEXT("旧存档已保护，暂不写入")); return; }
    if (Saving || Transition>0 || Home->Moving()) { PendingSave=true; return; }
    if (Stopped<.5f || (!Driving() && Hero->GetCharacterMovement()->IsFalling()) ||
        Vehicle->GetActorUpVector().Z<.88)
    {
        Show(TEXT("请在车辆停稳、人物落地后保存"));
        return;
    }
    auto* Next=NewObject<UAkademSaveGame>();
    Next->Revision=Snapshot ? Snapshot->Revision+1 : 1;
    Next->Foot=Driving() ? LastStand : Hero->GetActorLocation();
    Next->Yaw=Hero->GetActorRotation().Yaw;
    Next->InCar=Driving();
    Next->Lights=Headlights;
    Next->Car=Vehicle->GetActorLocation();
    Next->CarYaw=Vehicle->GetActorRotation().Yaw;
    Next->Doors=Home->State();
    Next->Checksum=Next->Digest();
    if (!Next->ValidSnapshot()) { Show(TEXT("当前位置不可存档")); return; }
    int32 Target=ActiveSlot==0 ? 1 : 0;
    Saving=true;
    FAsyncSaveGameToSlotDelegate Done;
    Done.BindWeakLambda(this,[this,Target,CRC=Next->Checksum](const FString& Id,int32 User,bool Success)
    {
        Saving=false;
        auto* Copy=Success ? Cast<UAkademSaveGame>(UGameplayStatics::LoadGameFromSlot(Id,User)) : nullptr;
        if (!Copy || !Copy->ValidSnapshot() || Copy->Checksum!=CRC)
        {
            Show(TEXT("保存失败，保留上次记录"));
            return;
        }
        ActiveSlot=Target;
        Snapshot=Copy;
        Show(TEXT("已保存    ")+FDateTime::Now().ToString(TEXT("%H:%M")));
        if(!Test.IsEmpty()) Report(FString::Printf(TEXT("Saved and reloaded revision=%d"),Copy->Revision));
    });
    UGameplayStatics::AsyncSaveGameToSlot(Next,Slot(Target),0,Done);
}
