#pragma once

#include "CoreMinimal.h"

enum class EProp : uint8 { None, Rail, Chest, Switch, Radio, Exit };
enum class ETrack : uint8 { Unsafe, Cleared, Diverted };
enum class ECall : uint8 { None, Public, Private };

// Persist the facts once. The journal and ending derive their text from them.
struct FCampaignState
{
    bool bUnderstood = false;
    bool bTags = false;
    bool bHandoff = false;
    ETrack Track = ETrack::Unsafe;
    ECall Call = ECall::None;
    // At transmission only. Later training or evidence cannot change Nell's reply.
    int32 PrivateSupport = 0; // 1 tags, 2 testimony, 3 testimony and a confession.
    TSet<FName> Rewards;

    EProp NextProp() const;
    FString Objective() const;
    FString Reply() const;
};

namespace ShaftNine
{
    constexpr float DangerY = 25.f;
    inline FVector2D Siding() { return FVector2D(685, -420); }
    FVector Anchor(EProp Prop);
    FString Label(EProp Prop);
}
