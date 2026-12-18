#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace AkademDistrict
{
enum class ELeg : uint8
{
    AB, BC, CD, DA, BD, Spur
};

// World centimetres, X north, Y east. The two loops share AB and DA.
struct FRoadSegment
{
    FVector2D Start;
    FVector2D End;
    int32 Lanes;
    ELeg Leg;
    const TCHAR* Street;
};

TConstArrayView<FRoadSegment> Roads();
void Build(UWorld* World);
}
