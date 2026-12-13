#include "RusGameMode.h"
#include "StreetPlan.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Styling/CoreStyle.h"

void URusScreen::Build()
{
    auto *Root = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Root;
    auto Add = [&](UWidget *W, float AnchorX, float AnchorY, float Y, float Width, float Height) {
        auto *SlotInPanel = Root->AddChildToCanvas(W);
        SlotInPanel->SetAnchors(FAnchors(AnchorX, AnchorY));
        SlotInPanel->SetAlignment({AnchorX, AnchorY});
        SlotInPanel->SetPosition({AnchorX == 1 ? -36. : 0., Y});
        SlotInPanel->SetSize({Width, Height});
    };
    auto Label = [&](int32 Size) {
        auto *T = WidgetTree->ConstructWidget<UTextBlock>();
        T->SetJustification(ETextJustify::Center);
        T->SetAutoWrapText(true);
        T->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Size));
        T->SetColorAndOpacity(FSlateColor(FLinearColor(1, .94f, .8f)));
        T->SetShadowOffset({1.6, 2.2});
        T->SetShadowColorAndOpacity(FLinearColor::Black);
        return T;
    };
    const FLinearColor Amber(1,.62f,.23f), Muted(.59f,.75f,.76f), Paper(1,.97f,.90f);
    auto Stack = [&](TObjectPtr<UWidget>& Container, float X, float Y, float Offset, float Width) {
        auto* Box = WidgetTree->ConstructWidget<USizeBox>();
        Container = Box;
        auto* SlotInPanel = Root->AddChildToCanvas(Box);
        SlotInPanel->SetAnchors(FAnchors(X,Y));
        SlotInPanel->SetAlignment({X,Y});
        SlotInPanel->SetPosition({X==1 ? -30. : 0.,Offset});
        SlotInPanel->SetAutoSize(true);
        Box->SetWidthOverride(Width);
        auto* Back = WidgetTree->ConstructWidget<UBorder>();
        Back->SetBrushColor({.007f,.019f,.026f,.91f});
        Back->SetPadding({25,13,25,13});
        Box->SetContent(Back);
        auto* Lines = WidgetTree->ConstructWidget<UVerticalBox>();
        Back->SetContent(Lines);
        return Lines;
    };
    auto Row = [&](UVerticalBox* Lines, int Size, FLinearColor Ink, float Width, ETextJustify::Type Align) {
        auto* Line = Label(Size);
        Line->SetJustification(Align);
        Line->SetColorAndOpacity(FSlateColor(Ink));
        Line->SetWrapTextAt(Width-50);
        Line->SetShadowOffset({.5,1});
        Lines->AddChildToVerticalBox(Line)->SetPadding({0,4});
        Line->SetVisibility(ESlateVisibility::Collapsed);
        return Line;
    };
    auto* Tracker = Stack(TrackingPanel,1,0,25,490);
    Clock = Row(Tracker,15,Amber,490,ETextJustify::Right);
    Objective = Row(Tracker,18,Paper,490,ETextJustify::Right);
    Shortcuts = Row(Tracker,14,Muted,490,ETextJustify::Right);
    auto* Prompt = Stack(FocusPanel,.5,1,-130,610);
    Nearby = Row(Prompt,19,Paper,610,ETextJustify::Center);
    auto* Conversation = Stack(Dialogue,.5,1,-37,1370);
    Dialogue->SetVisibility(ESlateVisibility::Collapsed);
    Speaker = Row(Conversation,17,Amber,1370,ETextJustify::Left);
    Caption = Row(Conversation,24,Paper,1370,ETextJustify::Left);
    Context = Row(Conversation,17,Muted,1370,ETextJustify::Left);
    Suggestion = Row(Conversation,19,Amber,1370,ETextJustify::Left);
    Controls = Row(Conversation,15,Muted,1370,ETextJustify::Left);
    Panel = Label(23);
    Add(Panel, .5, .5, 0, 1050, 700);
    Editor = WidgetTree->ConstructWidget<UEditableTextBox>();
    Editor->SetHintText(FText::FromString(TEXT("По-русски…   Enter 发送")));
    FEditableTextBoxStyle Style = Editor->GetWidgetStyle();
    Style.TextStyle.SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 23));
    Editor->SetWidgetStyle(Style);
    Editor->SetRevertTextOnEscape(true);
    Editor->SetSelectAllTextWhenFocused(false);
    Conversation->AddChildToVerticalBox(Editor)->SetPadding({0,10,0,6});
    Editor->SetVisibility(ESlateVisibility::Collapsed);
    Editor->OnTextCommitted.AddDynamic(this, &URusScreen::OnSubmit);
}
static void SetLine(UTextBlock* Line, const FString& Text)
{
    if (Line->GetText().ToString()!=Text)
        Line->SetText(FText::FromString(Text));
    Line->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}
