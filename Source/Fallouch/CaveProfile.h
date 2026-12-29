#pragma once

#include "CoreMinimal.h"

// Keep the initial allocation separate so a save cannot disguise training as free ranks.
struct FCrewProfile
{
    int32 Background = 0;
    // Rigging, Fieldcraft, Persuasion. Background 0 preserves the old balanced start.
    int32 Initial[3] = {1, 1, 1};
    int32 Trained[3] = {0, 0, 0};
    bool bQuickReload = false;

    int32 PointsLeft() const;
    int32 Rank(int32 Skill) const;
    int32 Credits(int32 Earned) const;
    bool IsValid(int32 Earned) const;
    FString Name() const;
    bool Preset(int32 Number);
    bool Adjust(int32 Skill, int32 Delta);
    // Skill 3 buys the quick reload technique. Earned counts distinct objective rewards.
    bool Train(int32 Skill, int32 Earned);

private:
    int32 Spent() const;
};
