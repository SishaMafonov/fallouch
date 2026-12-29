#include "CaveCampaign.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"
#include "HAL/FileManager.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace
{
    constexpr int32 ShaftVersion = 3;

    FString SavePath(const FString& Slot)
    {
        return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Slot + TEXT(".sav"));
    }

    void RecordBody(const FCaveEncounter::FBody& Body, FShaftBodySave& Saved)
    {
        Saved.Position = Body.Position;
        Saved.Facing = Body.Facing;
        Saved.Health = Body.Health;
        // The serialized field remains readable in old real-time saves.
        Saved.Cooldown = 0.f;
        Saved.Attack = Body.Attack;
        Saved.Death = Body.Death;
    }

    bool ReadBody(const FShaftBodySave& Saved, FCaveEncounter::FBody& Body, bool bMiner)
    {
        if (Saved.Position.ContainsNaN() || Saved.Facing.ContainsNaN() ||
            FMath::Abs(Saved.Position.X) > 825.f || FMath::Abs(Saved.Position.Y) > 690.f ||
            !FMath::IsWithinInclusive(Saved.Health, bMiner ? 1 : 0,
                bMiner ? FCaveEncounter::HeroMaxHealth : FCaveEncounter::EnemyMaxHealth) ||
            !FMath::IsWithinInclusive(Saved.Cooldown, 0.f, bMiner ? FCaveEncounter::FireInterval : 1.45f) ||
            !FMath::IsWithinInclusive(Saved.Attack, 0.f, 1.f) ||
            !FMath::IsWithinInclusive(Saved.Death, 0.f, 1.f)) return false;
        Body.Position = Saved.Position;
        if (!Saved.Facing.IsNearlyZero()) Body.Facing = Saved.Facing.GetSafeNormal();
        Body.Health = Saved.Health;
        Body.Cooldown = 0.f;
        Body.Attack = Saved.Attack;
        Body.Death = Saved.Death;
        return true;
    }
}

void UShaftSave::Capture(const FCaveEncounter& Game)
{
    RetryBytes.Reset();
    if (!Game.bChapter || Game.Busy() || Game.Hero.Health <= 0 || Game.Enemies.Num() != 2)
    {
        Version = 0;
        return;
    }
    Version = ShaftVersion;
    Location = Game.Story.bHandoff ? TEXT("TallyHouse") : TEXT("ShaftNine");
    RecordBody(Game.Hero, Miner);
    RecordBody(Game.Enemies[0], WestCrawler);
    RecordBody(Game.Enemies[1], EastCrawler);
    bHostile = Game.Phase == FCaveEncounter::EPhase::Fighting;
    bSignal = Game.Story.bUnderstood;
    bShiftTags = Game.Story.bTags;
    Track = Game.Story.Track == ETrack::Cleared ? TEXT("Cleared") :
        Game.Story.Track == ETrack::Diverted ? TEXT("Diverted") : TEXT("Unsafe");
    Channel = Game.Story.Call == ECall::Private ? TEXT("Nell") :
        Game.Story.Call == ECall::Public ? TEXT("Market") : TEXT("None");
    Claims = Game.Story.Rewards;
    AP = Game.AP;
    Round = Game.Round;
    Magazine = Game.Magazine;
    Reserve = Game.Reserve;
    Dressings = Game.Dressings;
    RollSeed = Game.RollSeed;
    bGuard = Game.bGuard;
    bPackOpen = Game.bPackOpen;
    bAidUsed = Game.bAidUsed;
    bSnareUsed = Game.bSnareUsed;
    bWestSnared = Game.Enemies[0].bSnared;
    bEastSnared = Game.Enemies[1].bSnared;
    Background = Game.Profile.Background;
    Initial.Reset();
    Trained.Reset();
    for (int32 Rank : Game.Profile.Initial) Initial.Add(Rank);
    for (int32 Rank : Game.Profile.Trained) Trained.Add(Rank);
    bQuickReload = Game.Profile.bQuickReload;
    bCacheFound = Game.bCacheFound;
    PrivateSupport = Game.Story.PrivateSupport;
}

