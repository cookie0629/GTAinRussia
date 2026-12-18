#pragma once

#include "CoreMinimal.h"

namespace AkademNavigation
{
// Same centimetre coordinates as AkademDistrict::Roads(). Positions are
// roadside stops for the game, not survey points or public directions.
struct FStop
{
    const TCHAR* Name;
    const TCHAR* Street;
    FVector2D Position;
};

struct FRoute
{
    TArray<FVector2D> Points;
    double Metres = 0;
    double JoinMetres = 0; // Lateral offset from the first road
    bool Arrived() const { return !Points.IsEmpty() && Metres <= 12.; }
};

// Selections 0..6 are stops. The last two are ordered itineraries.
constexpr int32 ShortLoop = 7, LongLoop = 8, Villa = 4;
bool IsLoop(int32 Selection);
bool Advance(FVector2D Car, int32 Selection, int32& Stage);
FRoute Guidance(FVector2D Car, int32 Selection, int32 Stage);
const TCHAR* StreetAt(FVector2D Here);
struct FInstruction
{
    const TCHAR* Text;
    double Metres;
    int32 Side; // -1 left, 1 right, 2 reverse course, 0 straight
    const TCHAR* Street=nullptr;
};
FInstruction NextTurn(const FRoute& Route, FVector2D Forward);

TConstArrayView<FStop> Stops();
FRoute FindRoute(FVector2D Here, int32 Destination);
}
