#include "AkademGameMode.h"
#include "AkademDistrict.h"
#include "AkademNavigation.h"
#include "AkademVehicle.h"
#include "AkademHome.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void AAkademHUD::DrawHUD()
{
    auto* PC=Cast<AAkademPlayerController>(GetOwningPlayerController());
    if (!Canvas || !PC || !PC->GetPawn()) return;
    const float Scale=FMath::Min(Canvas->SizeX / 1600.f, Canvas->SizeY / 900.f);
    const float W=Canvas->SizeX/Scale,H=Canvas->SizeY/Scale;
    const FLinearColor White(.96f,.98f,.95f), Gold(1,.63f,.19f), Green(.29f,.9f,.69f), Muted(.68f,.77f,.79f);
    const FLinearColor Back(.006f,.018f,.023f,.85f);
    auto Rect=[&](double X,double Y,double A,double B,FLinearColor C)
    { DrawRect(C,X*Scale,Y*Scale,A*Scale,B*Scale); };
    auto Label=[&](FString S,double X,double Y,float Size,FLinearColor Color,bool Center=false,float MaxWidth=0)
    {
        float A,B;
        auto* Type=GEngine->GetMediumFont();
        GetTextSize(S,A,B,Type,Size*Scale);
        if (MaxWidth>0 && A>MaxWidth*Scale)
        {
            Size*=MaxWidth*Scale/A;
            GetTextSize(S,A,B,Type,Size*Scale);
        }
        DrawText(S,Color,X*Scale-(Center ? A*.5f : 0),Y*Scale,Type,Size*Scale);
    };
    if (PC->Hero && !PC->Hero->HasAvatar())
    {
        Rect(0,0,W,H,FLinearColor(.006f,.018f,.023f,1));
        Label(TEXT("无法加载本机主角"),W/2,H/2-85,2.0f,Gold,true);
        Label(TEXT("请检查 Hero_v05.akhead 和角色资源是否完整。存档未改动。"),W/2,H/2,1.3f,White,true,W-80);
        Label(TEXT("Esc    退出游戏"),W/2,H/2+74,1.2f,Green,true);
        return;
    }
    if (!PC->Home || !PC->Vehicle) return;
    FVector P=PC->GetPawn()->GetActorLocation();
    const auto Car=PC->Vehicle->GetActorLocation();
    const auto House=PC->Home->GetActorLocation();
    const double D=FVector::Dist2D(House,P)*.01;
    auto Stroke=[&](FVector2D A,FVector2D B,FLinearColor C,float Width)
    {
        DrawLine(A.X*Scale,A.Y*Scale,B.X*Scale,B.Y*Scale,C,Width*Scale);
    };
    auto Arrow=[&](FVector2D At,FVector2D Facing,FLinearColor Color)
    {
        const FVector2D Side(-Facing.Y,Facing.X);
        const auto Tip=At+Facing*9, Tail=At-Facing*6;
        for (double Sign : {-1.,1.})
            Stroke(Tail+Side*(Sign*7),Tip,Color,3.5f);
        Stroke(At-Facing*3,Tip,Color,3.5f);
    };
    const auto Stops=AkademNavigation::Stops();
    const bool Lab=PC->Home->Lab;
    const bool Loop=AkademNavigation::IsLoop(PC->Destination);
    const int32 PinIndex=Loop ? AkademNavigation::Villa : PC->Destination;
    const auto* Target=!Lab && Stops.IsValidIndex(PinIndex) ? &Stops[PinIndex] : nullptr;
    const auto Route=AkademNavigation::Guidance(FVector2D(Car),PC->Destination,PC->RouteStage);
    const TCHAR* TripName=Loop ? (PC->Destination==AkademNavigation::ShortLoop ? TEXT("首圈 · 回别墅") : TEXT("长圈 · 回别墅"))
        : (Target ? Target->Name : TEXT(""));
    FString Remaining;
    if (Target)
    {
        if (Route.Points.IsEmpty()) Remaining=TEXT("道路未连通");
        else if (Route.Arrived() && !Loop) Remaining=TEXT("已到达");
        else if (Route.Metres>=1000) Remaining=FString::Printf(TEXT("%.2f km"),Route.Metres*.001);
        else Remaining=FString::Printf(TEXT("%.0f m"),Route.Metres);
    }
    if (PC->MapOpen)
    {
        const FLinearColor Ink(.006f,.019f,.024f), Panel(.014f,.037f,.044f), Line(.10f,.18f,.20f);
        Rect(0,0,W,H,{.003f,.01f,.013f,.94f});
        Label(TEXT("АКАДЕМГОРОДОК"),62,46,2.1f,White);
        Label(Lab ? TEXT("驾驶试验场") : TEXT("新西伯利亚科学城"),64,93,1.45f,Green);
        Label(TEXT("W A S D    移动 / 驾驶      鼠标    环视"),64,580,1.13f,Muted);
        Label(TEXT("Shift    跑步       空格    跳跃 / 手刹"),64,610,1.13f,Muted);
        Label(TEXT("E    开关门       F    上下车       I    点火"),64,640,1.13f,Muted);
        Label(TEXT("S + R    停稳换挡       L    车灯"),64,670,1.13f,Muted);
        Label(TEXT("F5    停稳后保存       下车自动保存"),64,700,1.13f,Muted);
        Label(TEXT("Home    带车回到别墅"),64,730,1.13f,Muted);
        Label(TEXT("M / Esc    返回       Q    退出游戏"),64,H-117,1.29f,Gold);
        if (Lab)
        {
            Label(TEXT("道路导航在科学城内开放"),64,198,1.27f,White);
            return;
        }
        Label(TEXT("按数字键选地点或环线"),64,138,1.26f,White);
        Label(TEXT("0    取消导航"),342,140,1.1f,Muted);
        for (int32 I=0; I<=AkademNavigation::LongLoop; ++I)
        {
            const double Y=176+I*44;
            const bool Selected=I==PC->Destination;
            Rect(62,Y,392,41,Selected ? FLinearColor(.085f,.067f,.03f) : Panel);
            Rect(76,Y+5,31,31,Selected ? Gold : Line);
            Label(FString::FromInt(I+1),91.5,Y+8,1.29f,Selected ? Ink : White,true);
            const bool Short=I==AkademNavigation::ShortLoop;
            const TCHAR* Name=Stops.IsValidIndex(I) ? Stops[I].Name : Short ? TEXT("首圈    3.28 km") : TEXT("长圈    5.70 km");
            const TCHAR* Detail=Stops.IsValidIndex(I) ? Stops[I].Street : Short ? TEXT("经大学大街回别墅") : TEXT("经皮罗戈夫街回别墅");
            Label(Name,126,Y+1,1.1f,Selected ? Gold : White,false,208);
            Label(Detail,126,Y+21,.93f,Muted,false,208);
            if (Selected)
                Label(Remaining,391,Y+8,1.24f,Gold,true,105);
        }
        Label(TEXT("© OpenStreetMap contributors    ODbL 1.0    www.openstreetmap.org/copyright"),64,H-47,1.f,Muted);

        // North-up viewport fitted to every open road, with clear margins
        // for the west and east labels. The minimap below remains heading-up.
        const double Left=500, Top=46, Edge=W-52, Bottom=H-79;
        Rect(Left,Top,Edge-Left,Bottom-Top,Panel);
        const auto Roads=AkademDistrict::Roads();
        FBox2D Bounds(ForceInit);
        for (const auto& R : Roads)
        {
            Bounds+=R.Start;
            Bounds+=R.End;
        }
        const FVector2D Extent=Bounds.GetSize();
        const double Zoom=FMath::Min((Edge-Left-430)/Extent.Y,(Bottom-Top-138)/Extent.X);
        const FVector2D Center((Left+Edge)*.5,(Top+Bottom)*.5);
        auto Project=[&](FVector2D XY)
        {
            const auto Offset=XY-Bounds.GetCenter();
            return Center+FVector2D(Offset.Y,-Offset.X)*Zoom;
        };
        for (const auto& R : Roads)
            Stroke(Project(R.Start),Project(R.End),Muted,R.Lanes==4 ? 5.f : 3.f);
        Stroke(Project(FVector2D(House)),Project(FVector2D(PC->Home->Point(4400,0))),Muted,3.f);
        auto Pin=[&](FVector2D XY)
        {
            const auto V=Project(XY);
            return FVector2D(FMath::Clamp(V.X,Left+14,Edge-14),FMath::Clamp(V.Y,Top+14,Bottom-14));
        };
        for (int32 I=1; I<Route.Points.Num(); ++I)
            Stroke(Pin(Route.Points[I-1]),Pin(Route.Points[I]),Gold,6.f);

        if (Loop)
        {
            // Place directional chevrons at regular distances, irrespective
            // of how densely the source centreline was sampled.
            double Until=30000.;
            for (int32 I=1; I<Route.Points.Num(); ++I)
            {
                const auto A=Route.Points[I-1], B=Route.Points[I];
                const double Length=(B-A).Size();
                while (Until<=Length)
                {
                    Arrow(Pin(A+(B-A)*(Until/Length)),(Project(B)-Project(A)).GetSafeNormal(),Ink);
                    Until+=60000.;
                }
                Until-=Length;
            }
        }
        for (int32 I=0; I<Stops.Num(); ++I)
        {
            const auto Dot=Project(Stops[I].Position);
            const bool West=I!=2 && I!=4;
            const double X=West ? Project(Bounds.Min).X-190 : Project(Bounds.Max).X+22;
            const double Y=Dot.Y+(I==3 ? -25 : I==4 ? 18 : 0);
            const auto Color=I==PinIndex ? Gold : White;
            Stroke(Dot,{West ? X+168 : X,Y},Color,1.3f);
            Rect(Dot.X-7,Dot.Y-7,14,14,Ink);
            Rect(Dot.X-5,Dot.Y-5,10,10,Color);
            Rect(X,Y-18,168,36,Ink);
            Rect(X,Y-18,32,36,Color);
            Label(FString::FromInt(I+1),X+16,Y-12,1.28f,Ink,true);
            Label(Stops[I].Name,X+43,Y-11,1.18f,Color,false,119);
        }
        const auto AutoPin=Pin(FVector2D(Car)), HeroPin=Pin(FVector2D(P));
        Rect(AutoPin.X-11,AutoPin.Y-11,22,22,White);
        Rect(AutoPin.X-8,AutoPin.Y-8,16,16,Ink);
        const double Yaw=PC->Driving() ? PC->Vehicle->GetActorRotation().Yaw : PC->GetControlRotation().Yaw;
        Arrow(HeroPin,FVector2D(0,-1).GetRotated(Yaw),Green);

        Label(Loop ? FString::Printf(TEXT("%s    /    剩余 %s"),TripName,*Remaining) :
            FString(TEXT("8   首圈   3.28 km     /     9   长圈   5.70 km")),Left+25,Top+21,1.15f,Loop ? Gold : White);
        Label(TEXT("北"),Edge-43,Top+16,1.08f,White,true);
        Arrow({Edge-43,Top+54},{0,-1},White);
        Arrow({Left+37,Bottom-30},{0,-1},Green);
        Label(TEXT("当前位置"),Left+57,Bottom-41,1.07f,Green);
        Rect(Left+162,Bottom-36,12,12,White);
        Label(TEXT("G 63"),Left+187,Bottom-41,1.07f,White);
        if (Target)
        {
            Rect(Left+262,Bottom-32,28,4,Gold);
            Label(TEXT("驾车路线"),Left+302,Bottom-41,1.07f,Gold);
        }
        const double Bar=50000*Zoom;
        Rect(Edge-30-Bar,Bottom-26,Bar,2,Muted);
        Label(TEXT("500 m"),Edge-30-Bar*.5,Bottom-51,1.04f,Muted,true);
        Label(Loop ? TEXT("从林间车道入口起算    ·    剩余距离含接入路线和回家车道") : TEXT("从 G 63 当前位置出发    ·    按双向道路计算最短路线，仅供游戏内使用"),Edge-456,H-47,1.f,Muted,false,456);
        return;
    }
    Rect(32,32,324,78,Back);
    Rect(32,32,4,78,Green);
    Label(TEXT("АКАДЕМГОРОДОК"),53,43,1.28f,White);
    FString Location=TEXT("林间别墅   /   Морской проспект");
    if (PC->Home->Lab) Location=TEXT("驾驶试验场");
    else if (D>=30)
    {
        const auto* Street=AkademNavigation::StreetAt(FVector2D(P));
        Location=Street ? FString(Street) : FString::Printf(TEXT("距家 %.0f m"),D);
    }
    Label(Location,53,77,1.f,Green,false,291);
    Rect(W-245,32,213,45,Back);
    Label(TEXT("M   地图     Esc   暂停"),W-225,43,1.08f,Muted);
    if (!PC->Driving() && Target)
    {
        Rect(W-344,83,312,42,Back);
        Label(FString::Printf(TEXT("驾车   %s    %s"),TripName,*Remaining),W-327,92,1.07f,Gold,false,278);
    }
    if (PC->Driving())
    {
        if (!PC->Home->Lab)
        {
            // Heading-up, with more road visible ahead than behind the car.
            const FVector2D Origin(163,H-91);
            const FVector2D Forward=FVector2D(1,0).GetRotated(PC->Vehicle->GetActorRotation().Yaw);
            const FVector2D Right(-Forward.Y,Forward.X);
            auto Local=[&](FVector2D XY)
            {
                const auto Delta=XY-FVector2D(Car);
                return FVector2D(Delta | Right,-(Delta | Forward))*.009;
            };
            Rect(32,H-218,262,186,Back);
            // Clip along each axis so even long road segments crossing both
            // edges of the radar draw correctly without spilling into the HUD.
            auto RoadLine=[&](FVector2D A,FVector2D B,FLinearColor Color,float Width)
            {
                A=Local(A);
                const FVector2D Delta=Local(B)-A;
                double From=0,To=1;
                auto Clip=[&](double Start,double Step,double Lo,double Hi)
                {
                    if (FMath::Abs(Step)<.0001) return Start>=Lo && Start<=Hi;
                    const double U=(Lo-Start)/Step,V=(Hi-Start)/Step;
                    From=FMath::Max(From,FMath::Min(U,V));
                    To=FMath::Min(To,FMath::Max(U,V));
                    return From<=To;
                };
                if (Clip(A.X,Delta.X,-122,122) && Clip(A.Y,Delta.Y,-118,50))
                    Stroke(Origin+A+Delta*From,Origin+A+Delta*To,Color,Width);
            };
            for (const auto& R : AkademDistrict::Roads())
                RoadLine(R.Start,R.End,Muted,R.Lanes==4 ? 8.f : 5.f);
            RoadLine(FVector2D(House),FVector2D(PC->Home->Point(4400,0)),Gold,3.f);
            if (Target)
            {
                double LookAhead=3500.;
                for (int32 I=1; I<Route.Points.Num(); ++I)
                {
                    const auto A=Route.Points[I-1], B=Route.Points[I];
                    RoadLine(A,B,Gold,4.f);
                    const double Length=(B-A).Size();
                    if (LookAhead>0 && LookAhead<=Length)
                    {
                        const auto Heading=(Local(B)-Local(A)).GetSafeNormal();
                        Arrow(Origin+Local(A+(B-A)*(LookAhead/Length)),Heading,Gold);
                    }
                    LookAhead-=Length;
                }
                const auto Stop=Local(Target->Position);
                if (FMath::Abs(Stop.X)<112 && Stop.Y>=-108 && Stop.Y<40)
                {
                    Rect(Origin.X+Stop.X-7,Origin.Y+Stop.Y-7,14,14,Gold);
                    Rect(Origin.X+Stop.X-4,Origin.Y+Stop.Y-4,8,8,Back);
                }
                Rect(32,H-288,262,39,Back);
                Label(TripName,45,H-281,1.15f,White,false,141);
                Label(Remaining,239,H-281,1.15f,Gold,true,95);
                if (!Route.Points.IsEmpty() && (!Route.Arrived() || Loop))
                {
                    const auto Turn=AkademNavigation::NextTurn(Route,Forward);
                    const bool Near=Turn.Side && Turn.Metres<50;
                    const FLinearColor Accent=Near ? Gold : Green;
                    Rect(32,H-342,262,53,Back);
                    Rect(32,H-342,4,53,Accent);
                    const FVector2D Base(64,H-303);
                    if (Turn.Side==2)
                    {
                        Stroke(Base,Base+FVector2D(0,-23),Accent,4);
                        Stroke(Base+FVector2D(0,-23),Base+FVector2D(-15,-23),Accent,4);
                        Arrow(Base+FVector2D(-15,-10),{0,1},Accent);
                    }
                    else if (Turn.Side)
                    {
                        Stroke(Base,Base+FVector2D(0,-19),Accent,4);
                        Arrow(Base+FVector2D(Turn.Side*10,-19),{double(Turn.Side),0},Accent);
                    }
                    else Arrow(Base-FVector2D(0,12),{0,-1},Accent);
                    FString Guide=Turn.Text;
                    if (Turn.Side && Turn.Metres>=8)
                        Guide=FString::Printf(TEXT("%.0f m 后%s"),Turn.Metres,Turn.Text);
                    else if (!Turn.Side && Loop && Route.Metres<55) Guide=TEXT("驶入别墅车库");
                    Label(Guide,95,H-(Turn.Street ? 340 : 331),1.28f,Accent,false,187);
                    if (Turn.Street) Label(Turn.Street,95,H-313,.98f,White,false,188);
                }
            }
            const FVector2D HomeVector=Local(FVector2D(House));
            // Keep distant houses pinned to the frame along their true bearing.
            const double Extent=FMath::Max(FMath::Abs(HomeVector.X)/112.,
                FMath::Abs(HomeVector.Y)/(HomeVector.Y<0 ? 108. : 40.));
            const FVector2D Pin=Origin+HomeVector/FMath::Max(1.,Extent);
            if (D>14 && !Target)
            {
                Rect(Pin.X-7,Pin.Y-4,14,11,Gold);
                Stroke(Pin+FVector2D(-9,-3),Pin+FVector2D(0,-11),Gold,3);
                Stroke(Pin+FVector2D(9,-3),Pin+FVector2D(0,-11),Gold,3);
                Rect(Pin.X-2,Pin.Y,4,7,Back);
            }
            Rect(Origin.X-11,Origin.Y-12,22,24,Back);
            Arrow(Origin,{0,-1},Green);
            static const TCHAR* Bearings[]={TEXT("北"),TEXT("东北"),TEXT("东"),TEXT("东南"),
                TEXT("南"),TEXT("西南"),TEXT("西"),TEXT("西北")};
            const int32 Octant=FMath::RoundToInt(PC->Vehicle->GetActorRotation().Yaw/45.) & 7;
            Rect(32,H-248,262,30,Back);
            Label(FString::Printf(TEXT("车头朝%s"),Bearings[Octant]),45,H-243,.95f,White);
            Label(Target ? TEXT("驾车导航") : D<=14 ? TEXT("已到家") : TEXT("别墅方向"),198,H-243,.95f,Gold);
        }
        Rect(W-310,H-153,278,121,Back);
        Label(FString::Printf(TEXT("%03d"),FMath::RoundToInt(FMath::Abs(PC->Vehicle->SpeedKmh()))),
            W-291,H-151,3.2f,White);
        Label(TEXT("km/h"),W-163,H-116,1.06f,Muted);
        Label(!PC->EngineOn ? TEXT("P") : PC->Reverse ? TEXT("R") : TEXT("D"),W-87,H-144,2.45f,Gold);
        Label(PC->EngineOn?TEXT("S + R   换挡      L   车灯"):TEXT("I   点火      F   下车"),W-287,H-73,1.05f,Green);
    }
    else if (!Lab)
    {
        const auto L=PC->Home->GetActorTransform().InverseTransformPosition(P);
        const double ToCar=FVector::Dist2D(Car,P)*.01;
        if (FVector::Dist2D(Car,House)<350 && FMath::Abs(L.X)<450 && L.Y>-1660 && L.Y<-350)
        {
            // Follow the same landings and doorway as the walking route in Tour.
            const bool Upstairs=L.Z>320;
            const bool AtStairs=FMath::Abs(L.Y+1092)<(L.X>270 ? 48. : 82.) &&
                L.X>-347 && !(Upstairs && L.X<-320);
            FVector Waypoint;
            const TCHAR* Guide;
            if (Upstairs && !AtStairs)
            {
                Waypoint=PC->Home->Point(345,L.X<321 ? L.Y : -1092);
                Guide=TEXT("沿窗边走到楼梯口");
            }
            else if (AtStairs)
            {
                Waypoint=PC->Home->Point(-377,-1092);
                Guide=TEXT("沿木楼梯下楼");
            }
            else
            {
                Waypoint=L.X<-315 && L.Y<-952 ? PC->Home->Point(-375,-931)
                    : PC->Home->Point(0,L.Y<-855 ? -826 : -340);
                Guide=TEXT("从两幅画中间的门进车库");
            }
            const auto Dir=FVector2D(Waypoint-P).GetSafeNormal().GetRotated(-PC->GetControlRotation().Yaw);
            Rect(32,118,324,43,Back);
            Arrow({56,139},{Dir.Y,-Dir.X},Green);
            Label(Guide,80,128,1.06f,White);
        }
        else if (ToCar>=4.)
        {
            // A camera-relative bearing, not a path through buildings or fences.
            const auto Dir=FVector2D(Car-P).GetSafeNormal().GetRotated(-PC->GetControlRotation().Yaw);
            Rect(32,118,324,43,Back);
            Arrow({56,139},{Dir.Y,-Dir.X},Green);
            Label(FString::Printf(TEXT("G 63    直线距离 %.0f m"),ToCar),80,128,1.06f,White);
        }
    }
    const FString& Cue=PC->Notice.IsEmpty()? PC->Hint : PC->Notice;
    if(!Cue.IsEmpty())
    {
        Rect(W*.5-225,H-108,450,57,Back);
        Label(Cue,W*.5,H-95,1.22f,PC->Notice.IsEmpty()?White:Gold,true,426);
    }
}
