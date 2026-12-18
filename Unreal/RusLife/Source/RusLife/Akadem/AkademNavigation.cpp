#include "AkademNavigation.h"
#include "AkademDistrict.h"

namespace AkademNavigation
{
namespace
{
const FStop Destinations[] = {
    {TEXT("НГУ 新主楼"), TEXT("Пирогова, 1"), {74310, -54290}},
    {TEXT("学生宿舍 4 号楼"), TEXT("Пирогова, 8"), {112470, -54400}},
    {TEXT("科技园双塔"), TEXT("Николаева, 11 / 12"), {238560, 64660}},
    {TEXT("Эдем 商场"), TEXT("Кутателадзе, 4/4"), {262510, 29600}},
    {TEXT("林间别墅"), TEXT("Морской проспект"), {36477, 54913}},
    {TEXT("科学家之家"), TEXT("Морской проспект, 23"), {1602, 2095}},
    {TEXT("伊里奇街商业中心"), TEXT("Ильича, 6"), {39964, -30646}},
};
constexpr int32 StopCount = UE_ARRAY_COUNT(Destinations);
static_assert(ShortLoop == StopCount);
enum { JunctionA=StopCount, JunctionB, JunctionC, JunctionD, Driveway, TargetCount };

TConstArrayView<int32> Itinerary(int32 Selection)
{
    static const int32 Short[]={Driveway,JunctionA,JunctionB,JunctionD,Villa};
    static const int32 Long[]={Driveway,JunctionA,JunctionB,JunctionC,JunctionD,Villa};
    if (Selection==ShortLoop) return Short;
    if (Selection==LongLoop) return Long;
    return {};
}

struct FEdge
{
    int32 A, B;
    const TCHAR* Street;
};

struct FRouteTree
{
    TArray<double> Cost;
    TArray<int32> Next;
};

// The map is static. Run Dijkstra once from each stop, then only project
// the car onto its nearest segment and follow the cheaper end each frame.
struct FNetwork
{
    TArray<FVector2D> Points;
    TArray<FEdge> Edges;
    FVector2D Targets[TargetCount];
    FRouteTree Trees[TargetCount];

    int32 Project(FVector2D P, FVector2D& Nearest) const
    {
        double Best = TNumericLimits<double>::Max();
        int32 Index = INDEX_NONE;
        for (int32 I = 0; I < Edges.Num(); ++I)
        {
            const auto& Edge = Edges[I];
            const FVector2D A = Points[Edge.A], D = Points[Edge.B] - A;
            const double T = FMath::Clamp(((P - A) | D) / D.SizeSquared(), 0., 1.);
            const FVector2D Q = A + D * T;
            const double Dist = FVector2D::DistSquared(P, Q);
            if (Dist < Best)
            {
                Best = Dist;
                Index = I;
                Nearest = Q;
            }
        }
        return Index;
    }

    // Split the edge at the projection, so the driveway joins Морской
    // проспект in the middle of a segment without a detour via its ends.
    int32 Connect(FVector2D Stop, int32& Junction, const TCHAR* Street)
    {
        FVector2D Q;
        const int32 I = Project(Stop, Q);
        const FEdge Edge = Edges[I];
        int32 Join = Edge.A;
        if (Q.Equals(Points[Edge.B], .001))
            Join = Edge.B;
        else if (!Q.Equals(Points[Edge.A], .001))
        {
            Join = Points.AddUnique(Q);
            Edges[I].B = Join;
            Edges.Add(FEdge{Join, Edge.B, Edge.Street});
        }
        Junction=Join;
        if (Stop.Equals(Points[Join], .001))
            return Join;
        const int32 End = Points.AddUnique(Stop);
        Edges.Add(FEdge{Join, End, Street});
        return End;
    }