bool UShaftSave::Restore(FCaveEncounter& Game) const
{
    if (Version < 1 || Version > ShaftVersion || (Location != TEXT("ShaftNine") && Location != TEXT("TallyHouse")))
        return false;
    FCaveEncounter Loaded;
    Loaded.BeginChapter();
    if (!ReadBody(Miner, Loaded.Hero, true) ||
        !ReadBody(WestCrawler, Loaded.Enemies[0], false) ||
        !ReadBody(EastCrawler, Loaded.Enemies[1], false)) return false;

    auto& Story = Loaded.Story;
    Story.bHandoff = Location == TEXT("TallyHouse");
    Story.bUnderstood = bSignal;
    Story.bTags = bShiftTags;
    if (Track == TEXT("Cleared")) Story.Track = ETrack::Cleared;
    else if (Track == TEXT("Diverted")) Story.Track = ETrack::Diverted;
    else if (Track != TEXT("Unsafe")) return false;
    if (Channel == TEXT("Nell")) Story.Call = ECall::Private;
    else if (Channel == TEXT("Market")) Story.Call = ECall::Public;
    else if (!Channel.IsNone()) return false;

    const bool bSafe = Story.Track != ETrack::Unsafe;
    const bool bCalled = Story.Call != ECall::None;
    const bool bDead = WestCrawler.Health == 0 && EastCrawler.Health == 0;
    if (bDead != (Story.Track == ETrack::Cleared) || (bSafe && bHostile) ||
        (bCalled && (!bSignal || !bSafe)) || (Story.bHandoff && (!bCalled || !Loaded.InReach(EProp::Exit))))
        return false;
    if (bSignal) Story.Rewards.Add(TEXT("Signal"));
    if (bShiftTags) Story.Rewards.Add(TEXT("Tags"));
    if (bSafe) Story.Rewards.Add(TEXT("Track"));
    if (bCalled) Story.Rewards.Add(TEXT("Call"));
    if (Story.bHandoff) Story.Rewards.Add(TEXT("Handoff"));
    if (Claims.Num() != Story.Rewards.Num()) return false;
    for (const FName& Claim : Claims)
        if (!Story.Rewards.Contains(Claim)) return false;

    // Schemas 1 and 2 start balanced with all earned credit unspent. Never
    // replay a chest or a call based on the miner's current skill levels.
    if (Version >= 3)
    {
        FCrewProfile& Profile = Loaded.Profile;
        if (Initial.Num() != 3 || Trained.Num() != 3) return false;
        Profile.Background = Background;
        for (int32 Skill = 0; Skill < 3; ++Skill)
        {
            Profile.Initial[Skill] = Initial[Skill];
            Profile.Trained[Skill] = Trained[Skill];
        }
        Profile.bQuickReload = bQuickReload;
        if (!Profile.IsValid(Story.Rewards.Num())
            || (bCacheFound && (!bShiftTags || Profile.Rank(1) < 2))
            || !FMath::IsWithinInclusive(PrivateSupport, 0, 3)
            || (PrivateSupport && Story.Call != ECall::Private)
            || (PrivateSupport == 1 && !bShiftTags)
            || (PrivateSupport >= 2 && Profile.Rank(2) < PrivateSupport)) return false;
        Loaded.bCacheFound = bCacheFound;
        Story.PrivateSupport = PrivateSupport;
    }

    using Phase = FCaveEncounter::EPhase;
    Loaded.Phase = Story.bHandoff ? Phase::Won : bSafe ? Phase::Cleared :
        bHostile ? Phase::Fighting : Phase::Ready;
    if (Version == 1)
    {
        // Keep the old fight's positions and wounds. BeginChapter supplies
        // a fresh kit, a full player turn and no expended skills.
        Loaded.Round = bHostile ? 1 : 0;
        Loaded.Hero.Attack = 0.f;
        for (auto& Enemy : Loaded.Enemies) Enemy.Attack = 0.f;
    }
    else
    {
        // These effects can only be active after paying their costs this
        // turn. Inventory access outside combat is free.
        const int32 Committed = (bGuard ? Tactics::Defend : 0)
            + (bHostile && bPackOpen ? Tactics::Pack : 0)
            + (bWestSnared || bEastSnared ? Loaded.SnareCost() : 0);
        if (!FMath::IsWithinInclusive(AP, 0, Tactics::MaxAP)
            || (bHostile ? Round <= 0 || Round == MAX_int32 : Round != 0 || AP != Tactics::MaxAP)
            || !FMath::IsWithinInclusive(Magazine, 0, Tactics::Clip)
            || !FMath::IsWithinInclusive(Reserve, 0, Loaded.Reserve)
            || !FMath::IsWithinInclusive(Dressings, 0, Loaded.bCacheFound ? 2 : 1)
            || AP > Tactics::MaxAP - Committed || (Story.bHandoff && bPackOpen)
            || (bWestSnared && !WestCrawler.Health) || (bEastSnared && !EastCrawler.Health)
            || (bWestSnared && bEastSnared)
            || ((bWestSnared || bEastSnared) && (!bHostile || !bSnareUsed))) return false;
        Loaded.AP = AP;
        Loaded.Round = Round;
        Loaded.Magazine = Magazine;
        Loaded.Reserve = Reserve;
        Loaded.Dressings = Dressings;
        Loaded.RollSeed = RollSeed;
        Loaded.bGuard = bGuard;
        Loaded.bPackOpen = bPackOpen;
        Loaded.bAidUsed = bAidUsed;
        Loaded.bSnareUsed = bSnareUsed;
        Loaded.Enemies[0].bSnared = bWestSnared;
        Loaded.Enemies[1].bSnared = bEastSnared;
    }
    Loaded.Actor = 0;
    if (Loaded.IsTactical()) Loaded.AlignCrawlers();
    Loaded.CancelWalk();
    Game = MoveTemp(Loaded);
    return true;
}

