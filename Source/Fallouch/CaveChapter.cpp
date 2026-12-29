#include "CaveChapter.h"
#include "CaveEncounter.h"

FVector ShaftNine::Anchor(EProp Prop)
{
    switch (Prop)
    {
    case EProp::Rail:   return FVector(-145, 310, 36);
    case EProp::Chest:  return FVector(-622, 458, 50);
    case EProp::Switch: return FVector(266, 395, 76);
    case EProp::Radio:  return FVector(-345, 570, 80);
    case EProp::Exit:   return FVector(260, -650, 115);
    default:            return FVector::ZeroVector;
    }
}

FString ShaftNine::Label(EProp Prop)
{
    switch (Prop)
    {
    case EProp::Rail:   return TEXT("Signal rail");
    case EProp::Chest:  return TEXT("Pay chest");
    case EProp::Switch: return TEXT("Siding switch");
    case EProp::Radio:  return TEXT("Shift radio");
    case EProp::Exit:   return TEXT("Tunnel IX");
    default:            return FString();
    }
}

EProp FCampaignState::NextProp() const
{
    if (bHandoff) return EProp::None;
    if (!bUnderstood) return EProp::Rail;
    if (Track == ETrack::Unsafe) return EProp::Switch;
    return Call == ECall::None ? EProp::Radio : EProp::Exit;
}

FString FCampaignState::Objective() const
{
    switch (NextProp())
    {
    case EProp::Rail:   return TEXT("Find out who's signaling.");
    case EProp::Switch: return TEXT("Divert or defeat the crawlers.");
    case EProp::Radio:  return TEXT("Choose a radio channel.");
    case EProp::Exit:   return TEXT("Leave through the IX tunnel.");
    default:            return TEXT("Reached the tally house.");
    }
}

FString FCampaignState::Reply() const
{
    switch (Call)
    {
    case ECall::Public:  return TEXT("Orrin: Clearing the stalls. I have six hands headed for the dock.");
    case ECall::Private:
        if (PrivateSupport == 3) return TEXT("Nell: I erased the shift. I'll send the hands quietly.");
        if (PrivateSupport == 2) return TEXT("Nell: I believe you. I'll send the hands quietly.");
        if (PrivateSupport == 1) return TEXT("Nell: Six tags? I'll send the hands quietly.");
        return TEXT("Nell: My workshop is yours. The market knows nothing.");
    default:             return FString();
    }
}

void FCaveEncounter::BeginChapter()
{
    Reset();
    bChapter = true;
    Exit = FVector2D(ShaftNine::Anchor(EProp::Exit));
}

void FCaveEncounter::Notify(const FString& Text, float Duration)
{
    Notice = Text;
    NoticeTime = Duration;
}

bool FCaveEncounter::InReach(EProp Prop) const
{
    if (Prop == EProp::None) return false;
    // At spawn the miner can tap the exposed end of the rail without a step.
    const float Distance = Prop == EProp::Rail ? 165.f : (Prop == EProp::Exit ? 110.f : 120.f);
    return FVector2D::DistSquared(Hero.Position, FVector2D(ShaftNine::Anchor(Prop))) <= FMath::Square(Distance+.01f);
}

void FCaveEncounter::CancelWalk()
{
    // A paid route is already committed and must run to its quoted endpoint.
    if (IsTactical() && bWalking) return;
    bWalking = false;
    Destination = Hero.Position;
    Pending = EProp::None;
}

void FCaveEncounter::Interact(EProp Prop)
{
    if (!bChapter || IsOver() || bRadioOpen || bPackOpen || Busy() || Prop == EProp::None) return;
    const FOrderInfo Plan = QuoteUse(Prop);
    CancelWalk();
    if (!Plan.bValid)
    {
        Notify(Plan.Text);
        return;
    }
    if (IsTactical())
    {
        AP -= Plan.Cost;
        if (Plan.Path.Num()) CommitRoute(Plan,Prop);
        else ApplyProp(Prop);
        return;
    }
    if (!InReach(Prop))
    {
        if (WalkTo(FVector2D(ShaftNine::Anchor(Prop)))) Pending = Prop;
        return;
    }

    ApplyProp(Prop);
}

void FCaveEncounter::ApplyProp(EProp Prop)
{
    const FVector2D ToProp = FVector2D(ShaftNine::Anchor(Prop)) - Hero.Position;
    if (!ToProp.IsNearlyZero()) Hero.Facing = ToProp.GetSafeNormal();
    Hero.Stride = 0.f;
    switch (Prop)
    {
    case EProp::Rail:
        ++SignalTaps;
        Story.bUnderstood = true;
        Story.Rewards.Add(TEXT("Signal"));
        Notify(TEXT("Six miners answer your tap. The shift board says nobody is below."), 6.f);
        break;
    case EProp::Chest:
        Story.bTags = true;
        Story.Rewards.Add(TEXT("Tags"));
        if (CanFindCache())
        {
            bCacheFound = true;
            ++Dressings;
            Notify(TEXT("Six dated shift tags. Fieldcraft found a dressing under the tray."), 6.f);
        }
        else Notify(TEXT("Six brass tags, all stamped today. Someone erased this shift."), 6.f);
        break;
    case EProp::Switch:
        FinishFight();
        bRetreating = true;
        Phase = EPhase::Ready;
        Notify(TEXT("The empty cart rattles down the siding. The crawlers follow."));
        break;
    case EProp::Radio:
        bRadioOpen = true;
        break;
    case EProp::Exit:
        CheckExit();
        break;
    default:
        break;
    }
}

int32 FCaveEncounter::PrivateCallSupport() const
{
    const int32 Persuasion = Profile.Rank(2);
    return Persuasion >= 2 ? Persuasion : int32(Story.bTags);
}

void FCaveEncounter::Choose(ECall Channel)
{
    if (!bRadioOpen || !bChapter || IsOver()) return;
    bRadioOpen = false;
    if (Channel == ECall::None)
    {
        Notify(TEXT("Transmission canceled. The line is still open."));
        return;
    }
    if ((Channel != ECall::Public && Channel != ECall::Private)
        || Story.NextProp() != EProp::Radio || !InReach(EProp::Radio)) return;
    Story.Call = Channel;
    Story.PrivateSupport = Channel == ECall::Private ? PrivateCallSupport() : 0;
    Story.Rewards.Add(TEXT("Call"));
    Notify(Story.Reply(), 7.f);
}

void FCaveEncounter::SecureTrack(ETrack Outcome)
{
    FinishFight();
    Story.Track = Outcome;
    Story.Rewards.Add(TEXT("Track"));
    Phase = EPhase::Cleared;
    Notify(Outcome == ETrack::Diverted ? TEXT("Gate shut. The track is safe.")
        : TEXT("Both crawlers are down. The track is safe."));
}

void FCaveEncounter::CheckExit()
{
    if (bChapter)
    {
        if (Story.NextProp() != EProp::Exit)
        {
            Notify(TEXT("Exit sealed. ") + Story.Objective());
            return;
        }
        Story.bHandoff = true;
        Story.Rewards.Add(TEXT("Handoff"));
        Notify(Story.Reply());
    }
    Phase = EPhase::Won;
    CancelWalk();
    Hero.Stride = 0.f;
}
