#pragma once

#include "CoreMinimal.h"

namespace Tactics
{
    constexpr int32 MaxAP = 6;
    constexpr int32 Shot = 3;
    constexpr int32 Strike = 2;
    constexpr int32 Pack = 2;
    constexpr int32 Dressing = 2;
    constexpr int32 Reload = 2;
    constexpr int32 FirstAid = 3;
    constexpr int32 Snare = 3;
    constexpr int32 Defend = 2;
    constexpr int32 Use = 2;
    constexpr int32 Clip = 6;
    constexpr float Pace = 120.f;
    constexpr float Reach = 165.f;
    FVector2D HexOffset(FIntPoint Axial);
}

// Coordinates relative to the moving actor. Each parent is one paid step closer.
struct FHexCell
{
    FIntPoint Axial;
    FVector2D Center;
    int32 Steps;
    int32 Parent;
};

enum class EOrder : uint8
{
    Engage, Move, Shot, Strike, Pack, Dressing, Reload, FirstAid, Snare, Defend, EndTurn
};

struct FOrderInfo
{
    bool bValid = false;
    int32 Cost = 0;
    int32 Chance = 100;
    int32 Target = INDEX_NONE;
    float Distance = 0.f;
    FString Text;
    TArray<FVector2D> Path;
};