void UCaveCampaign::Begin(FCaveEncounter& Game)
{
    Game.BeginChapter();
    RetryPoint = Game;
}

FString UCaveCampaign::SlotName(bool bManual) const
{
    const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("FallouchPreview"));
    return FString(bTest ? TEXT("FallouchTest_") : TEXT("SixBelow_")) +
        (bManual ? TEXT("Manual") : TEXT("Checkpoint"));
}

bool UCaveCampaign::HasManual() const
{
    return FPaths::FileExists(SavePath(SlotName(true)));
}

bool UCaveCampaign::Write(const FCaveEncounter& Game, bool bManual, FString& Message)
{
    if (!SaveSlot(Game, SlotName(bManual), Message, bManual ? &RetryPoint : nullptr)) return false;
    if (!bManual && !Game.Story.bHandoff && Game.Phase != FCaveEncounter::EPhase::Fighting)
    {
        RetryPoint = Game;
        RetryPoint.CancelWalk();
    }
    return true;
}

bool UCaveCampaign::Read(FCaveEncounter& Game, bool bManual, FString& Message)
{
    return LoadSlot(Game, SlotName(bManual), Message, &RetryPoint);
}

bool UCaveCampaign::SaveSlot(const FCaveEncounter& Game, const FString& Slot, FString& Message,
    const FCaveEncounter* SafePoint)
{
    if (!Game.bChapter || Game.Hero.Health <= 0 || Game.Busy())
    {
        Message = Game.bRetreating ? TEXT("Wait for the siding gate to close.") :
            Game.Busy() ? TEXT("Wait until your next decision to save.") : TEXT("Cannot save here.");
        return false;
    }
    UShaftSave* Save = NewObject<UShaftSave>();
    Save->Capture(Game);
    TArray<uint8> Bytes;
    FCaveEncounter Check;
    Message = TEXT("Save failed. Check the save folder.");
    if (SafePoint && Game.Phase == FCaveEncounter::EPhase::Fighting)
    {
        // Keep this run's safe retry even when another run overwrites the auto slot.
        if (SafePoint->IsTactical() || SafePoint->Story.bHandoff) return false;
        UShaftSave* Retry = NewObject<UShaftSave>();
        Retry->Capture(*SafePoint);
        if (!Retry->Restore(Check) || !UGameplayStatics::SaveGameToMemory(Retry, Save->RetryBytes)) return false;
    }
    if (!Save->Restore(Check) || !UGameplayStatics::SaveGameToMemory(Save, Bytes)) return false;
    // Check integrity before Unreal parses reflected property names or collection sizes.
    const uint32 Crc = FCrc::MemCrc32(Bytes.GetData(), Bytes.Num());
    Bytes.Append(reinterpret_cast<const uint8*>(&Crc), sizeof(Crc));
    const FString Path = SavePath(Slot), Temp = Path + TEXT(".tmp");
    IFileManager& Files = IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(Path), true);
    if (!FFileHelper::SaveArrayToFile(Bytes, *Temp)) return false;
