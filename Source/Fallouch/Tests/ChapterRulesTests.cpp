#include "../CaveEncounter.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

namespace
{
    // Play the combat route entirely through player orders. Misses can change how
    // many rounds this takes, so prefer a guaranteed strike once a crawler closes.
    bool FightForTrack(FCaveEncounter& Game)
    {
        if (!Game.Order(EOrder::Shot, 0)) return false;
        for (int32 Turn = 0; Turn < 10 && Game.IsPlayerTurn(); ++Turn)
        {
            for (int32 Action = 0; Action < Tactics::MaxAP && Game.IsPlayerTurn(); ++Action)
            {
                if (Game.Quote(EOrder::Strike, 0).bValid) Game.Order(EOrder::Strike, 0);
                else if (Game.Quote(EOrder::Strike, 1).bValid) Game.Order(EOrder::Strike, 1);
                else if (Game.Quote(EOrder::Shot).bValid) Game.Order(EOrder::Shot);
                else if (!Game.Magazine && Game.Quote(EOrder::Reload).bValid) Game.Order(EOrder::Reload);
                else break;
            }
            if (Game.IsPlayerTurn() && !Game.Order(EOrder::EndTurn)) return false;
            Game.Step(8.f, FVector2D::ZeroVector, false);
        }
        return Game.Phase == FCaveEncounter::EPhase::Cleared;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterHistoriesTest, "Fallouch.Chapter.Histories",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FChapterHistoriesTest::RunTest(const FString& Parameters)
{
    TSet<FString> Replies;
    for (int32 Route = 0; Route < 8; ++Route)
    {
        const bool bFight = (Route & 1) != 0;
        const bool bEvidence = (Route & 2) != 0;
        const ECall Channel = (Route & 4) ? ECall::Private : ECall::Public;
        FCaveEncounter Game;
        Game.BeginChapter();
        Game.Interact(EProp::Rail);
        Game.Interact(EProp::Rail);
        TestTrue(TEXT("Signal at spawn advances the journal exactly once"),
            Game.Story.NextProp() == EProp::Switch && Game.Story.Rewards.Num() == 1);
        if (bFight)
        {
            TestTrue(TEXT("The miner can win using paid attacks and explicit turns"), FightForTrack(Game));
        }
        else
        {
            Game.Interact(EProp::Switch);
            Game.Step(6.f, FVector2D::ZeroVector, false);
        }
        TestTrue(TEXT("Both routes secure the track for one credit"),
            Game.Story.Track == (bFight ? ETrack::Cleared : ETrack::Diverted)
            && Game.Story.Rewards.Contains(TEXT("Track")) && Game.Story.Rewards.Num() == 2);
        TestEqual(TEXT("Both resolutions restore free exploration"), Game.MovementGrid().Num(), 0);
        TestTrue(TEXT("A peaceful route never needs a shot"),
            bFight == (Game.Magazine + Game.Reserve < Tactics::Clip + 12));
        for (const auto& Enemy : Game.Enemies)
        {
            TestEqual(TEXT("Surviving and defeated crawlers are different"), Enemy.Health, bFight ? 0 : 3);
        }
        Game.Interact(EProp::Switch);
        TestTrue(TEXT("A repeated switch cannot replace the route"), !Game.bWalking && !Game.bRetreating);

        Game.Interact(EProp::Radio);
        Game.Step(4.f, FVector2D::ZeroVector, false);
        TestTrue(TEXT("Ready to place a call"), Game.bRadioOpen);
        const FVector2D AtRadio = Game.Hero.Position;
        Game.Interact(EProp::Chest);
        Game.WalkTo(Game.Exit);
        Game.Step(15.f, FVector2D(0, -1), true);
        TestTrue(TEXT("The radio captures movement and interactions"),
            Game.Hero.Position.Equals(AtRadio) && !Game.bWalking && !Game.Story.bTags);
        Game.Choose(ECall::None);
        TestTrue(TEXT("Cancel releases the radio and leaves both choices open"),
            !Game.bRadioOpen && Game.Story.NextProp() == EProp::Radio && Game.Story.Rewards.Num() == 2);
        Game.Interact(EProp::Exit);
        TestTrue(TEXT("The exit still needs a call"), !Game.bWalking && Game.Notice.Contains(Game.Story.Objective()));
        Game.Interact(EProp::Radio);
        Game.Choose(Channel);
        Game.Interact(EProp::Radio);
        Game.Choose(Channel == ECall::Private ? ECall::Public : ECall::Private);
        TestTrue(TEXT("The confirmed channel and reply are immutable"),
            Game.Story.Call == Channel && !Game.bRadioOpen && !Game.Story.Reply().IsEmpty());
        Replies.Add(Game.Story.Reply());
        if (bEvidence)
        {
            Game.Interact(EProp::Chest);
            Game.Step(3.f, FVector2D::ZeroVector, false);
            Game.Interact(EProp::Chest);
        }
        TestTrue(TEXT("Optional evidence remains available after the call"), Game.Story.bTags == bEvidence);
        Game.Interact(EProp::Exit);
        Game.Step(6.f, FVector2D::ZeroVector, false);
        Game.Interact(EProp::Exit);
        Game.Step(1.f, FVector2D::ZeroVector, true);
        TestTrue(TEXT("The handoff ends the chapter once"),
            Game.Phase == FCaveEncounter::EPhase::Won && Game.Story.bHandoff && Game.Story.NextProp() == EProp::None
            && Game.Story.Rewards.Contains(TEXT("Handoff")) && Game.Story.Rewards.Num() == (bEvidence ? 5 : 4));
    }
    TestEqual(TEXT("Each channel has a distinct reply"), Replies.Num(), 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterInteractionsTest, "Fallouch.Chapter.Interactions",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FChapterInteractionsTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    Game.BeginChapter();
    const FVector2D Start = Game.Hero.Position;
    for (EProp Locked : { EProp::Exit, EProp::Radio })
    {
        Game.Interact(Locked);
        Game.Choose(ECall::Private);
        TestTrue(TEXT("Locked targets explain the first missing step before moving"),
            !Game.bWalking && Game.Notice.Contains(Game.Story.Objective()) && Game.Story.Call == ECall::None);
    }
    Game.Interact(EProp::Chest);
    TestTrue(TEXT("A distant prop queues an action"), Game.bWalking && Game.Pending == EProp::Chest);
    Game.CancelWalk();
    Game.Step(3.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("Cancel leaves the chest untouched"), !Game.Story.bTags && Start.Equals(Game.Hero.Position));
    Game.Interact(EProp::Chest);
    Game.Step(.1f, FVector2D(-1, 0), false);
    TestTrue(TEXT("WASD clears pending use"), !Game.bWalking && Game.Pending == EProp::None);
    Game.Interact(EProp::Chest);
    Game.WalkTo(FVector2D(ShaftNine::Anchor(EProp::Chest)));
    Game.Step(4.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("A ground click can approach the chest without opening it"),
        Game.InReach(EProp::Chest) && Game.Pending == EProp::None && !Game.Story.bTags);
    Game.Interact(EProp::Chest);
    Game.Interact(EProp::Chest);
    TestTrue(TEXT("Finding tags early leaves the signal outstanding"),
        Game.Story.bTags && Game.Story.Rewards.Num() == 1 && Game.Story.NextProp() == EProp::Rail);
    Game.Interact(EProp::Switch);
    Game.Step(7.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("The safe route is accessible before signal inspection"),
        Game.Hero.Health == 100 && Game.Story.Track == ETrack::Diverted && !Game.Story.bUnderstood);
    Game.WalkTo(Game.Exit);
    Game.Step(5.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("Walking into the locked exit also explains the missing step"),
        Game.InReach(EProp::Exit) && !Game.Story.bHandoff && Game.Notice.Contains(Game.Story.Objective()));
    Game.Interact(EProp::Rail);
    Game.Step(5.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("Late inspection finds the same goal"), Game.Story.NextProp() == EProp::Radio);

    Game.BeginChapter();
    Game.Step(.8f, FVector2D(0, -1), false);
    TestTrue(TEXT("Safe movement leaves the crawlers idle"), Game.Phase == FCaveEncounter::EPhase::Ready);
    Game.Step(.1f, FVector2D(0, -1), false);
    TestTrue(TEXT("Crossing the line wakes them"), Game.Phase == FCaveEncounter::EPhase::Fighting);
    TestTrue(TEXT("The grid begins under the miner when the line is crossed"),
        Game.MovementGrid().ContainsByPredicate([&Game](const FHexCell& Cell)
        {
            return Cell.Steps == 0 && Cell.Center.Equals(Game.Hero.Position, .1f);
        }));
    Game.Step(30.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("Reading the room cannot kill a miner"), Game.IsPlayerTurn() && Game.Hero.Health == 100);
    for (int32 Round = 0; Round < 10 && Game.IsPlayerTurn(); ++Round)
    {
        Game.Order(EOrder::EndTurn);
        Game.Step(8.f, FVector2D::ZeroVector, false);
    }
    Game.Interact(EProp::Switch);
    TestTrue(TEXT("No interaction after defeat"), Game.Phase == FCaveEncounter::EPhase::Lost && !Game.bWalking);
    Game.Reset();
    TestTrue(TEXT("The baseline remains available"), !Game.bChapter && Game.Story.Rewards.Num() == 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterDiversionTest, "Fallouch.Chapter.Diversion",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FChapterDiversionTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    Game.BeginChapter();
    Game.Enemies[0].Position = Game.Hero.Position - FVector2D(120, 0);
    for (int32 Hit = 0; Hit < FCaveEncounter::EnemyMaxHealth; ++Hit)
    {
        TestTrue(TEXT("The miner can strike a nearby crawler"), Game.Order(EOrder::Strike, 0));
    }
    TestTrue(TEXT("One defeat leaves the track unsafe"), !Game.Enemies[0].Health && Game.Story.Track == ETrack::Unsafe);
    Game.Interact(EProp::Switch);
    TestTrue(TEXT("An exhausted miner cannot walk to the switch for free"),
        Game.AP == 0 && !Game.bWalking && !Game.bRetreating && Game.Pending == EProp::None);
    Game.Order(EOrder::EndTurn);
    Game.Step(8.f, FVector2D::ZeroVector, false);
    const int32 Health = Game.Hero.Health;
    const FOrderInfo Plan = Game.QuoteUse(EProp::Switch);
    TestTrue(TEXT("The switch price includes every approach hex and one use"),
        Plan.bValid && Plan.Path.Num() > 0 && Plan.Cost == Plan.Path.Num() + Tactics::Use);
    Game.Interact(EProp::Switch);
    TestEqual(TEXT("The whole interaction is reserved before moving"), Game.AP, Tactics::MaxAP - Plan.Cost);
    for (int32 Frame = 0; Frame < 180 && !Game.bRetreating; ++Frame)
    {
        Game.Step(1.f / 60.f, FVector2D::ZeroVector, false);
    }
    TestTrue(TEXT("The survivor retreats before the gate shuts"),
        Game.bRetreating && !Game.HiddenInSiding(Game.Enemies[1]) && !Game.CanHit(1)
        && Game.Story.Track == ETrack::Unsafe && Game.MovementGrid().Num() == 0);
    const FVector2D Before = Game.Enemies[1].Position;
    Game.Step(.1f, FVector2D::ZeroVector, true);
    TestTrue(TEXT("The survivor moves away"), !Game.Enemies[1].Position.Equals(Before));
    Game.Step(8.f, FVector2D::ZeroVector, true);
    TestTrue(TEXT("The gate hides only the living survivor"), Game.Story.Track == ETrack::Diverted
        && !Game.bRetreating && !Game.HiddenInSiding(Game.Enemies[0]) && Game.HiddenInSiding(Game.Enemies[1]));
    Game.Shoot(1);
    Game.Step(10.f, FVector2D(0, -1), true);
    TestTrue(TEXT("Crossing the line and holding fire cannot restart pursuit"),
        Game.Phase == FCaveEncounter::EPhase::Cleared && Game.Enemies[1].Health == 3 && Game.Hero.Health == Health);
    return true;
}
#endif
