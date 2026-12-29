#include "../CaveCampaign.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

namespace
{
    // Each test uses its own files, separate from the player's saves.
    struct FChapterTestSlot
    {
        const FString Name = TEXT("ChapterTest_") + FGuid::NewGuid().ToString();
        const FString Path = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), Name + TEXT(".sav"));

        ~FChapterTestSlot()
        {
            IFileManager::Get().Delete(*Path, false);
            IFileManager::Get().Delete(*(Path + TEXT(".tmp")), false);
        }
    };

    bool SameBody(const FCaveEncounter::FBody& A, const FCaveEncounter::FBody& B)
    {
        return A.Position.Equals(B.Position) && A.Facing.Equals(B.Facing) && A.Health == B.Health
            && A.bSnared == B.bSnared
            && FMath::IsNearlyEqual(A.Attack, B.Attack) && FMath::IsNearlyEqual(A.Cooldown, B.Cooldown)
            && FMath::IsNearlyEqual(A.Death, B.Death);
    }

    bool SameProgress(const FCaveEncounter& A, const FCaveEncounter& B)
    {
        const FCampaignState& X = A.Story;
        const FCampaignState& Y = B.Story;
        if (X.Rewards.Num() != Y.Rewards.Num()) return false;
        for (const FName Id : X.Rewards)
        {
            if (!Y.Rewards.Contains(Id)) return false;
        }
        for (int32 Skill = 0; Skill < 3; ++Skill)
        {
            if (A.Profile.Initial[Skill] != B.Profile.Initial[Skill]
                || A.Profile.Trained[Skill] != B.Profile.Trained[Skill]) return false;
        }
        return A.bChapter == B.bChapter && A.Phase == B.Phase && SameBody(A.Hero, B.Hero)
            && A.Profile.Background == B.Profile.Background && A.Profile.bQuickReload == B.Profile.bQuickReload
            && A.bCacheFound == B.bCacheFound && X.PrivateSupport == Y.PrivateSupport
            && A.AP == B.AP && A.Actor == B.Actor && A.Round == B.Round && A.RollSeed == B.RollSeed
            && A.Magazine == B.Magazine && A.Reserve == B.Reserve && A.Dressings == B.Dressings
            && A.bGuard == B.bGuard && A.bPackOpen == B.bPackOpen
            && A.bAidUsed == B.bAidUsed && A.bSnareUsed == B.bSnareUsed
            && A.Enemies.Num() == 2 && B.Enemies.Num() == 2
            && SameBody(A.Enemies[0], B.Enemies[0]) && SameBody(A.Enemies[1], B.Enemies[1])
            && X.bUnderstood == Y.bUnderstood && X.bTags == Y.bTags && X.bHandoff == Y.bHandoff
            && X.Track == Y.Track && X.Call == Y.Call && X.Reply() == Y.Reply() && X.NextProp() == Y.NextProp();
    }

    bool FightToExit(FCaveEncounter& Game)
    {
        if (!Game.Order(EOrder::Shot)) return false;
        for (int32 Turn = 0; Turn < 12 && Game.IsTactical(); ++Turn)
        {
            for (int32 Action = 0; Action < Tactics::MaxAP && Game.IsPlayerTurn(); ++Action)
            {
                if (Game.Quote(EOrder::Strike, 0).bValid) Game.Order(EOrder::Strike, 0);
                else if (Game.Quote(EOrder::Strike, 1).bValid) Game.Order(EOrder::Strike, 1);
                else if (Game.Quote(EOrder::Shot).bValid) Game.Order(EOrder::Shot);
                else break;
            }
            if (Game.IsPlayerTurn()) Game.Order(EOrder::EndTurn);
            Game.Step(8.f, FVector2D::ZeroVector, false);
        }
        return Game.Story.Track == ETrack::Cleared;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterPersistenceTest, "Fallouch.Chapter.Persistence",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FChapterPersistenceTest::RunTest(const FString& Parameters)
{
    FChapterTestSlot Slot;
    auto RoundTrip = [this, &Slot](FCaveEncounter& Game, const FString& Stage)
    {
        FString Message;
        FCaveEncounter Loaded;
        if (!UCaveCampaign::SaveSlot(Game, Slot.Name, Message) || !UCaveCampaign::LoadSlot(Loaded, Slot.Name, Message))
        {
            AddError(Stage + TEXT(" failed. ") + Message);
            return false;
        }
        TestTrue(Stage + TEXT(" retains bodies, supplies, facts and rewards"), SameProgress(Game, Loaded));
        TestTrue(Stage + TEXT(" starts with fresh input"), !Loaded.bRadioOpen && !Loaded.bWalking
            && Loaded.Pending == EProp::None);
        Game = MoveTemp(Loaded);
        return true;
    };

    FCaveEncounter Game;
    Game.BeginChapter();
    Game.Interact(EProp::Rail);
    Game.Interact(EProp::Chest);
    Game.Step(.2f, FVector2D::ZeroVector, false);
    if (!RoundTrip(Game, TEXT("Rail inspection during a pending walk"))) return false;
    Game.Interact(EProp::Rail);
    Game.Step(.5f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("No duplicate after inspecting again"), Game.Story.bUnderstood && !Game.Story.bTags
        && Game.Story.Rewards.Num() == 1 && Game.Phase == FCaveEncounter::EPhase::Ready);

    for (int32 Route = 0; Route < 8; ++Route)
    {
        const bool bFight = (Route & 1) != 0;
        const bool bTags = (Route & 2) != 0;
        const ECall Channel = (Route & 4) ? ECall::Private : ECall::Public;
        const FString History = FString::Printf(TEXT("History %d"), Route + 1);
        Game.BeginChapter();
        Game.Interact(EProp::Rail);
        if (bFight)
        {
            if (!TestTrue(History + TEXT(" completes tactical combat"), FightToExit(Game))) return false;
        }
        else
        {
            Game.Interact(EProp::Switch);
            Game.Step(6.f, FVector2D::ZeroVector, false);
        }
        if (bTags)
        {
            Game.Interact(EProp::Chest);
            Game.Step(4.f, FVector2D::ZeroVector, false);
        }
        Game.Interact(EProp::Radio);
        Game.Step(5.f, FVector2D::ZeroVector, false);
        TestTrue(History + TEXT(" reaches the radio"), Game.bRadioOpen && Game.Story.bTags == bTags
            && Game.Story.Track == (bFight ? ETrack::Cleared : ETrack::Diverted));
        if (!RoundTrip(Game, History + TEXT(" before confirmation"))) return false;
        Game.Interact(EProp::Radio);
        Game.Choose(Channel);
        Game.Interact(EProp::Exit);
        Game.Step(6.f, FVector2D::ZeroVector, false);
        TestTrue(History + TEXT(" reaches the tally house"), Game.Story.bHandoff && Game.Story.Call == Channel
            && !Game.Story.Reply().IsEmpty() && Game.Phase == FCaveEncounter::EPhase::Won);
        if (!RoundTrip(Game, History + TEXT(" after exit"))) return false;
        Game.Interact(EProp::Exit);
        Game.Choose(Channel == ECall::Public ? ECall::Private : ECall::Public);
        TestTrue(History + TEXT(" cannot grant a second handoff or change channels"),
            Game.Story.Call == Channel && Game.Story.Rewards.Num() == (bTags ? 5 : 4));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterTacticalSaveTest, "Fallouch.Chapter.TacticalSave",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FChapterTacticalSaveTest::RunTest(const FString& Parameters)
{
    FChapterTestSlot Slot;
    FString Message;
    FCaveEncounter Game;
    Game.BeginChapter();
    Game.Interact(EProp::Rail);
    const FCaveEncounter Safe = Game;
    auto Resume = [&](const TCHAR* Stage)
    {
        FCaveEncounter Loaded, Retry;
        if (!UCaveCampaign::SaveSlot(Game, Slot.Name, Message, &Safe)
            || !UCaveCampaign::LoadSlot(Loaded, Slot.Name, Message, &Retry))
        {
            AddError(FString(Stage) + TEXT(" failed. ") + Message);
            return false;
        }
        TestTrue(TEXT("A manual combat save carries its own safe signal checkpoint"), SameProgress(Safe, Retry));
        TestTrue(FString(Stage) + TEXT(" preserves the player's decision"), SameProgress(Game, Loaded)
            && Loaded.IsPlayerTurn() && !Loaded.Busy() && !Loaded.bWalking && Loaded.Pending == EProp::None);
        Game = MoveTemp(Loaded);
        return true;
    };

    TestTrue(TEXT("The opening shot consumes points and a rivet"),
        Game.Order(EOrder::Shot, 1) && Game.AP == Tactics::MaxAP - Tactics::Shot
        && Game.Magazine == Tactics::Clip - 1 && Game.RollSeed != Safe.RollSeed);
    FCaveEncounter Uninterrupted = Game;
    if (!Resume(TEXT("First shot"))) return false;
    TestTrue(TEXT("The next roll and its consequences survive loading"),
        Game.Order(EOrder::Shot, 1) && Uninterrupted.Order(EOrder::Shot, 1)
        && SameProgress(Game, Uninterrupted) && Game.AP == 0);
    if (!Resume(TEXT("Zero AP"))) return false;
    TestFalse(TEXT("Loading cannot buy an extra attack"), Game.Order(EOrder::Shot, 1));
    const FCaveEncounter BeforeAI = Game;
    TestTrue(TEXT("End turn starts enemy actions"), Game.Order(EOrder::EndTurn) && Game.Busy());
    TestFalse(TEXT("No save during enemy decisions"), UCaveCampaign::SaveSlot(Game, Slot.Name, Message));
    FCaveEncounter Previous;
    TestTrue(TEXT("The prior decision remains loadable"),
        UCaveCampaign::LoadSlot(Previous, Slot.Name, Message) && SameProgress(Previous, BeforeAI));
    Game.Step(8.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("The enemy phase finishes"), Game.IsPlayerTurn() && Game.Round == BeforeAI.Round + 1);
    TestTrue(TEXT("Reload spends reserve"), Game.Order(EOrder::Reload) && Game.Magazine == Tactics::Clip
        && Game.Reserve == Safe.Reserve - 2);
    if (!Resume(TEXT("Replenished magazine"))) return false;

    Game = Safe;
    TestTrue(TEXT("Paid motion starts"), Game.Order(EOrder::Engage)
        && Game.Order(EOrder::Move, INDEX_NONE, Game.Hero.Position + FVector2D(72, 0)) && Game.Busy());
    TestFalse(TEXT("No save mid-route"), UCaveCampaign::SaveSlot(Game, Slot.Name, Message));
    Game.Step(1.f, FVector2D::ZeroVector, false);
    const TArray<FHexCell> Board = Game.MovementGrid();
    if (!Resume(TEXT("Completed motion"))) return false;
    const TArray<FHexCell> Reloaded = Game.MovementGrid();
    bool bSameGrid = Board.Num() > 0 && Board.Num() == Reloaded.Num();
    for (int32 I=0; bSameGrid && I<Board.Num(); ++I)
    {
        bSameGrid = Board[I].Center.Equals(Reloaded[I].Center,.01f) && Board[I].Steps == Reloaded[I].Steps;
    }
    TestTrue(TEXT("Reloading after a step keeps every hex center, cost and remaining AP"),bSameGrid && Game.AP == 5);
    TestTrue(TEXT("Defense starts"), Game.Order(EOrder::Defend) && Game.bGuard);
    if (!Resume(TEXT("Active defense"))) return false;
    TestFalse(TEXT("Defense cannot stack after a load"), Game.Order(EOrder::Defend));

    Game = Safe;
    Game.Enemies[0].Position = Game.Hero.Position + FVector2D(0, -135);
    TestTrue(TEXT("The intended crawler is snared"), Game.Order(EOrder::Engage)
        && Game.Order(EOrder::Snare, 0) && Game.bSnareUsed && Game.Enemies[0].bSnared);
    if (!Resume(TEXT("Active snare"))) return false;
    TestFalse(TEXT("The same snare cannot be spent twice"), Game.Order(EOrder::Snare, 0));
    Game.Order(EOrder::EndTurn);
    Game.Step(8.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("A snare expires but stays spent"), !Game.Enemies[0].bSnared && Game.bSnareUsed);
    if (!Resume(TEXT("Spent snare"))) return false;
    TestFalse(TEXT("A fresh round cannot restore the spent snare"), Game.Order(EOrder::Snare, 0));

    Game = Safe;
    Game.Hero.Health = 30;
    TestTrue(TEXT("First aid can be applied"), Game.Order(EOrder::Engage)
        && Game.Order(EOrder::FirstAid) && Game.bAidUsed && Game.Hero.Health > 30);
    if (!Resume(TEXT("Spent first aid"))) return false;
    TestFalse(TEXT("Loading cannot restore first aid"), Game.Order(EOrder::FirstAid));

    Game = Safe;
    Game.Hero.Health = 30;
    TestTrue(TEXT("Pay once to access the pack"), Game.Order(EOrder::Engage)
        && Game.Order(EOrder::Pack) && Game.bPackOpen && Game.AP == Tactics::MaxAP - Tactics::Pack);
    if (!Resume(TEXT("Open pack"))) return false;
    TestTrue(TEXT("The dressing costs only its own action after loading"), Game.Order(EOrder::Dressing)
        && Game.Dressings == 0 && Game.AP == Tactics::MaxAP - Tactics::Pack - Tactics::Dressing);
    if (!Resume(TEXT("Used dressing"))) return false;
    TestFalse(TEXT("The consumed dressing stays gone"), Game.Order(EOrder::Dressing));
    Game.ClosePack();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterProfileSaveTest, "Fallouch.Chapter.ProfileSave",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FChapterProfileSaveTest::RunTest(const FString& Parameters)
{
    FChapterTestSlot Slot;
    FString Message;
    FCaveEncounter Scout, Loaded;
    Scout.BeginChapter();
    Scout.Profile.Preset(2);
    Scout.Interact(EProp::Rail);
    Scout.Interact(EProp::Switch);
    Scout.Step(6.f, FVector2D::ZeroVector, false);
    Scout.Profile.Train(2, Scout.Story.Rewards.Num());
    Scout.Interact(EProp::Chest);
    Scout.Step(4.f, FVector2D::ZeroVector, false);
    Scout.Interact(EProp::Radio);
    Scout.Step(5.f, FVector2D::ZeroVector, false);
    Scout.Choose(ECall::Private);
    if (!TestTrue(TEXT("The scout found a dressing, gave testimony and learned quick reload"),
        Scout.bCacheFound && Scout.Dressings == 2 && Scout.Story.PrivateSupport == 2
        && Scout.Profile.Train(3, Scout.Story.Rewards.Num()))) return false;
    if (!TestTrue(TEXT("The profile, both purchases, supplies and the radio response round-trip"),
        UCaveCampaign::SaveSlot(Scout, Slot.Name, Message) && UCaveCampaign::LoadSlot(Loaded, Slot.Name, Message)
        && SameProgress(Scout, Loaded) && Loaded.Profile.Credits(Loaded.Story.Rewards.Num()) == 0
        && Loaded.ReloadCost() == Tactics::Reload - 1)) return false;
    TestFalse(TEXT("Loading cannot reopen the cache"), Loaded.QuoteUse(EProp::Chest).bValid);

    UShaftSave* Save = NewObject<UShaftSave>();
    Save->Capture(Scout);
    TestEqual(TEXT("New saves use schema 3"), Save->Version, 3);
    Save->Version = 2;
    Save->Dressings = 0;
    Save->Magazine = 3;
    Save->bAidUsed = true;
    FCaveEncounter Legacy;
    if (!TestTrue(TEXT("Schema 2 keeps supplies, claims and channel without granting retrospective bonuses"),
        Save->Restore(Legacy) && Legacy.Dressings == 0 && Legacy.Magazine == 3 && Legacy.bAidUsed
        && Legacy.Story.bTags && Legacy.Story.Call == ECall::Private && Legacy.Story.PrivateSupport == 0
        && !Legacy.bCacheFound && Legacy.Profile.Background == 0 && Legacy.Profile.Rank(0) == 1
        && Legacy.Profile.Rank(1) == 1 && Legacy.Profile.Rank(2) == 1 && !Legacy.Profile.bQuickReload
        && Legacy.Profile.Credits(Legacy.Story.Rewards.Num()) == 4)) return false;
    Legacy.Profile.Train(2, Legacy.Story.Rewards.Num());
    Save->Capture(Legacy);
    TestTrue(TEXT("Training later cannot rewrite an old call"),
        Save->Restore(Loaded) && Loaded.Profile.Rank(2) == 2 && SameProgress(Legacy, Loaded));

    FCaveEncounter Rigger, Retry;
    Rigger.BeginChapter();
    Rigger.Profile.Preset(1);
    Rigger.Profile.Adjust(1, -1);
    Rigger.Profile.Adjust(2, 1);
    const FCaveEncounter Start = Rigger;
    Rigger.Interact(EProp::Rail);
    Rigger.Interact(EProp::Chest);
    Rigger.Step(4.f, FVector2D::ZeroVector, false);
    Rigger.Profile.Train(0, Rigger.Story.Rewards.Num());
    Rigger.Enemies[0].Position = Rigger.Hero.Position + FVector2D(0, -135);
    if (!TestTrue(TEXT("Rigging 3 spends two AP to snare"),
        Rigger.Order(EOrder::Engage) && Rigger.Order(EOrder::Snare, 0) && Rigger.AP == Tactics::MaxAP - 2))
        return false;
    for (bool bEmbedStart : {true, false})
    {
        TestTrue(TEXT("The trained snare resumes and retry restores the edited starting ranks without purchases"),
            UCaveCampaign::SaveSlot(Rigger, Slot.Name, Message, bEmbedStart ? &Start : nullptr)
            && UCaveCampaign::LoadSlot(Loaded, Slot.Name, Message, &Retry)
            && SameProgress(Loaded, Rigger) && SameProgress(Retry, Start));
    }

    const FCaveEncounter Before = Loaded;
    auto Reject = [&](const TCHAR* Reason)
    {
        TestFalse(Reason, Save->Restore(Loaded));
        TestTrue(TEXT("A rejected profile leaves the live game untouched"), SameProgress(Loaded, Before));
        Save->Capture(Scout);
    };
    Save->Capture(Rigger);
    ++Save->AP;
    Reject(TEXT("A discounted snare still costs two points"));
    Save->Background = 4;
    Reject(TEXT("Unknown background"));
    Save->Initial.Pop();
    Reject(TEXT("Missing starting rank"));
    ++Save->Initial[0];
    Reject(TEXT("Extra starting point"));
    Save->Trained[0] = MAX_int32;
    Reject(TEXT("Invalid training rank"));
    Save->Trained[0] = 1;
    Reject(TEXT("Spending more than four credits"));
    Save->Initial[0] = Save->Initial[1] = 1;
    Reject(TEXT("Cache without Fieldcraft 2"));
    Save->bShiftTags = false;
    Save->Claims.Remove(TEXT("Tags"));
    Save->bQuickReload = false;
    Reject(TEXT("Cache without tags"));
    Save->bCacheFound = false;
    Reject(TEXT("Two dressings without the cache"));
    Save->Dressings = 3;
    Reject(TEXT("Three dressings with the cache"));
    Save->Channel = TEXT("Market");
    Reject(TEXT("Private reply on the public channel"));
    Save->PrivateSupport = 3;
    Reject(TEXT("Confession without Persuasion 3"));
    Save->PrivateSupport = 1;
    Save->bShiftTags = Save->bCacheFound = Save->bQuickReload = false;
    Save->Claims.Remove(TEXT("Tags"));
    Save->Dressings = 1;
    Reject(TEXT("Citing tags the miner never found"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterBadSaveTest, "Fallouch.Chapter.BadSave",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FChapterBadSaveTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Live;
    Live.BeginChapter();
    Live.Interact(EProp::Rail);
    Live.Shoot(0);
    const FCaveEncounter Before = Live;
    FCaveEncounter Other;
    Other.BeginChapter();
    UShaftSave* Candidate = NewObject<UShaftSave>();
    TestFalse(TEXT("Reject uninitialized save"), Candidate->Restore(Live));
    // Schema 1 stored actor cooldowns and no turn or inventory values.
    // Leave the v2 fields at their invalid sentinels to exercise migration.
    UShaftSave* Legacy = NewObject<UShaftSave>();
    Legacy->Version = 1;
    Legacy->Location = TEXT("ShaftNine");
    Legacy->Track = TEXT("Unsafe");
    Legacy->Miner.Position = FVector2D(80, 195);
    Legacy->Miner.Health = 70;
    Legacy->Miner.Cooldown = .35f;
    Legacy->WestCrawler.Position = FVector2D(-68, 0);
    Legacy->WestCrawler.Health = 1;
    Legacy->WestCrawler.Cooldown = 1.2f;
    Legacy->EastCrawler.Position = FVector2D(250, -145);
    Legacy->EastCrawler.Health = 0;
    Legacy->EastCrawler.Death = 1.f;
    Legacy->bHostile = true;
    Legacy->bSignal = true;
    Legacy->Claims.Add(TEXT("Signal"));
    FCaveEncounter Migrated;
    TestTrue(TEXT("A real-time fight resumes at the first miner decision"), Legacy->Restore(Migrated)
        && Migrated.IsPlayerTurn() && !Migrated.Busy() && Migrated.Round == 1 && Migrated.AP == Tactics::MaxAP
        && Migrated.Hero.Cooldown == 0.f && Migrated.Enemies[0].Cooldown == 0.f);
    TestTrue(TEXT("Migration keeps old wounds and evidence while supplying the new kit"),
        Migrated.Hero.Position.Equals(Legacy->Miner.Position) && Migrated.Hero.Health == 70
        && Migrated.Enemies[0].Health == 1 && Migrated.Enemies[1].Health == 0
        && Migrated.Story.bUnderstood && Migrated.Story.Rewards.Contains(TEXT("Signal"))
        && Migrated.Magazine == Tactics::Clip && Migrated.Reserve == Other.Reserve
        && Migrated.Dressings == Other.Dressings && !Migrated.bSnareUsed && !Migrated.bAidUsed
        && Migrated.Profile.Background == 0 && Migrated.Profile.Credits(Migrated.Story.Rewards.Num()) == 1);
    Candidate->Capture(Migrated);
    FCaveEncounter Upgraded;
    TestTrue(TEXT("A migrated fight writes schema three and can resume again"),
        Candidate->Version == 3 && Candidate->Restore(Upgraded) && SameProgress(Upgraded, Migrated));
    Legacy->bHostile = false;
    Legacy->Location = TEXT("TallyHouse");
    Legacy->Miner.Position = Other.Exit;
    Legacy->Track = TEXT("Diverted");
    Legacy->Channel = TEXT("Nell");
    Legacy->Claims.Add(TEXT("Track"));
    Legacy->Claims.Add(TEXT("Call"));
    Legacy->Claims.Add(TEXT("Handoff"));
    FCaveEncounter Ending;
    TestTrue(TEXT("A legacy checkpoint keeps the mixed route and radio decision"),
        Legacy->Restore(Ending) && Ending.Story.bHandoff && Ending.Phase == FCaveEncounter::EPhase::Won
        && Ending.Story.Call == ECall::Private && Ending.Story.Track == ETrack::Diverted
        && Ending.Enemies[0].Health == 1 && Ending.Enemies[1].Health == 0 && Ending.Round == 0);
    Candidate->AP = Tactics::MaxAP + 1;
    TestFalse(TEXT("Reject inflated action points"), Candidate->Restore(Live));
    Candidate->Capture(Migrated);
    Candidate->Round = 0;
    TestFalse(TEXT("Reject a fight with no active round"), Candidate->Restore(Live));
    Candidate->Capture(Migrated);
    Candidate->Reserve = -1;
    TestFalse(TEXT("Reject negative supplies"), Candidate->Restore(Live));
    Candidate->Capture(Migrated);
    Candidate->Magazine = Tactics::Clip + 1;
    TestFalse(TEXT("Reject overflowing magazine"), Candidate->Restore(Live));
    Candidate->Capture(Migrated);
    Candidate->Dressings = Other.Dressings + 1;
    TestFalse(TEXT("Reject inflated dressing count"), Candidate->Restore(Live));
    Candidate->Capture(Migrated);
    Candidate->bWestSnared = true;
    TestFalse(TEXT("Reject a free snare"), Candidate->Restore(Live));
    Candidate->Capture(Migrated);
    Candidate->bPackOpen = true;
    TestFalse(TEXT("Reject refunded inventory access"), Candidate->Restore(Live));
    Candidate->Capture(Migrated);
    Candidate->bGuard = true;
    TestFalse(TEXT("Reject refunded defense"), Candidate->Restore(Live));
    Candidate->Capture(Other);
    ++Candidate->Version;
    TestFalse(TEXT("Reject unsupported schema"), Candidate->Restore(Live));
    Candidate->Capture(Other);
    Candidate->Claims.Add(TEXT("Signal"));
    TestFalse(TEXT("Reject unearned credit"), Candidate->Restore(Live));
    Candidate->Capture(Other);
    Candidate->Track = TEXT("Cleared");
    Candidate->Claims.Add(TEXT("Track"));
    TestFalse(TEXT("Reject a lethal resolution with living enemies"), Candidate->Restore(Live));
    Candidate->Capture(Other);
    Candidate->Miner.Health = 101;
    TestFalse(TEXT("Reject impossible health"), Candidate->Restore(Live));
    TestTrue(TEXT("A validation error leaves the current game intact"), SameProgress(Before, Live));

    FChapterTestSlot Good;
    FChapterTestSlot Broken;
    FString Message;
    TArray<uint8> Bytes;
    if (!UCaveCampaign::SaveSlot(Other, Good.Name, Message)
        || !FFileHelper::LoadFileToArray(Bytes, *Good.Path) || Bytes.Num() < 4)
    {
        AddError(TEXT("Could not create an isolated valid save. ") + Message);
        return false;
    }
    FCaveEncounter InTransit = Other;
    InTransit.Interact(EProp::Switch);
    InTransit.Step(1.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("The test reaches a moving gate"), InTransit.bRetreating);
    TestFalse(TEXT("An unfinished diversion cannot replace the last good slot"),
        UCaveCampaign::SaveSlot(InTransit, Good.Name, Message));
    Bytes.Last() ^= 1;
    for (int32 Size : { Bytes.Num(), 3 })
    {
        Bytes.SetNum(Size);
        if (!FFileHelper::SaveArrayToFile(Bytes, *Broken.Path))
        {
            AddError(TEXT("Could not create the malformed fixture."));
            return false;
        }
        Message.Reset();
        TestFalse(TEXT("Reject bad checksum or truncated header"), UCaveCampaign::LoadSlot(Live, Broken.Name, Message));
        TestTrue(TEXT("Explain the error without replacing the live game"),
            !Message.IsEmpty() && SameProgress(Before, Live));
    }
    TestTrue(TEXT("The last good slot can still be read"),
        UCaveCampaign::LoadSlot(Live, Good.Name, Message) && SameProgress(Other, Live));
    return true;
}
#endif