void URusScreen::OnSubmit(const FText &Value, ETextCommit::Type How)
{
    if (auto *Mode = GetWorld()->GetAuthGameMode<ARusGameMode>())
    {
        if (How == ETextCommit::OnEnter)
            Mode->Submit(Value.ToString());
        else
            Mode->HideEditor();
    }
}
static FString LocationName(const TSharedPtr<FJsonObject> &State, const TSharedPtr<FJsonObject> &City)
{
    if (City->GetBoolField(TEXT("carrying")))
        return TEXT("把纸箱交到店内收银台");
    if (City->GetBoolField(TEXT("collecting")))
        return TEXT("去拱门东边搬纸箱");
    if (State->GetStringField(TEXT("cargo")) == TEXT("referred"))
        return TEXT("找季穆尔核对地址");
    if (City->GetStringField(TEXT("photo")) == TEXT("booked"))
        return TEXT("在咖啡馆舞台前拍照");
    if (City->GetStringField(TEXT("photo")) == TEXT("taken"))
        return TEXT("把照片交给索尼娅");
    if (!State->GetBoolField(TEXT("key")))
        return TEXT("穿过拱门左转，在食品店找列娜拿钥匙");
    if (!City->GetBoolField(TEXT("dropped")))
        return TEXT("进八号楼，开门放下行李");
    return State->GetIntegerField(TEXT("day")) == 1 ? TEXT("去卧室休息，或继续逛逛")
                                                    : TEXT("看看手机消息，向朋友打听工作");
}
void ARusGameMode::Present()
{
    int32 Minutes = State->GetIntegerField(TEXT("minute"));
    const bool Walking = !Partner && !Menu;
    const bool Notice = Elapsed < MessageUntil;
    auto Visible = [](bool Show) { return Show ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed; };
    Screen->TrackingPanel->SetVisibility(Visible(Walking||Notice));
    SetLine(Screen->Clock, Walking ? FString::Printf(
        TEXT("СВЕТЛОГРАД   /   第 %d 天   %02d:%02d   %d руб."),
        State->GetIntegerField(TEXT("day")),Minutes/60,Minutes%60,State->GetIntegerField(TEXT("money"))) : FString());
    SetLine(Screen->Objective, Notice ? Status.Replace(TEXT("₽"),TEXT("руб.")) : Walking ? LocationName(State, City) : FString());
    SetLine(Screen->Shortcuts, Walking ? TEXT("Tab 手机      M 地图      F 留言      Esc 暂停") : TEXT(""));
    Screen->FocusPanel->SetVisibility(Visible(Walking && !Prompt.IsEmpty()));
    SetLine(Screen->Nearby, Prompt.Replace(TEXT("₽"),TEXT("руб.")));
    Screen->Dialogue->SetVisibility(Visible(Partner && !Menu));
    if (Partner && !Menu)
    {
        const TCHAR *Names[] = {TEXT("A2"),TEXT("B1"),TEXT("B2"),TEXT("C1")};
        const TCHAR* Activity = IsRecording ? TEXT("正在听俄语，松开 V 发送")
            : Waiting && !SpeechStart ? TEXT("正在回应…    V 打断")
            : Writing ? TEXT("Enter 发送    Esc 取消") : TEXT("按住 V 说话    Enter 打字");
        SetLine(Screen->Speaker,FString::Printf(TEXT("%s     /     %s      ·      %s"),
            UTF8_TO_TCHAR(RusStreet::Cast[Partner].name),Names[Level],Activity));
        SetLine(Screen->Caption,Reply.Replace(TEXT("₽"),TEXT("руб.")));
        FString Context = ShowTranslation ? Translation : Heard.IsEmpty() ? FString()
            : TEXT("Вы   ·   ") + Heard + TEXT("    Y 重新编辑");
        SetLine(Screen->Context,Context.Replace(TEXT("₽"),TEXT("руб.")));
        FString Example;
        if (!Writing)
        {
            if (ShowHints && Cards.IsValidIndex(Choice))
            {
                auto Card = Cards[Choice]->AsObject();
                Example = FString::Printf(TEXT("↑ ↓   %d / %d    "), Choice+1,Cards.Num()) + Card->GetStringField(Level ? TEXT("cue") : TEXT("ru")) +
                        TEXT("    ·    ") + Card->GetStringField(TEXT("zh")) + TEXT("    空格编辑");
            }
        }
        SetLine(Screen->Suggestion,Example.Replace(TEXT("₽"),TEXT("руб.")));
        SetLine(Screen->Controls,Writing ? TEXT("") :
            TEXT("L 语言水平       H 提示       T 译文       R 重听       G 调速       B 收藏       Esc 离开"));
    }
    FString Sheet;
    if (Menu == 3)
    {
        Sheet = TEXT("俄区生活    /    СВЕТЛОГРАД\n\nWASD 行走    Shift 快走    鼠标 视角    E 互动\n\nTab 手机    M "
                     "地图    F 房东留言    F1 测试连接\n\n") +
                Costs;
        if (AllowImport)
            Sheet += TEXT("\n\nI 导入旧存档");
        Sheet += TEXT("\n\nEsc 返回    Q 保存并退出");
    }
    else if (Menu == 2)
        Sheet = TEXT("СВЕТЛОГРАД     ·     Басманная      /     M 返回");
    else if (Menu == 1)
    {
        const TCHAR *Pages[] = {TEXT("消息"), TEXT("关系"), TEXT("任务"), TEXT("背包"),
                                TEXT("银行"), TEXT("兼职"), TEXT("词本")};
        Sheet = FString::Printf(TEXT("←    %s    →      /      Tab 返回\n\n"), Pages[PhonePage]);
        if (PhonePage == 0)
        {
            Sheet += TEXT("Виктор   ·   Ключи у Лены в магазине. Вход со двора.\n");
            for (auto &Invitation : City->GetArrayField(TEXT("invitations")))
                Sheet += Invitation->AsString() + TEXT("\n");
        }
        else if (PhonePage == 1)
        {
            for (int I = 1; I <= 3; I++)
            {
                const TSharedPtr<FJsonObject> *Bond;
                Sheet += FString(UTF8_TO_TCHAR(RusStreet::Cast[I].name));
                if (City->GetObjectField(TEXT("bonds"))
                        ->TryGetObjectField(UTF8_TO_TCHAR(RusStreet::Cast[I].id), Bond))
                {
                    Sheet += FString::Printf(
                        TEXT("    信任 %d    好感 %d    尊重 %d\n"), (*Bond)->GetIntegerField(TEXT("trust")),
                        (*Bond)->GetIntegerField(TEXT("affection")), (*Bond)->GetIntegerField(TEXT("respect")));
                    const auto &Facts = (*Bond)->GetArrayField(TEXT("facts"));
                    if (Facts.Num())
                        Sheet += Facts.Last()->AsString() + TEXT("\n");
                }
                else
                    Sheet += TEXT("    尚未认识\n");
            }
        }
        else if (PhonePage == 2 || PhonePage == 4)
        {
            if (PhonePage == 4)
                Sheet += FString::Printf(TEXT("Баланс    %d ₽\n"), State->GetIntegerField(TEXT("money")));
            auto &Rows = State->GetArrayField(TEXT("journal"));
            for (int I = Rows.Num() - 1, Count = 0; I >= 0 && Count < 9; I--)
            {
                auto Row = Rows[I]->AsObject()->GetStringField(TEXT("text"));
                if (PhonePage == 2 || Row.Contains(TEXT("₽")))
                {
                    Sheet += Row + TEXT("\n");
                    Count++;
                }
            }
        }
        else if (PhonePage == 3)
        {
            for (auto &Item : City->GetObjectField(TEXT("inventory"))->Values)
                Sheet += Item.Key + FString::Printf(TEXT("    × %.0f\n"), Item.Value->AsNumber());
            for (auto &Item : State->GetArrayField(TEXT("collections")))
                Sheet += Item->AsString() + TEXT("\n");
        }
        else if (PhonePage == 5)
        {
            Sheet += TEXT("Лена    ·    Подмена в магазине\nТимур    ·    Курьер\nСоня    ·    Фотограф на "
                          "концерте\n\n«У вас есть для меня работа?»");
        }
        else
        {
            auto &Words = City->GetArrayField(TEXT("words"));
            for (int I = Words.Num() - 1; I >= FMath::Max(Words.Num() - 6, 0); I--)
            {
                auto Row = Words[I]->AsObject();
                Sheet += Row->GetStringField(TEXT("ru")) + TEXT("\n") + Row->GetStringField(TEXT("zh")) + TEXT("\n");
            }
            if (Words.IsEmpty())
                Sheet += TEXT("按 B 收藏刚刚听到的话。");
        }
    }
    Sheet.ReplaceInline(TEXT("₽"), TEXT("руб."));
    SetLine(Screen->Panel, Sheet);
    if (auto *Map = Cast<ARusMap>(PC->GetHUD()))
    {
        Map->Page = Menu;
        Map->Conversing = Partner != 0;
        Map->Marks = Goals;
    }
}

