#include "CaveProfile.h"

namespace
{
    constexpr int32 TrainingPrice = 2;
}

int32 FCrewProfile::PointsLeft() const
{
    int32 Left = 3;
    for (int32 Value : Initial)
    {
        if (Value < 0 || Value > 2) return INDEX_NONE;
        Left -= Value;
    }
    return Left;
}

int32 FCrewProfile::Rank(int32 Skill) const
{
    if (Skill < 0 || Skill >= 3 || Initial[Skill] < 0 || Initial[Skill] > 2 ||
        Trained[Skill] < 0 || Trained[Skill] > 3 - Initial[Skill]) return 0;
    return Initial[Skill] + Trained[Skill];
}

int32 FCrewProfile::Spent() const
{
    int32 Cost = bQuickReload ? TrainingPrice : 0;
    for (int32 Value : Trained)
    {
        // Check each serialized number before doing arithmetic on it.
        if (Value < 0 || Value > 3) return INDEX_NONE;
        Cost += TrainingPrice * Value;
    }
    return Cost;
}

int32 FCrewProfile::Credits(int32 Earned) const
{
    const int32 Cost = Spent();
    return Cost >= 0 && Earned >= Cost ? Earned - Cost : 0;
}

bool FCrewProfile::IsValid(int32 Earned) const
{
    if (Background < 0 || Background > 3 || PointsLeft() != 0) return false;
    for (int32 I = 0; I < 3; ++I)
    {
        if (Background == 0 && Initial[I] != 1) return false;
        if (Trained[I] > 3 - Initial[I]) return false;
    }
    const int32 Cost = Spent();
    return Cost >= 0 && Cost <= Earned;
}

FString FCrewProfile::Name() const
{
    switch (Background)
    {
    case 0: return TEXT("Balanced");
    case 1: return TEXT("Rigger");
    case 2: return TEXT("Scout");
    case 3: return TEXT("Steward");
    default: return TEXT("Unknown");
    }
}

bool FCrewProfile::Preset(int32 Number)
{
    if (Number < 1 || Number > 3 || Spent() != 0) return false;
    static constexpr int32 Ranks[][3] = { {2,1,0}, {0,2,1}, {1,0,2} };
    Background = Number;
    for (int32 I = 0; I < 3; ++I) Initial[I] = Ranks[Number-1][I];
    return true;
}

bool FCrewProfile::Adjust(int32 Skill, int32 Delta)
{
    if (Background < 1 || Background > 3 || Spent() != 0 || Skill < 0 || Skill >= 3 ||
        (Delta != -1 && Delta != 1)) return false;
    const int32 Left = PointsLeft();
    if (Left < 0 || (Delta > 0 && !Left)) return false;
    const int32 Value = Initial[Skill] + Delta;
    if (Value < 0 || Value > 2) return false;
    Initial[Skill] = Value;
    return true;
}

bool FCrewProfile::Train(int32 Skill, int32 Earned)
{
    if (Skill < 0 || Skill > 3 || !IsValid(Earned) || Credits(Earned) < TrainingPrice) return false;
    if (Skill == 3)
    {
        if (bQuickReload) return false;
        bQuickReload = true;
    }
    else
    {
        if (Rank(Skill) >= 3) return false;
        ++Trained[Skill];
    }
    return true;
}