    FNetwork()
    {
        for (const auto& Road : AkademDistrict::Roads())
        {
            if (Road.Start != Road.End)
                Edges.Add(FEdge{Points.AddUnique(Road.Start), Points.AddUnique(Road.End), Road.Street});
        }
        if (Edges.IsEmpty())
            return;
        // The first point of each directed leg is a junction in the source
        // data. Split the driveway only once, on the actual road centreline.
        int32 Nodes[TargetCount];
        for (int32 I = 0; I < StopCount; ++I)
        {
            int32 Junction;
            Nodes[I]=Connect(Destinations[I].Position,Junction,I==Villa ? TEXT("林间车道") : TEXT("接入道路"));
            if (I==Villa) Nodes[Driveway]=Junction;
        }
        using AkademDistrict::ELeg;
        constexpr ELeg Outbound[]={ELeg::AB,ELeg::BC,ELeg::CD,ELeg::DA};
        for (int32 I=JunctionA; I<=JunctionD; ++I)
        {
            const auto* Segment=AkademDistrict::Roads().FindByPredicate([Leg=Outbound[I-JunctionA]](const auto& Road)
            {
                return Road.Leg==Leg;
            });
            Nodes[I]=Points.IndexOfByKey(Segment->Start);
        }
        for (int32 I=0; I<TargetCount; ++I) Targets[I]=Points[Nodes[I]];

        TArray<TArray<int32>> Adjacent;
        Adjacent.SetNum(Points.Num());
        for (const auto& Edge : Edges)
        {
            Adjacent[Edge.A].Add(Edge.B);
            Adjacent[Edge.B].Add(Edge.A);
        }
        struct FVisit
        {
            double Cost;
            int32 Node;
            bool operator<(const FVisit& Other) const { return Cost < Other.Cost; }
        };
        for (int32 I = 0; I < TargetCount; ++I)
        {
            auto& Tree = Trees[I];
            Tree.Cost.Init(TNumericLimits<double>::Max(), Points.Num());
            Tree.Next.Init(INDEX_NONE, Points.Num());
            Tree.Cost[Nodes[I]] = 0;
            TArray<FVisit> Queue;
            Queue.HeapPush(FVisit{0, Nodes[I]});
            while (!Queue.IsEmpty())
            {
                FVisit Current;
                Queue.HeapPop(Current, EAllowShrinking::No);
                if (Current.Cost > Tree.Cost[Current.Node])
                    continue;
                for (int32 N : Adjacent[Current.Node])
                {
                    const double Cost = Current.Cost + FVector2D::Distance(Points[N], Points[Current.Node]);
                    if (Cost < Tree.Cost[N])
                    {
                        Tree.Cost[N] = Cost;
                        Tree.Next[N] = Current.Node;
                        Queue.HeapPush(FVisit{Cost, N});
                    }
                }
            }
        }
    }
};

const FNetwork& Graph()
{
    static const FNetwork Network;
    return Network;
}

FRoute SegmentTo(FVector2D Here, int32 Destination)
{
    FRoute Route;
    const auto& Network=Graph();
    FVector2D Q;
    const int32 I = Network.Project(Here, Q);
    if (I == INDEX_NONE)
        return Route;
    const FEdge Edge = Network.Edges[I];
    const auto& Tree = Network.Trees[Destination];
    auto From = [&](int32 N) { return Tree.Cost[N] + FVector2D::Distance(Q, Network.Points[N]); };
    const int32 First = From(Edge.A) < From(Edge.B) ? Edge.A : Edge.B;
    if (Tree.Cost[First] == TNumericLimits<double>::Max())
        return Route;

    Route.JoinMetres = FVector2D::Distance(Here,Q)*.01;
    Route.Metres = Route.JoinMetres + From(First)*.01;
    Route.Points.Add(Here);
    if (!Here.Equals(Q, .001))
        Route.Points.Add(Q);
    for (int32 N = First; N != INDEX_NONE; N = Tree.Next[N])
        if (!Route.Points.Last().Equals(Network.Points[N], .001))
            Route.Points.Add(Network.Points[N]);
    return Route;
}
}

TConstArrayView<FStop> Stops()
{
    return Destinations;
}

FRoute FindRoute(FVector2D Here, int32 Destination)
{
    if (Destination<0 || Destination>=StopCount) return {};
    return SegmentTo(Here,Destination);
}

bool IsLoop(int32 Selection)
{
    return Selection==ShortLoop || Selection==LongLoop;
}

bool Advance(FVector2D Car, int32 Selection, int32& Stage)
{
    const auto Via=Itinerary(Selection);
    if (!Via.IsValidIndex(Stage)) return false;
    // A car may cut a corner by a lane width. Never accept the final garage
    // position until all preceding junctions have been visited in order.
    if (FVector2D::Distance(Car,Graph().Targets[Via[Stage]]) > (Via[Stage]==Villa ? 600. : 1050.))
        return false;
    ++Stage;
    return Stage==Via.Num();
}

FRoute Guidance(FVector2D Car, int32 Selection, int32 Stage)
{
    if (!IsLoop(Selection)) return FindRoute(Car,Selection);
    const auto Via=Itinerary(Selection);
    if (!Via.IsValidIndex(Stage)) return FindRoute(Car,Villa);
    FRoute Result=SegmentTo(Car,Via[Stage]);
    for (int32 I=Stage+1; I<Via.Num(); ++I)
    {
        if (Result.Points.IsEmpty()) return {};
        const FRoute Leg=SegmentTo(Result.Points.Last(),Via[I]);
        if (Leg.Points.IsEmpty()) return {};
        Result.Metres+=Leg.Metres;
        Result.Points.Append(Leg.Points.GetData()+1,Leg.Points.Num()-1);
    }
    return Result;
}

const TCHAR* StreetAt(FVector2D Here)
{
    FVector2D Q;
    const int32 I=Graph().Project(Here,Q);
    return I!=INDEX_NONE && FVector2D::Distance(Here,Q)<1400 ? Graph().Edges[I].Street : nullptr;
}

FInstruction NextTurn(const FRoute& Route, FVector2D Forward)
{
    const auto& P=Route.Points;
    if (Route.Arrived() || P.Num()<2) return {TEXT(""),0,0};
    if (Route.JoinMetres>14.) return {TEXT("驶回道路"),Route.JoinMetres,0};
    // Ignore the short lateral join from the car to the street centreline.
    // View the first few metres in the direction of travel even before the
    // projection has changed streets at an intersection.
    const int32 Start=Route.JoinMetres>.00002 ? 1 : 0;
    double Distance=Route.JoinMetres*100.;
    FVector2D Incoming=Forward;
    for (int32 I=Start; I+1<P.Num(); ++I)
    {
        const FVector2D D=P[I+1]-P[I];
        const double Length=D.Size();
        if (Length<.01) continue;
        if (I==Start && Length<300 && I+2<P.Num())
        {
            Distance+=Length;
            continue;
        }
        const auto Outgoing=D/Length;
        const double Dot=Incoming|Outgoing;
        if (Dot<.76 && Length>150)
        {
            const auto* Road=StreetAt((P[I]+P[I+1])*.5);
            if (Dot<-.80) return {TEXT("请掉头"),Distance*.01,2,Road};
            const bool Right=(Incoming^Outgoing)>0;
            return {Right ? TEXT("右转") : TEXT("左转"),Distance*.01,Right ? 1 : -1,Road};
        }
        if (Length>150) Incoming=Outgoing;
        Distance+=Length;
    }
    return {TEXT("沿路线行驶"),Route.Metres,0};
}
}