void ARusMap::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GetOwningPawn())
        return;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    if (Page == 3 || Page == 1)
    {
        DrawRect({.008f, .021f, .03f, .93f}, W * .15f, H * .12f, W * .7f, H * .76f);
        return;
    }
    if (Conversing && !Page)
        return;
    const bool Big = Page == 2;
    const float Size = H * (Big ? .78f : .22f), X = Big ? (W - Size) * .5f : 25, Y = Big ? H * .18f : H - Size - 25;
    FVector PlayerAt = GetOwningPawn()->GetActorLocation() * .01;
    const FVector Center = Big ? FVector(0, 0, 0) : PlayerAt;
    const float Scale = Size / (Big ? 400.f : 112.f);
    auto Plot = [&](double A, double B) {
        return FVector2D(X + Size * .5 + (A - Center.X) * Scale, Y + Size * .5 + (B - Center.Y) * Scale);
    };
    auto Rect = [&](double A, double B, double U, double V, FLinearColor Color) {
        auto P = Plot(A, B), Q = Plot(A + U, B + V);
        double Left = FMath::Max(double(X), P.X), Top = FMath::Max(double(Y), P.Y);
        if (Left >= X + Size || Top >= Y + Size || Q.X <= Left || Q.Y <= Top)
            return;
        DrawRect(Color, Left, Top, FMath::Min(double(X + Size), Q.X) - Left, FMath::Min(double(Y + Size), Q.Y) - Top);
    };
    DrawRect({.02f,.03f,.04f,.96f}, X-4, Y-4, Size+8, Size+8);
    DrawRect({.035f, .071f, .073f, .94f}, X, Y, Size, Size);
    FLinearColor Stone(.34f, .41f, .42f), Gold(1, .55f, .16f);
    Rect(-36, -200, 18, 400, {.12f, .16f, .17f});
    for(float Rail : {-29.f,-25.f}) Rect(Rail,-200,.6f,400,Stone);
    for(float Stop : {12.f,130.f}) Rect(-17,Stop-1,3,3,{.19f,.65f,1});
    Rect(-62,-15,11,30,Stone);
    Rect(-51,-4,3,8,{.8f,.13f,.06f});
    Rect(-5, -26, 10, 23, Stone);
    Rect(-5, 3, 10, 23, Stone);
    Rect(8, -27, 18, 13, {.1f,.41f,.34f});
    Rect(13, 15, 17, 14, {.51f,.23f,.15f});
    Rect(39, -12, 18, 18, Stone);
    for (const auto &P : Marks)
        if (!P.Equals(Marks[0])){
            Rect(P.X * .01 - 1.8, P.Y * .01 - 1.8, 3.6, 3.6, {.012f,.023f,.03f});
            Rect(P.X * .01 - 1.2, P.Y * .01 - 1.2, 2.4, 2.4, Gold);
        }
    auto PlayerMarker = Plot(PlayerAt.X, PlayerAt.Y);
    const auto Facing = GetOwningPlayerController()->GetControlRotation().Vector();
    DrawRect(FLinearColor::White, PlayerMarker.X - 3, PlayerMarker.Y - 3, 6, 6);
    DrawLine(PlayerMarker.X, PlayerMarker.Y, PlayerMarker.X + Facing.X * 13, PlayerMarker.Y + Facing.Y * 13,
             FLinearColor::White, 2);
    if (Big)
    {
        auto Label = [&](const TCHAR *Text, int A, int B) {
            auto P = Plot(A, B);
            DrawText(Text, FLinearColor::White, P.X, P.Y);
        };
        Label(TEXT("Метро"), -74, -10);
        Label(TEXT("Продукты"), 8, -40);
        Label(TEXT("Дом 8"), 60, -3);
        Label(TEXT("Кафе"), 13, 31);
        Label(TEXT("Парк"), -16, 132);
    }
}