#if PLATFORM_WINDOWS
    // UE4's generic replace deletes the destination before attempting its rename.
    if (!::MoveFileExW(*FPaths::ConvertRelativePathToFull(Temp), *FPaths::ConvertRelativePathToFull(Path),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return false;
#else
    if (!Files.Move(*Path, *Temp, true)) return false;
#endif
    Message = TEXT("Shift saved.");
    return true;
}

bool UCaveCampaign::LoadSlot(FCaveEncounter& Game, const FString& Slot, FString& Message,
    FCaveEncounter* SafePoint)
{
    const FString Path = SavePath(Slot);
    const int64 Size = IFileManager::Get().FileSize(*Path);
    Message = Size < 0 ? TEXT("No save in this slot.") : TEXT("Damaged or unsupported save. Current shift unchanged.");
    TArray<uint8> Bytes;
    if (Size < 32 || Size > 65536 || !FFileHelper::LoadFileToArray(Bytes, *Path) || Bytes.Num() != Size)
        return false;
    uint32 Expected;
    const int32 Count = Bytes.Num() - sizeof(Expected);
    FMemory::Memcpy(&Expected, Bytes.GetData() + Count, sizeof(Expected));
    if (Expected != FCrc::MemCrc32(Bytes.GetData(), Count)) return false;
    Bytes.SetNum(Count, false);
    const UShaftSave* Save = Cast<UShaftSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    FCaveEncounter Loaded;
    if (!Save || !Save->Restore(Loaded)) return false;
    FCaveEncounter Retry;
    Retry.BeginChapter();
    if (Save->RetryBytes.Num() > 0)
    {
        const UShaftSave* Safe = Cast<UShaftSave>(UGameplayStatics::LoadGameFromMemory(Save->RetryBytes));
        if (!Safe || !Safe->Restore(Retry) || Retry.Story.bHandoff ||
            Retry.Phase == FCaveEncounter::EPhase::Fighting) return false;
    }
    else if (!Loaded.Story.bHandoff && Loaded.Phase != FCaveEncounter::EPhase::Fighting)
    {
        Retry = Loaded;
    }
    else
    {
        // A save without an embedded checkpoint retries from creation, before
        // the first reward, supply pickup or purchase.
        Retry.Profile.Background = Loaded.Profile.Background;
        for (int32 Skill = 0; Skill < 3; ++Skill)
            Retry.Profile.Initial[Skill] = Loaded.Profile.Initial[Skill];
    }
    Game = MoveTemp(Loaded);
    if (SafePoint) *SafePoint = MoveTemp(Retry);
    Message = TEXT("Shift restored.");
    return true;
}
