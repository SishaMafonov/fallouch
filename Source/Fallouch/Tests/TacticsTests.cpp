#include "../CaveEncounter.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

namespace
{
    // One healthy crawler already in bite range makes the six-point enemy budget observable.
    FCaveEncounter CloseQuarters()
    {
        FCaveEncounter Game;
        Game.BeginChapter();
        Game.Enemies[0].Position = Game.Hero.Position + FVector2D(120, 0);
        Game.Enemies[1].Health = 0;
        Game.Order(EOrder::Engage);
        return Game;
    }

    bool PassToCrawlers(FCaveEncounter& Game)
    {
        if (!Game.Order(EOrder::EndTurn)) return false;
        Game.Step(8.f, FVector2D::ZeroVector, false);
        return Game.IsPlayerTurn();
    }

    int32 HexSteps(const TArray<FHexCell>& Cells, FVector2D Center)
    {
        const FHexCell* Found = Cells.FindByPredicate([Center](const FHexCell& Cell)
        {
            return Cell.Center.Equals(Center, .1f);
        });
        return Found ? Found->Steps : INDEX_NONE;
    }

    bool IsCellRoute(const FOrderInfo& Plan, const TArray<FHexCell>& Cells, FVector2D Start)
    {
        if (!Plan.bValid || Plan.Path.Num() == 0) return false;
        for (int32 I = 0; I < Plan.Path.Num(); ++I)
        {
            const FVector2D Next = Plan.Path[I];
            if (HexSteps(Cells, Next) != I + 1 ||
                !FMath::IsNearlyEqual(FVector2D::Distance(Start, Next), 120.f, .1f)) return false;
            Start = Next;
        }
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTacticalTurnsTest, "Fallouch.Chapter.Turns",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FTacticalTurnsTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    Game.BeginChapter();
    Game.Interact(EProp::Chest);
    const int32 Seed = Game.RollSeed;
    const auto Shot = Game.Quote(EOrder::Shot, 0);
    TestTrue(TEXT("A distant opening shot previews its price and range penalty"),
        Shot.bValid && Shot.Cost == 3 && Shot.Chance == 70 && Shot.Target == 0);
    TestTrue(TEXT("Preview does not start combat or roll the shot"),
        !Game.IsTactical() && Game.RollSeed == Seed && Game.bWalking);
    TestTrue(TEXT("An attack can open combat before crossing the line"), Game.Order(EOrder::Shot, 0));
    TestTrue(TEXT("First shot cancels approach and costs AP, ammunition and one roll"),
        Game.IsPlayerTurn() && !Game.bWalking && Game.Pending == EProp::None
        && Game.AP == 3 && Game.Magazine == 5 && Game.RollSeed != Seed);
    const FVector2D Miner = Game.Hero.Position;
    const FVector2D Crawler = Game.Enemies[0].Position;
    const int32 FiredSeed = Game.RollSeed;
    Game.Step(60.f, FVector2D(0, -1), true);
    TestTrue(TEXT("No real-time pursuit, movement, repeated fire or AP recovery"),
        Game.IsPlayerTurn() && Miner.Equals(Game.Hero.Position) && !Game.Story.bTags
        && Game.Hero.Health == 100 && Crawler.Equals(Game.Enemies[0].Position)
        && Game.AP == 3 && Game.Magazine == 5 && Game.RollSeed == FiredSeed);
    TestFalse(TEXT("Melee has a range limit"), Game.Order(EOrder::Strike, 0));
    TestTrue(TEXT("A second shot exhausts the player without ending their turn"),
        Game.Order(EOrder::Shot, 0) && Game.AP == 0 && Game.Magazine == 4 && Game.IsPlayerTurn());
    const int32 EmptySeed = Game.RollSeed;
    TestFalse(TEXT("Zero AP prevents a third shot"), Game.Order(EOrder::Shot, 0));
    Game.Step(12.f, FVector2D::ZeroVector, true);
    TestTrue(TEXT("An unaffordable attack spends nothing and holding fire cannot advance the round"),
        Game.Magazine == 4 && Game.AP == 0 && Game.RollSeed == EmptySeed && Game.IsPlayerTurn());

    const int32 Round = Game.Round;
    TestTrue(TEXT("Only End Turn hands control to the crawlers"),
        Game.Order(EOrder::EndTurn) && Game.Busy() && !Game.IsPlayerTurn());
    TestFalse(TEXT("Cannot skip the enemy's turn"), Game.Order(EOrder::EndTurn));
    TestFalse(TEXT("Cannot interrupt the enemy with a shot"), Game.Order(EOrder::Shot, 1));
    Game.Interact(EProp::Rail);
    TestTrue(TEXT("No interaction during the enemy phase"), !Game.Story.bUnderstood);
    FCaveEncounter SlowFrames = Game;
    SlowFrames.Step(8.f, FVector2D::ZeroVector, false);
    for (int32 Frame = 0; Frame < 960; ++Frame) Game.Step(1.f / 120.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("Enemies act and return exactly one fresh player turn"),
        Game.IsPlayerTurn() && Game.Round == Round + 1 && Game.AP == Tactics::MaxAP
        && !Game.Enemies[0].Position.Equals(Crawler) && Game.Magazine == 4);
    TestTrue(TEXT("Enemy outcomes are independent of frame duration"),
        Game.Round == SlowFrames.Round && Game.Hero.Health == SlowFrames.Hero.Health
        && Game.Enemies[0].Position.Equals(SlowFrames.Enemies[0].Position, .1f)
        && Game.Enemies[1].Position.Equals(SlowFrames.Enemies[1].Position, .1f));

    Game = CloseQuarters();
    const int32 Prior = Game.RollSeed;
    const auto Strike = Game.Quote(EOrder::Strike, 0);
    TestTrue(TEXT("A close strike needs no ammunition or accuracy roll"),
        Strike.bValid && Strike.Cost == 2 && Strike.Chance == 100 && Game.Order(EOrder::Strike, 0)
        && Game.AP == 4 && Game.Magazine == 6 && Game.Enemies[0].Health == 2 && Game.RollSeed == Prior);
    FCaveEncounter Guarded = Game;
    TestTrue(TEXT("Defending reserves two points"), Guarded.Order(EOrder::Defend) && Guarded.bGuard && Guarded.AP == 2);
    TestFalse(TEXT("Cannot stack guard"), Guarded.Order(EOrder::Defend));
    TestTrue(TEXT("Both turns finish"), PassToCrawlers(Game) && PassToCrawlers(Guarded));
    TestTrue(TEXT("One crawler bites twice. Guard reduces only the first bite and then expires"),
        Game.Hero.Health == 70 && Guarded.Hero.Health == 80 && !Guarded.bGuard
        && Game.AP == 6 && Guarded.AP == 6);

    Game = CloseQuarters();
    TestTrue(TEXT("Snare targets the closest visible crawler"),
        Game.Order(EOrder::Snare) && Game.AP == 3 && Game.bSnareUsed && Game.Enemies[0].bSnared);
    TestTrue(TEXT("The snared crawler skips one turn"), PassToCrawlers(Game)
        && Game.Hero.Health == 100 && !Game.Enemies[0].bSnared);
    TestFalse(TEXT("A snare cannot be spent twice in one shift"), Game.Order(EOrder::Snare));
    TestTrue(TEXT("The crawler is free on the following round"), PassToCrawlers(Game) && Game.Hero.Health == 70);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTacticalResourcesTest, "Fallouch.Chapter.Resources",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FTacticalResourcesTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    Game.BeginChapter();
    TestTrue(TEXT("The pack is free outside combat"), Game.Order(EOrder::Pack) && Game.bPackOpen && Game.AP == 6);
    Game.ClosePack();
    TestFalse(TEXT("Guard requires active combat"), Game.Order(EOrder::Defend));
    TestFalse(TEXT("A snare cannot be spent on idle crawlers"), Game.Order(EOrder::Snare));
    Game.Hero.Health = 80;
    TestTrue(TEXT("Field aid is free in exploration and cannot overheal"),
        Game.Order(EOrder::FirstAid) && Game.Hero.Health == 100 && Game.AP == 6 && Game.bAidUsed);
    Game.Order(EOrder::Engage);
    Game.Hero.Health = 40;
    TestFalse(TEXT("Field aid does not refresh on entering combat"), Game.Order(EOrder::FirstAid));
    TestFalse(TEXT("Using a dressing cannot bypass opening inventory"), Game.Order(EOrder::Dressing));
    TestTrue(TEXT("Opening inventory costs two AP in combat"), Game.Order(EOrder::Pack)
        && Game.bPackOpen && Game.AP == 4 && Game.Dressings == 1);
    TestFalse(TEXT("Cannot shoot through the open pack"), Game.Order(EOrder::Shot, 0));
    TestTrue(TEXT("One dressing costs two more AP and restores forty health"),
        Game.Order(EOrder::Dressing) && Game.Hero.Health == 80 && Game.AP == 2 && Game.Dressings == 0);
    TestFalse(TEXT("No duplicate use"), Game.Order(EOrder::Dressing));
    Game.ClosePack();
    TestTrue(TEXT("Closing leaves the previous charges intact"), !Game.bPackOpen && Game.AP == 2);
    TestFalse(TEXT("A three-point shot no longer fits"), Game.Order(EOrder::Shot, 1));
    TestTrue(TEXT("An unaffordable shot cannot spend ammunition"), Game.AP == 2 && Game.Magazine == 6);

    Game = CloseQuarters();
    TestFalse(TEXT("First aid at full health is free to refuse"), Game.Order(EOrder::FirstAid));
    Game.Hero.Health = 60;
    TestTrue(TEXT("First aid costs three AP and uses no dressing"),
        Game.Order(EOrder::FirstAid) && Game.Hero.Health == 85 && Game.AP == 3
        && Game.Dressings == 1 && Game.bAidUsed);
    TestFalse(TEXT("Field aid cannot be reused with enough points"), Game.Order(EOrder::FirstAid));
    Game.Order(EOrder::Defend);
    TestTrue(TEXT("One remaining point cannot open inventory"), !Game.Order(EOrder::Pack)
        && !Game.bPackOpen && Game.AP == 1);

    Game = CloseQuarters();
    TestFalse(TEXT("A full magazine cannot waste a reload"), Game.Order(EOrder::Reload));
    TestTrue(TEXT("Fire then top up one rivet"), Game.Order(EOrder::Shot, 0)
        && Game.Order(EOrder::Reload) && Game.AP == 1 && Game.Magazine == 6 && Game.Reserve == 11);
    Game = CloseQuarters();
    Game.Magazine = 0;
    Game.Reserve = 2;
    const int32 Seed = Game.RollSeed;
    TestTrue(TEXT("Empty gun consumes no roll, AP or health"),
        !Game.Order(EOrder::Shot, 0) && Game.AP == 6 && Game.RollSeed == Seed && Game.Enemies[0].Health == 3);
    TestTrue(TEXT("A partial reload consumes only available reserve"),
        Game.Order(EOrder::Reload) && Game.Magazine == 2 && Game.Reserve == 0 && Game.AP == 4);
    TestFalse(TEXT("Empty reserve cannot reload"), Game.Order(EOrder::Reload));
    Game.Magazine = 0;
    TestTrue(TEXT("Striking remains possible without ammunition"), Game.Order(EOrder::Strike, 0)
        && Game.AP == 2 && Game.Enemies[0].Health == 2 && Game.Reserve == 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTacticalRoutingTest, "Fallouch.Chapter.Routing",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FTacticalRoutingTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    Game.BeginChapter();
    const FVector2D StartingCrawler = Game.Enemies[0].Position;
    Game.WalkTo(Game.Exit);
    Game.Step(5.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("A free walk stops at the warning stripe, even in a long tick"),
        Game.IsPlayerTurn() && !Game.bWalking && Game.AP == 6 && Game.Pending == EProp::None
        && FMath::Abs(Game.Hero.Position.Y - ShaftNine::DangerY) <= 11.f
        && FVector2D::Distance(Game.Enemies[0].Position, StartingCrawler) <= 70.f);
    const FVector2D From = Game.Hero.Position;
    const auto Move = [&](FVector2D Point) { return Game.Quote(EOrder::Move, INDEX_NONE, Point); };
    TestEqual(TEXT("One adjacent hex"), Move(From + FVector2D(120, 0)).Cost, 1);
    TestEqual(TEXT("A click just beyond the centre still costs one step"), Move(From + FVector2D(121, 0)).Cost, 1);
    TestEqual(TEXT("Snap to the second hex instead of rounding up the distance"), Move(From + FVector2D(250, 0)).Cost, 2);
    const FVector2D TooFar(-760, 0);
    const FOrderInfo Declined = Move(TooFar);
    TestTrue(TEXT("A route beyond budget is refused before the first step"),
        !Declined.bValid && !Declined.Text.IsEmpty() && !Game.WalkTo(TooFar) && !Game.bWalking
        && Game.AP == 6 && Game.Hero.Position.Equals(From));
    Game.Interact(EProp::Chest);
    TestTrue(TEXT("Refused prop use cannot silently become movement"),
        !Game.bWalking && Game.Pending == EProp::None && !Game.Story.bTags && Game.AP == 6);
    const FOrderInfo Rail = Game.QuoteUse(EProp::Rail);
    TestTrue(TEXT("A rail inspection stops at a reachable centre and adds one use charge"),
        IsCellRoute(Rail, Game.MovementGrid(), From) && Rail.Cost == Rail.Path.Num() + Tactics::Use);
    Game.Interact(EProp::Rail);
    TestTrue(TEXT("Walking into reach plus inspection is one paid action"), Game.bWalking && Game.Pending == EProp::Rail);
    const int32 Paid = Game.AP;
    Game.Step(4.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("Entering reach neither charges twice nor continues to the prop centre"),
        Game.InReach(EProp::Rail) && Game.Story.bUnderstood && !Game.bWalking
        && Game.AP == Paid && Paid == Tactics::MaxAP - Rail.Cost && Game.SignalTaps == 1);

    // Guide the miner from west to east on opposite sides of the wide column.
    // The straight path would cost only three AP and clip the stone.
    Game.BeginChapter();
    Game.Hero.Position = FVector2D(-570, -105);
    Game.Order(EOrder::Engage);
    const FVector2D Start = Game.Hero.Position;
    const FVector2D Goal(-210, -105);
    const FOrderInfo Plan = Move(Goal);
    TestTrue(TEXT("The wide column forces a five-step detour"),
        IsCellRoute(Plan, Game.MovementGrid(), Start) && Plan.Cost == 5 && Plan.Path.Num() == Plan.Cost);
    TestTrue(TEXT("Start a committed move with the previewed charge"),
        Game.WalkTo(Goal) && Game.AP == 6 - Plan.Cost && Game.bWalking);
    TestFalse(TEXT("Cannot replace a paid route while moving"), Game.WalkTo(Start));
    TestFalse(TEXT("Cannot end a turn halfway through the move"), Game.Order(EOrder::EndTurn));
    bool bClear = true;
    float Traveled = 0.f;
    for (int32 Frame = 0; Frame < 900 && Game.bWalking; ++Frame)
    {
        const FVector2D Previous = Game.Hero.Position;
        Game.Step(1.f / 240.f, FVector2D(0, -1), true);
        Traveled += FVector2D::Distance(Previous, Game.Hero.Position);
        for (const auto& Pillar : Game.Pillars)
        {
            bClear &= FVector2D::Distance(Game.Hero.Position, Pillar.Position) >= Pillar.Radius + 39.9f;
        }
    }
    TestTrue(TEXT("Paid motion follows a safe path despite held WASD and fire"),
        bClear && !Game.bWalking && Game.Magazine == 6 && Game.Hero.Position.Equals(Goal, 1.f));
    TestEqual(TEXT("Preview matches measured travel around the column"), Traveled, Plan.Path.Num() * 120.f, 2.f);
    TestEqual(TEXT("Exactly one point per step was charged"), 6 - Game.AP, Plan.Path.Num());

    Game.BeginChapter();
    Game.Enemies[0].Position = FVector2D(610, 80);
    const int32 InitialSeed = Game.RollSeed;
    TestTrue(TEXT("Obstruction prevents an opening shot without rolling or starting combat"),
        !Game.Quote(EOrder::Shot, 0).bValid && !Game.Order(EOrder::Shot, 0) && !Game.IsTactical()
        && Game.RollSeed == InitialSeed && Game.Magazine == 6 && Game.AP == 6);
    Game.Hero.Position = FVector2D(-610, -3);
    Game.Enemies[0].Position = FVector2D(-170, -3);
    const FOrderInfo Grazing = Game.Quote(EOrder::Shot, 0);
    TestTrue(TEXT("Clipping the edge of cover reduces a close shot by twenty points"),
        Grazing.bValid && Grazing.Chance == 65);
    Game = CloseQuarters();
    TestTrue(TEXT("A stride onto a crawler is refused without spending AP"),
        !Game.WalkTo(Game.Enemies[0].Position) && Game.AP == Tactics::MaxAP && !Game.bWalking);
    // A slender test post fits between two legal body positions in melee range.
    Game.Pillars.Add(FCaveEncounter::FPillar{FVector2D(57, 300), 4.f});
    TestTrue(TEXT("Melee uses the same occlusion test"),
        !Game.Quote(EOrder::Strike, 0).bValid && !Game.Order(EOrder::Strike, 0)
        && Game.AP == 6 && Game.Enemies[0].Health == 3);
    TestTrue(TEXT("Blocked enemies must yield the turn"), PassToCrawlers(Game));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTacticalHexGridTest, "Fallouch.Chapter.HexGrid",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FTacticalHexGridTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    Game.BeginChapter();
    TestEqual(TEXT("No grid during exploration"), Game.MovementGrid().Num(), 0);
    const FVector2D Origin = Game.Hero.Position;
    const FVector2D West(-120, 0);
    const float Row = 60.f * FMath::Sqrt(3.f);
    const auto Move = [&](FVector2D Point) { return Game.Quote(EOrder::Move, INDEX_NONE, Point); };
    Game.Order(EOrder::Engage);
    const TArray<FHexCell> Cells = Game.MovementGrid();
    TestEqual(TEXT("The engagement point is step zero"), HexSteps(Cells, Origin), 0);
    TestFalse(TEXT("Staying put cannot start a paid route"), Game.WalkTo(Origin));
    for (FVector2D Offset : { West, -West, FVector2D(60, Row), FVector2D(-60, Row),
        FVector2D(60, -Row), FVector2D(-60, -Row) })
    {
        const FVector2D Center = Origin + Offset;
        const FOrderInfo Plan = Move(Center + FVector2D(21, -13));
        TestTrue(TEXT("Clicking inside a neighbouring hex quotes one AP to its exact centre"),
            HexSteps(Cells, Center) == 1 && Plan.bValid && Plan.Cost == 1 && Plan.Path.Num() == 1
            && Plan.Path[0].Equals(Center, .1f));
    }

    // Validate the world geometry independently of the game's coordinate conversion.
    int32 Adjacent = 0;
    bool bLegal = true;
    TSet<FIntPoint> Seen;
    for (const FHexCell& Cell : Cells)
    {
        const FVector2D Offset = Cell.Center - Origin;
        const int32 R = FMath::RoundToInt(Offset.Y / Row);
        const int32 Q = FMath::RoundToInt((Offset.X - 60 * R) / 120.f);
        Seen.Add(FIntPoint(Q, R));
        if (Cell.Steps == 1) ++Adjacent;
        bLegal &= Offset.Equals(FVector2D(120 * Q + 60 * R, Row * R), .1f)
            && Cell.Steps >= FMath::Max3(FMath::Abs(Q), FMath::Abs(R), FMath::Abs(Q + R));
        const float X = FMath::Abs(Cell.Center.X), Y = FMath::Abs(Cell.Center.Y);
        bLegal &= X <= 785.1f && Y <= 650.1f && X + Y <= 1223.6f;
        for (const auto& Pillar : Game.Pillars)
            bLegal &= FVector2D::Distance(Cell.Center, Pillar.Position) >= Pillar.Radius + 39.9f;
    }
    TestTrue(TEXT("The lattice has six neighbours, no duplicates and no cells inside rock"),
        Adjacent == 6 && Seen.Num() == Cells.Num() && bLegal);
    const FVector2D Blocked = Origin + FVector2D(420, -Row);
    TestTrue(TEXT("A pillar or wall cannot redirect a blocked click to a different cell"),
        !Game.WalkTo(Blocked) && !Game.WalkTo(Origin + West*7) && Game.AP == 6 && !Game.bWalking);
    for (const auto& Bug : Game.Enemies)
    {
        TestTrue(TEXT("Each living crawler holds a cell the miner cannot enter"),
            HexSteps(Cells, Bug.Position) == INDEX_NONE && !Move(Bug.Position).bValid);
    }
    const FVector2D Edge = Origin + West*6;
    const FVector2D Beyond = Origin + FVector2D(420, -7*Row);
    const FOrderInfo MaxMove = Move(Edge);
    TestTrue(TEXT("A full turn reaches six open hexes"),
        HexSteps(Cells, Edge) == 6 && MaxMove.Cost == 6 && MaxMove.Path.Num() == 6
        && IsCellRoute(MaxMove, Cells, Origin));
    TestTrue(TEXT("The grid keeps distant cells available for previews beyond the budget"),
        HexSteps(Cells, Beyond) > 6 && !Move(Beyond).bValid);

    Game.Order(EOrder::Pack);
    TestEqual(TEXT("Hide movement while in inventory"), Game.MovementGrid().Num(), 0);
    Game.ClosePack();
    TestTrue(TEXT("Opening inventory reduces the affordable range by two hexes"),
        Move(Origin + West*4).bValid && !Move(Origin + West*5).bValid);
    const FVector2D First = Origin + West;
    TestTrue(TEXT("Committing one step hides the grid during playback"),
        Game.WalkTo(First + FVector2D(12, 14)) && Game.AP == 3 && Game.MovementGrid().Num() == 0);
    Game.Step(1.f, FVector2D::ZeroVector, false);
    const TArray<FHexCell> Updated = Game.MovementGrid();
    TestTrue(TEXT("Distances refresh after movement while the same world centres remain"),
        Game.Hero.Position.Equals(First, .1f) && HexSteps(Updated, First) == 0
        && HexSteps(Updated, Origin) == 1 && HexSteps(Updated, Edge) == 5);
    TestTrue(TEXT("With no AP left, even a legal adjacent hex is unaffordable"),
        Game.Order(EOrder::Shot, 0) && Game.AP == 0 && HexSteps(Game.MovementGrid(), Origin) == 1
        && !Game.WalkTo(Origin) && !Game.bWalking);
    Game.Order(EOrder::EndTurn);
    TestEqual(TEXT("Hide movement during crawler turns"), Game.MovementGrid().Num(), 0);
    Game.Step(8.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("The new turn restores the range after enemy movement"),
        Game.AP == 6 && HexSteps(Game.MovementGrid(), First) == 0 && Move(Edge).bValid);

    // Put an injured crawler directly on the shortest route, with another enemy
    // still alive so taking the first one down does not end the tactical turn.
    Game.BeginChapter();
    Game.Enemies[0].Position = First + FVector2D(8, 11);
    Game.Enemies[0].Health = 1;
    Game.Order(EOrder::Engage);
    const FVector2D Behind = Origin + West*2;
    const FOrderInfo Detour = Move(Behind);
    const TArray<FHexCell> Occupied = Game.MovementGrid();
    TestTrue(TEXT("Engagement snaps to a nearby open hex and forces a detour"),
        Game.Enemies[0].Position.Equals(First, .1f) && HexSteps(Occupied, First) == INDEX_NONE
        && Detour.Cost > 2 && Detour.Cost == HexSteps(Occupied, Behind)
        && IsCellRoute(Detour, Occupied, Origin));
    TestTrue(TEXT("Defeating one crawler immediately frees the direct route"),
        Game.Order(EOrder::Strike, 0) && HexSteps(Game.MovementGrid(), First) == 1
        && Move(Behind).bValid && Move(Behind).Cost == 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTacticalAttackRangeTest, "Fallouch.Chapter.AttackRange",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FTacticalAttackRangeTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game = CloseQuarters();
    const FVector2D Origin = Game.Hero.Position;
    const int32 Seed = Game.RollSeed;
    const auto Check = [this, &Game](const TCHAR* Description, FVector2D Point, int32 Steps, bool bShot, bool bStrike)
    {
        const auto Cells = Game.MovementGrid();
        const FHexCell* Cell = Cells.FindByPredicate([Point](const FHexCell& C) { return C.Center.Equals(Point, .1f); });
        if (!TestNotNull(Description, Cell)) return;
        TestEqual(Description, Cell->Steps, Steps);
        TestTrue(Description, Game.CanAttackAfterMove(*Cell, EOrder::Shot) == bShot
            && Game.CanAttackAfterMove(*Cell, EOrder::Strike) == bStrike);
        if (!Steps) return;

        // Resolve the same walk in a copy and compare with the actual attack menu on arrival.
        FCaveEncounter Trial = Game;
        if (!TestTrue(TEXT("The previewed destination is reachable"), Trial.WalkTo(Cell->Center))) return;
        Trial.Step(3.f, FVector2D::ZeroVector, false);
        TestTrue(Description, Trial.Hero.Position.Equals(Cell->Center, .1f)
            && Trial.Quote(EOrder::Shot).bValid == bShot && Trial.Quote(EOrder::Strike).bValid == bStrike);
    };

    // The crawler occupies the first eastern hex. To stand behind it costs three AP.
    const FVector2D Behind = Origin + FVector2D(240, 0);
    Check(TEXT("The miner's own cell is never a move-and-attack destination"), Origin, 0, false, false);
    Check(TEXT("One step away from the crawler leaves only a ranged attack"), Origin - FVector2D(120, 0), 1, true, false);
    Check(TEXT("Three steps plus a shot fit exactly"), Behind, 3, true, true);
    TestTrue(TEXT("Previews leave the miner, target, AP, ammunition and roll untouched"),
        Game.Hero.Position.Equals(Origin) && !Game.bWalking && Game.LastTarget == INDEX_NONE
        && Game.Enemies[0].Health == 3 && Game.AP == 6 && Game.Magazine == 6 && Game.RollSeed == Seed);
    Game.AP = 5;
    Check(TEXT("Three steps plus a strike fit exactly"), Behind, 3, false, true);
    Game.AP = 4;
    Check(TEXT("A detour can consume the points needed for either attack"), Behind, 3, false, false);
    Game.AP = 6;
    Game.Magazine = 0;
    Check(TEXT("Spare rivets alone do not enable a shot"), Behind, 3, false, true);

    Game.BeginChapter();
    Game.Enemies[0].Position = Origin + FVector2D(720, 0);
    const FVector2D BlindSpot = Origin + Tactics::HexOffset(FIntPoint(2, -2));
    Game.Enemies[1].Position = BlindSpot - FVector2D(120, 0);
    Game.Enemies[1].Health = 0;
    Game.Order(EOrder::Engage);
    TestTrue(TEXT("The far crawler is visible from the starting cell"), Game.Quote(EOrder::Shot, 0).bValid);
    Check(TEXT("The pillar blocks the far crawler after moving and the adjacent shell is dead"),
        BlindSpot, 2, false, false);
    Game.Enemies[1].Health = FCaveEncounter::EnemyMaxHealth;
    Check(TEXT("One visible living target suffices even with another behind cover"), BlindSpot, 2, true, true);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTacticalTargetPreviewTest, "Fallouch.Chapter.TargetPreview",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FTacticalTargetPreviewTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    Game.BeginChapter();
    const FVector2D Origin = Game.Hero.Position;
    Game.Enemies[0].Position = Origin + FVector2D(720, 0);
    Game.Enemies[1].Position = Origin + Tactics::HexOffset(FIntPoint(0, -1));
    Game.Order(EOrder::Engage);
    const int32 Seed = Game.RollSeed;

    // Zero means the target must be absent. Match by ID regardless of display order.
    const auto Check = [&](const TCHAR* Label, int32 Steps, EOrder Weapon, int32 FarOdds, int32 NearOdds)
    {
        const auto Grid = Game.MovementGrid();
        const FHexCell* Cell = Grid.FindByPredicate([Steps](const FHexCell& C)
            { return C.Axial == FIntPoint(Steps, -Steps); });
        if (!TestNotNull(Label, Cell)) return;
        const auto Preview = Game.AttacksAfterMove(*Cell, Weapon);
        TestEqual(Label, Preview.Num(), int32(FarOdds > 0) + int32(NearOdds > 0));
        FCaveEncounter Trial = Game;
        if (!TestTrue(Label, Trial.WalkTo(Cell->Center))) return;
        Trial.Step(2.f, FVector2D::ZeroVector, false);
        TestTrue(Label, Trial.Hero.Position.Equals(Cell->Center, .1f));
        for (int32 I : {0, 1})
        {
            const int32 Odds = I == 0 ? FarOdds : NearOdds;
            const FOrderInfo* Entry = Preview.FindByPredicate([I](const FOrderInfo& P) { return P.Target == I; });
            const FOrderInfo Actual = Trial.Quote(Weapon, I);
            TestTrue(Label, (Entry != nullptr) == (Odds > 0) && Actual.bValid == (Odds > 0));
            if (Entry) TestTrue(Label, Entry->bValid && Entry->Chance == Odds && Entry->Chance == Actual.Chance
                && Entry->Cost == Actual.Cost && Entry->Cost == (Weapon == EOrder::Shot ? Tactics::Shot : Tactics::Strike));
        }
    };

    // One step grazes the right pillar. A second puts the far crawler behind it.
    TestEqual(TEXT("Only range applies before moving"), Game.Quote(EOrder::Shot, 0).Chance, 70);
    Check(TEXT("Cover and range apply separately to each crawler"), 1, EOrder::Shot, 50, 85);
    Check(TEXT("Only the adjacent crawler can be struck"), 1, EOrder::Strike, 0, 100);
    Check(TEXT("Full cover removes just the obstructed target"), 2, EOrder::Shot, 0, 85);
    TestTrue(TEXT("Hovering neither commits movement nor rolls attacks"), Game.Hero.Position.Equals(Origin)
        && !Game.bWalking && Game.AP == 6 && Game.Magazine == 6 && Game.RollSeed == Seed
        && Game.LastTarget == INDEX_NONE && Game.Enemies[0].Health == 3 && Game.Enemies[1].Health == 3);
    Game.AP = 3;
    Check(TEXT("One step leaves too little AP to shoot"), 1, EOrder::Shot, 0, 0);
    Check(TEXT("One step and one strike fit exactly"), 1, EOrder::Strike, 0, 100);
    Game.AP = 4;
    Game.Enemies[1].Health = 0;
    Check(TEXT("Dead target disappears, living target keeps its odds"), 1, EOrder::Shot, 50, 0);
    Game.Magazine = 0;
    Check(TEXT("No loaded rivets means no targets"), 1, EOrder::Shot, 0, 0);
    return true;
}
#endif
