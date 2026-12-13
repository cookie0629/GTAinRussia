#include "RusGameMode.h"
#include "StreetPlan.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "IWebSocket.h"
#include "WebSocketsModule.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/Base64.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"

namespace
{
FString ReadString(const TSharedPtr<FJsonObject> &O, const TCHAR *Key)
{
    FString S;
    if (O)
        O->TryGetStringField(Key, S);
    return S;
}
FVector Unpack(const TArray<TSharedPtr<FJsonValue>> &Values)
{
    if (Values.Num() != 3)
        return FVector::ZeroVector;
    return FVector(Values[0]->AsNumber(), Values[1]->AsNumber(), Values[2]->AsNumber()) * 100;
}
FString Wire(const TSharedPtr<FJsonObject> &O)
{
    FString Out;
    auto Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
    FJsonSerializer::Serialize(O.ToSharedRef(), Writer);
    return Out;
}
} // namespace
void ARusGameMode::Launch()
{
    Token = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    Port = FMath::RandRange(26000, 48000);
    SocketAddress = FString::Printf(TEXT("127.0.0.1:%d"), Port);
    FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Service"));
    FString Args =
        FString::Printf(TEXT("server/desktop.ts %d %s %u"), Port, *Token, FPlatformProcess::GetCurrentProcessId());
    Service = FPlatformProcess::CreateProc(*(Root / TEXT("node.exe")), *Args, false, true, true, nullptr, 0, *Root,
                                           nullptr);
    NextTry = Elapsed + .55f;
    Status = Service.IsValid() ? TEXT("正在连接本地存档…") : TEXT("本机服务未找到，请检查 Service 目录。");
}
void ARusGameMode::Http(const FString &Path)
{
    auto Req = FHttpModule::Get().CreateRequest();
    Req->SetURL(TEXT("http://") + SocketAddress + TEXT("/api/") + Path);
    Req->SetVerb(Path == TEXT("import") ? TEXT("POST") : TEXT("GET"));
    Req->SetHeader(TEXT("Authorization"), TEXT("Bearer ") + Token);
    Req->SetTimeout(14.f);
    Req->OnProcessRequestComplete().BindWeakLambda(
        this, [this, Path](FHttpRequestPtr, FHttpResponsePtr Res, bool Ok) {
            if (Leaving)
                return;
            if (Path == TEXT("state"))
                Joining = false;
            if (!Ok || !Res)
            {
                Status = TEXT("连接失败，正在重试…");
                MessageUntil = Elapsed + 4;
                if (Path == TEXT("state") && Channel)
                    Channel->Close();
                return;
            }
            TSharedPtr<FJsonObject> O;
            if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Res->GetContentAsString()), O) || !O)
                return;
            if (Path == TEXT("health"))
            {
                auto Endpoint = [&O](const TCHAR* Name) -> FString {
                    double Code=0;
                    if (!O->TryGetNumberField(Name,Code)) return TEXT("未配置");
                    if (Code==200) return TEXT("可访问");
                    if (!Code) return TEXT("连接失败");
                    return FString::Printf(TEXT("HTTP %d"),int32(Code));
                };
                Status = FString::Printf(TEXT("本地识别 %s    本地对话 %s\nOpenAI %s    ElevenLabs %s"),
                    O->GetBoolField(TEXT("localSpeech")) ? TEXT("已装") : TEXT("未启用"),
                    O->GetBoolField(TEXT("localChat")) ? TEXT("已装") : TEXT("未启用"),
                    *Endpoint(TEXT("openai")),*Endpoint(TEXT("eleven")));
                MessageUntil = Elapsed + 8;
                return;
            }
            if (O->HasField(TEXT("error")))
            {
                Status = ReadString(O, TEXT("error"));
                MessageUntil = Elapsed + 5;
                return;
            }
            FirstSync = true;
            AllowImport = false;
            ConsumeState(O);
            if (!State)
                return;
            Status = TEXT("从地铁口出发  ·  F 重听留言  ·  M 地图");
            MessageUntil = Elapsed + 4;
            if (!AllowImport && State->GetIntegerField(TEXT("revision")) == 0)
                Send(TEXT("letter"));
        });
    Req->ProcessRequest();
}
void ARusGameMode::Connect()
{
    Joining = true;
    Waiting = false;
    NextTry = Elapsed + 2;
    TMap<FString, FString> Headers;
    Headers.Add(TEXT("Authorization"), TEXT("Bearer ") + Token);
    Channel = FWebSocketsModule::Get().CreateWebSocket(TEXT("ws://") + SocketAddress + TEXT("/api/voice"), FString(),
                                                       Headers);
    Channel->OnConnected().AddWeakLambda(this, [this]() { Http(TEXT("state")); });
    Channel->OnConnectionError().AddWeakLambda(this, [this](const FString &) {
        Joining = false;
        Waiting = false;
        Status = TEXT("本机对话服务未连接，自动重试中…");
        MessageUntil = Elapsed + 5;
    });
    Channel->OnClosed().AddWeakLambda(this, [this](int32, const FString &, bool) {
        Joining = false;
        Waiting = false;
    });
    Channel->OnMessage().AddUObject(this, &ARusGameMode::Receive);
    Channel->Connect();
}
void ARusGameMode::Send(const FString &Kind, const FString &Target, const FString &PCM)
{
    if (!Walker || !State || Waiting || Joining || !Channel || !Channel->IsConnected())
        return;
    if (Kind == TEXT("start") || Kind == TEXT("talk") || Kind == TEXT("replay") || Kind == TEXT("letter"))
        StopVoice();
    RequestID = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    CurrentKind = Kind;
    CurrentTarget = Target;
    auto O = MakeShared<FJsonObject>();
    O->SetStringField(TEXT("id"), RequestID);
    O->SetStringField(TEXT("kind"), Kind);
    O->SetNumberField(TEXT("revision"), State->GetIntegerField(TEXT("revision")));
    auto Pos = Walker->GetActorLocation() * .01;
    O->SetArrayField(TEXT("point"), {MakeShared<FJsonValueNumber>(Pos.X), MakeShared<FJsonValueNumber>(Pos.Y),
                                     MakeShared<FJsonValueNumber>(0)});
    if (Partner && Kind != TEXT("walk"))
        O->SetStringField(TEXT("actor"), UTF8_TO_TCHAR(RusStreet::Cast[Partner].id));
    if (!PCM.IsEmpty())
        O->SetStringField(TEXT("pcm"), PCM);
    if (!Target.IsEmpty())
        O->SetStringField(Kind == TEXT("talk") ? TEXT("text") : TEXT("target"), Target);
    Waiting = true;
    SinceConnect = Elapsed;
    RequestStartedAt=FPlatformTime::Seconds();
    Channel->Send(Wire(O));
}
void ARusGameMode::ConsumeState(TSharedPtr<FJsonObject> O)
{
    const TSharedPtr<FJsonObject> *Data;
    if (O->TryGetObjectField(TEXT("usage"), Data))
        Costs = FString::Printf(TEXT("今日云端估算   $%.3f / $%.2f"), (*Data)->GetNumberField(TEXT("estimatedUSD")),
                                (*Data)->GetNumberField(TEXT("limitUSD")));
    if (!O->TryGetObjectField(TEXT("state"), Data) || !Walker)
        return;
    if (State && (*Data)->GetNumberField(TEXT("revision")) < State->GetNumberField(TEXT("revision")))
        return;
    const bool WasSeated = City && City->GetBoolField(TEXT("seat"));
    State = *Data;
    City = State->GetObjectField(TEXT("city"));
    const bool Seated = City->GetBoolField(TEXT("seat"));
    if (Seated != WasSeated)
    {
        if (Seated)
        {
            Walker->GetCharacterMovement()->StopMovementImmediately();
            const FVector Chair(1800,1897,126), StageCenter(2440,2680,167);
            Closeup->SetActorLocationAndRotation(Chair,(StageCenter-Chair).Rotation());
            PC->SetViewTargetWithBlend(Closeup,.46f,VTBlend_EaseInOut,2.f);
        }
        else
            PC->SetViewTargetWithBlend(Walker,.41f,VTBlend_EaseInOut,2.f);
    }
    if (State->GetIntegerField(TEXT("revision")) > 0)
        AllowImport = false;
    if (O->HasField(TEXT("canImport")))
        AllowImport = O->GetBoolField(TEXT("canImport"));
    const bool Open = City->GetBoolField(TEXT("homeOpen"));
    Door->SetVisibility(!Open);
    Door->SetCollisionEnabled(Open ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
    if (FirstSync || ((CurrentTarget == TEXT("tram") || CurrentKind == TEXT("rest")) && ReadString(O, TEXT("id")) == RequestID &&
                      ReadString(O, TEXT("type")) == TEXT("reply")))
    {
        Walker->SetActorLocation(Unpack(City->GetArrayField(TEXT("position"))) + FVector(0, 0, 95), false, nullptr,
                                 ETeleportType::TeleportPhysics);
    }
    if (O->TryGetObjectField(TEXT("actors"), Data))
    {
        for (int32 I = 1; I < Goals.Num(); I++)
            Goals[I] = Unpack((*Data)->GetArrayField(UTF8_TO_TCHAR(RusStreet::Cast[I].id)));
    }
    if (Partner && ReadString(O, TEXT("id")) == RequestID && O->HasField(TEXT("actor")))
    {
        Cards = O->GetArrayField(TEXT("cards"));
        Choice = 0;
    }
}
void ARusGameMode::Receive(const FString &Data)
{
    TSharedPtr<FJsonObject> O;
    if (Leaving || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data), O) || !O)
        return;
    ConsumeState(O);
    if (ReadString(O, TEXT("id")) != RequestID)
        return;
    auto Type = ReadString(O, TEXT("type"));
    if (Type == TEXT("error"))
    {
        Status = ReadString(O, TEXT("error"));
        MessageUntil = Elapsed + 6;
        Waiting = false;
        if (CurrentKind == TEXT("start"))
            EndConversation();
    }
    else if (Type == TEXT("reply"))
    {
        auto Text = ReadString(O, TEXT("reply"));
        if (!Text.IsEmpty())
        {
            Reply = Text;
            Translation = ReadString(O, TEXT("zh"));
            if (CurrentKind != TEXT("replay"))
                Heard = ReadString(O, TEXT("heard"));
            ChatTime = Elapsed;
            Pointing = ReadString(O, TEXT("gesture")) == TEXT("point");
            if (!Partner)
            {
                Status = Reply;
                MessageUntil = Elapsed + 6;
            }
        }
    }
    else if (Type == TEXT("audio"))
    {
        TArray<uint8> Bytes;
        if (!FBase64::Decode(ReadString(O, TEXT("pcm")), Bytes) || Bytes.Num() < 2)
            return;
        for (auto &Item : O->GetArrayField(TEXT("mouth")))
        {
            auto V = Item->AsObject();
            Mouth.Add(FVector(V->GetNumberField(TEXT("at")), V->GetNumberField(TEXT("open")),
                              V->GetNumberField(TEXT("round"))));
        }
        if (!Speech)
        {
            Speech = NewObject<USoundWaveProcedural>(this);
            Speech->SetSampleRate(24000);
            Speech->NumChannels = 1;
            Speech->Duration = INDEFINITELY_LOOPING_DURATION;
            Speech->bLooping = false;
        }
        Speech->QueueAudio(Bytes.GetData(), Bytes.Num());
        if (!Player)
        {
            Player = UGameplayStatics::SpawnSound2D(this, Speech, 1, VoiceRate, 0, nullptr, false, false);
            SpeechStart = Elapsed;
            if (Duration && Player)
            {
                const auto Row = FString::Printf(TEXT("%s,%d,%.1f\n"), *CurrentKind, Partner,
                                                  (FPlatformTime::Seconds()-RequestStartedAt)*1000.);
                FFileHelper::SaveStringToFile(Row, *(ReportFolder/TEXT("speech.csv")),
                    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
            }
        }
    }
    else if (Type == TEXT("end"))
        Waiting = false;
}
void ARusGameMode::StopVoice()
{
    if (Player)
    {
        Player->Stop();
        Player->DestroyComponent();
        Player = nullptr;
    }
    Speech = nullptr;
    Mouth.Reset();
    SpeechStart = 0;
}
void ARusGameMode::Interrupt()
{
    StopVoice();
    if (Waiting && Channel && Channel->IsConnected())
    {
        auto O = MakeShared<FJsonObject>();
        O->SetStringField(TEXT("kind"), TEXT("interrupt"));
        O->SetStringField(TEXT("id"), RequestID);
        Channel->Send(Wire(O));
    }
    Waiting = false;
    RequestID.Reset();
}
void ARusGameMode::Record(bool Start)
{
    if (Start)
    {
        Interrupt();
        Recording.Reset();
        CapturePhase = 0;
        CaptureSum = 0;
        CaptureCount = 0;
        Audio::FAudioCaptureDeviceParams Params;
        auto Capture = [this](const void *Data, int32 Frames, int32 Channels, int32 Rate, double, bool) {
            if (!Data || Rate <= 0 || Channels <= 0)
                return;
            FScopeLock Lock(&CaptureLock);
            const float *Samples = static_cast<const float *>(Data);
            for (int32 I = 0; I < Frames && Recording.Num() < 480000; ++I)
            {
                for (int32 C = 0; C < Channels; ++C)
                    CaptureSum += Samples[I * Channels + C];
                CaptureCount += Channels;
                CapturePhase += 16000;
                if (CapturePhase >= Rate)
                {
                    Recording.Add(static_cast<int16>(32767.f * FMath::Clamp(CaptureSum / CaptureCount, -1.f, 1.f)));
                    CapturePhase -= Rate;
                    CaptureSum = 0;
                    CaptureCount = 0;
                }
            }
        };
        IsRecording = Recorder.OpenAudioCaptureStream(Params, MoveTemp(Capture), 1024) && Recorder.StartStream();
        if (!IsRecording)
        {
            if (Recorder.IsStreamOpen())
                Recorder.CloseStream();
            Status = TEXT("麦克风不可用，请检查 Windows 权限，或按 Enter 输入俄语。");
            MessageUntil = Elapsed + 6;
        }
    }
    else if (IsRecording)
    {
        IsRecording = false;
        Recorder.StopStream();
        Recorder.CloseStream();
        FScopeLock Lock(&CaptureLock);
        if (Partner && !Leaving && Recording.Num() >= 1600)
            Send(TEXT("talk"), TEXT(""),
                 FBase64::Encode(reinterpret_cast<const uint8 *>(Recording.GetData()), Recording.Num() * 2));
        Recording.Reset();
    }
}
