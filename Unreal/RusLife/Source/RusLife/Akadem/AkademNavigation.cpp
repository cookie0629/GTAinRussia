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

struct FEdge
{
    int32 A, B;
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
    FRouteTree Trees[StopCount];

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
    int32 Connect(FVector2D Stop)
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
            Edges.Add(FEdge{Join, Edge.B});
        }
        if (Stop.Equals(Points[Join], .001))
            return Join;
        const int32 End = Points.AddUnique(Stop);
        Edges.Add(FEdge{Join, End});
        return End;
    }

    FNetwork()
    {
        for (const auto& Road : AkademDistrict::Roads())
        {
            if (Road.Start != Road.End)
                Edges.Add(FEdge{Points.AddUnique(Road.Start), Points.AddUnique(Road.End)});
        }
        if (Edges.IsEmpty())
            return;
        int32 Targets[StopCount];
        for (int32 I = 0; I < StopCount; ++I)
            Targets[I] = Connect(Destinations[I].Position);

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
        for (int32 I = 0; I < StopCount; ++I)
        {
            auto& Tree = Trees[I];
            Tree.Cost.Init(TNumericLimits<double>::Max(), Points.Num());
            Tree.Next.Init(INDEX_NONE, Points.Num());
            Tree.Cost[Targets[I]] = 0;
            TArray<FVisit> Queue;
            Queue.HeapPush(FVisit{0, Targets[I]});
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
}

TConstArrayView<FStop> Stops()
{
    return Destinations;
}

FRoute FindRoute(FVector2D Here, int32 Destination)
{
    FRoute Route;
    if (Destination < 0 || Destination >= StopCount)
        return Route;
    static const FNetwork Network;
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

    Route.Metres = (FVector2D::Distance(Here, Q) + From(First)) * .01;
    Route.Points.Add(Here);
    if (!Here.Equals(Q, .001))
        Route.Points.Add(Q);
    for (int32 N = First; N != INDEX_NONE; N = Tree.Next[N])
        if (!Route.Points.Last().Equals(Network.Points[N], .001))
            Route.Points.Add(Network.Points[N]);
    return Route;
}
}
