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
    bool Arrived() const { return !Points.IsEmpty() && Metres <= 12.; }
};

TConstArrayView<FStop> Stops();
FRoute FindRoute(FVector2D Here, int32 Destination);
}
