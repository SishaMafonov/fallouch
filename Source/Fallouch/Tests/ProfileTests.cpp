#include "../CaveProfile.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../CaveEncounter.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrewProfileTest, "Fallouch.Chapter.Profile",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FCrewProfileTest::RunTest(const FString& Parameters)
{
    FCrewProfile Legacy;
    TestTrue(TEXT("Older miners keep balanced starting ranks and can still train"),
        Legacy.IsValid(0) && !Legacy.Adjust(0, -1) && Legacy.Train(0, 2)
        && Legacy.Initial[0] == 1 && Legacy.Rank(0) == 2 && Legacy.IsValid(2));
    FCrewProfile Draft;
    TestTrue(TEXT("Scout starts with Fieldcraft and Persuasion"),
        Draft.Preset(2) && Draft.Name() == TEXT("Scout") && Draft.IsValid(0)
        && Draft.Rank(0) == 0 && Draft.Rank(1) == 2 && Draft.Rank(2) == 1);
    TestTrue(TEXT("Steward starts with Persuasion and Rigging"),
        Draft.Preset(3) && Draft.Name() == TEXT("Steward") && Draft.IsValid(0)
        && Draft.Rank(0) == 1 && Draft.Rank(1) == 0 && Draft.Rank(2) == 2);
    TestTrue(TEXT("Rigger starts with Rigging and Fieldcraft"),
        Draft.Preset(1) && Draft.Name() == TEXT("Rigger") && Draft.IsValid(0)
        && Draft.Rank(0) == 2 && Draft.Rank(1) == 1 && Draft.Rank(2) == 0);
    TestTrue(TEXT("Invalid edits and overspending leave the build untouched"),
        !Draft.Preset(4) && !Draft.Adjust(-1, 1) && !Draft.Adjust(3, -1) && !Draft.Adjust(0, -2)
        && !Draft.Adjust(1, 1) && !Draft.Adjust(2, -1) && Draft.PointsLeft() == 0 && Draft.Background == 1);
    TestTrue(TEXT("A spare point cannot exceed rank two or become training credit"),
        Draft.Adjust(1, -1) && Draft.PointsLeft() == 1 && !Draft.IsValid(0)
        && !Draft.Train(2, 2) && !Draft.Adjust(0, 1));
    TestTrue(TEXT("Redistribution keeps the chosen background"),
        Draft.Adjust(2, 1) && Draft.Initial[2] == 1 && Draft.Background == 1 && Draft.IsValid(0));
    TestTrue(TEXT("Every upgrade requires two unspent credits and respects the rank cap"),
        !Draft.Train(0, 1) && Draft.Train(0, 2) && Draft.Rank(0) == 3 && Draft.Credits(3) == 1
        && !Draft.Train(1, 3) && !Draft.Train(0, 4) && Draft.Credits(4) == 2);
    TestTrue(TEXT("Training locks the initial allocation"),
        !Draft.Adjust(0, -1) && !Draft.Preset(2) && Draft.Rank(0) == 3);
    TestTrue(TEXT("Quick reload is a single purchase and shares the same budget"),
        Draft.Train(3, 4) && Draft.bQuickReload && !Draft.Train(3, 6)
        && Draft.Credits(4) == 0 && Draft.IsValid(4) && !Draft.IsValid(3));
    TestTrue(TEXT("Invalid skill numbers never index the arrays"),
        !Draft.Train(-1, 6) && !Draft.Train(4, 6) && Draft.Rank(3) == 0 && Draft.Rank(-1) == 0);

    FCrewProfile Bad;
    Bad.Initial[0] = 2;
    Bad.Initial[2] = 0;
    TestFalse(TEXT("Legacy allocation cannot be forged"), Bad.IsValid(0));
    Bad.Background = 4;
    TestFalse(TEXT("Unknown background"), Bad.IsValid(0));
    Bad.Background = 1;
    Bad.Trained[0] = 2;
    TestFalse(TEXT("Even paid ranks cannot exceed three"), Bad.IsValid(4));
    for (int32 Invalid : { -1, MAX_int32 })
    {
        Bad.Trained[0] = Invalid;
        TestFalse(TEXT("Corrupt training value"), Bad.IsValid(MAX_int32));
        Bad.Trained[0] = 0;
        Bad.Initial[0] = Invalid;
        TestFalse(TEXT("Corrupt starting value"), Bad.IsValid(MAX_int32));
        Bad.Initial[0] = 2;
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterSpecialtiesTest, "Fallouch.Chapter.Specialties",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FChapterSpecialtiesTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Approach;
    Approach.BeginChapter();
    Approach.Profile.Preset(1);
    Approach.Order(EOrder::Engage);
    const FOrderInfo Direct = Approach.QuoteUse(EProp::Switch);
    TestTrue(TEXT("Rigging still pays every approach step plus one to pull"),
        Direct.bValid && Direct.Path.Num() > 0 && Direct.Cost == Direct.Path.Num() + 1);
    Approach.AP = Direct.Path.Num();
    Approach.Interact(EProp::Switch);
    TestTrue(TEXT("One AP short never starts a partial walk"),
        !Approach.bWalking && Approach.AP == Direct.Path.Num() && Approach.Pending == EProp::None);
    Approach.AP = Direct.Cost;
    Approach.Interact(EProp::Switch);
    TestTrue(TEXT("The discounted price is reserved on click"),Approach.AP == 0 &&
        Approach.bWalking && Approach.Pending == EProp::Switch);
    Approach.Step(6.f,FVector2D::ZeroVector,false);
    TestTrue(TEXT("The switch works on the last point"),Approach.Story.Track == ETrack::Diverted);

    // Earn two real credits before combat, without securing the track.
    auto Investigate = [](int32 Background)
    {
        FCaveEncounter Game;
        Game.BeginChapter();
        Game.Profile.Preset(Background);
        Game.Interact(EProp::Rail);
        Game.Interact(EProp::Chest);
        Game.Step(4.f, FVector2D::ZeroVector, false);
        return Game;
    };
    FCaveEncounter Rigger = Investigate(1);
    TestTrue(TEXT("The pay chest awards tags but no cache at Fieldcraft one"),
        Rigger.Story.bTags && !Rigger.bCacheFound && Rigger.Dressings == 1 && Rigger.Story.Rewards.Num() == 2);
    FCaveEncounter ReturnVisit = Rigger;
    ReturnVisit.Profile.Train(1, ReturnVisit.Story.Rewards.Num());
    ReturnVisit.Interact(EProp::Chest);
    ReturnVisit.Interact(EProp::Chest);
    TestTrue(TEXT("A trained miner can return for the cache without duplicating tags or credit"),
        ReturnVisit.bCacheFound && ReturnVisit.Dressings == 2 && ReturnVisit.Story.Rewards.Num() == 2);

    FCaveEncounter Scout = Investigate(2);
    Scout.Interact(EProp::Chest);
    TestTrue(TEXT("Scouts find one extra dressing on the first visit"),
        Scout.bCacheFound && Scout.Dressings == 2 && Scout.AidHealth() == 25);
    Scout.Profile.Train(1, Scout.Story.Rewards.Num());
    Scout.Hero.Health = 45;
    TestTrue(TEXT("Fieldcraft three improves first aid without consuming a dressing"),
        Scout.AidHealth() == 40 && Scout.Order(EOrder::FirstAid) && Scout.Hero.Health == 85 && Scout.Dressings == 2);

    Rigger.WalkTo(FVector2D(ShaftNine::Anchor(EProp::Switch)));
    Rigger.Step(4.f, FVector2D::ZeroVector, false);
    Rigger.Order(EOrder::Engage);
    TestTrue(TEXT("Rigging two discounts the switch alone"),
        Rigger.QuoteUse(EProp::Switch).Cost == 1 && Rigger.SnareCost() == 3 && Rigger.ReloadCost() == 2);
    FCaveEncounter Quick = Rigger;
    Quick.Profile.Train(3, Quick.Story.Rewards.Num());
    --Quick.Magazine;
    TestTrue(TEXT("Quick reload preview and actual cost agree"),
        Quick.ReloadCost() == 1 && Quick.Quote(EOrder::Reload).Cost == 1
        && Quick.Order(EOrder::Reload) && Quick.AP == 5 && Quick.Magazine == 6);
    Rigger.Profile.Train(0, Rigger.Story.Rewards.Num());
    TestTrue(TEXT("Rigging three also reduces snare cost"),
        Rigger.SnareCost() == 2 && Rigger.Quote(EOrder::Snare).Cost == 2
        && Rigger.Order(EOrder::Snare) && Rigger.AP == 4);
    Rigger.AP = 1;
    Rigger.Interact(EProp::Switch);
    TestTrue(TEXT("The discounted switch works at one AP"), Rigger.bRetreating);

    const auto Dispatch = [this](int32 Background, bool bTags, bool bTrain, ECall Channel, int32 Expected)
    {
        FCaveEncounter Game;
        Game.BeginChapter();
        Game.Profile.Preset(Background);
        Game.Interact(EProp::Rail);
        if (bTags)
        {
            Game.Interact(EProp::Chest);
            Game.Step(4.f, FVector2D::ZeroVector, false);
        }
        Game.Interact(EProp::Switch);
        Game.Step(8.f, FVector2D::ZeroVector, false);
        if (bTrain) Game.Profile.Train(2, Game.Story.Rewards.Num());
        Game.Interact(EProp::Radio);
        Game.Step(5.f, FVector2D::ZeroVector, false);
        Game.Choose(Channel);
        TestTrue(TEXT("The confirmed call records the strongest available form of support"),
            Game.Story.Call == Channel && Game.Story.bTags == bTags && Game.Story.PrivateSupport == Expected);
        return Game;
    };
    FCaveEncounter Late = Dispatch(2, false, false, ECall::Private, 0);
    const FString Reply = Late.Story.Reply();
    TestTrue(TEXT("Training after the call cannot rewrite the conversation"),
        Late.Profile.Train(2, Late.Story.Rewards.Num()) && Late.Profile.Rank(2) == 2
        && Late.Story.PrivateSupport == 0 && Late.Story.Reply() == Reply);
    Dispatch(1, true, false, ECall::Private, 1);
    Dispatch(3, false, false, ECall::Private, 2);
    Dispatch(3, true, false, ECall::Private, 2);
    Dispatch(3, false, true, ECall::Private, 3);
    Dispatch(3, true, true, ECall::Public, 0);
    return true;
}
#endif
