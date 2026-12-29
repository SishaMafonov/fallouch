#include "CaveTactics.h"
#include "CaveEncounter.h"

namespace
{
    FOrderInfo Decline(const FString& Reason)
    {
        FOrderInfo Info;
        Info.Text = Reason;
        return Info;
    }

    void Price(FOrderInfo& Plan, const FString& Name, int32 Cost, int32 Available)
    {
        Plan.Cost = Cost;
        Plan.bValid = Cost <= Available;
        Plan.Text = Cost ? FString::Printf(TEXT("%s   %d AP"), *Name, Cost) : Name;
        if (!Plan.bValid) Plan.Text += FString::Printf(TEXT("   /   %d left"), Available);
    }
}

void FCaveEncounter::ResetTactics()
{
    FinishFight();
    Magazine = Tactics::Clip;
    Reserve = 12;
    Dressings = 1;
    bAidUsed = bSnareUsed = bPackOpen = bLastMelee = bLastMiss = false;
    RollSeed = 82719;
}

void FCaveEncounter::StartFight()
{
    // Cancel the free exploration route before switching to committed orders.
    CancelWalk();
    Phase = EPhase::Fighting;
    AP = Tactics::MaxAP;
    Round = 1;
    Actor = 0;
    Hero.Stride = 0.f;
    AlignCrawlers();
}

void FCaveEncounter::FinishFight()
{
    Actor = Round = 0;
    AP = Tactics::MaxAP;
    EnemyDelay = 0.f;
    PaidPath.Reset();
    bGuard = false;
    for (FBody& Bug : Enemies) Bug.bSnared = false;
}

FOrderInfo FCaveEncounter::Route(FVector2D Point, float StopDistance) const
{
    FOrderInfo Plan = HexRoute(Hero,Point,StopDistance);
    if (Plan.bValid) Price(Plan,TEXT("Move"),Plan.Cost,AP);
    return Plan;
}

FOrderInfo FCaveEncounter::QuoteUse(EProp Prop) const
{
    if (!bChapter || IsOver() || Busy() || bPackOpen || bRadioOpen || Prop == EProp::None)
        return Decline(TEXT("Cannot interact now."));
    if (Prop == EProp::Exit && Story.NextProp() != EProp::Exit)
        return Decline(TEXT("Exit sealed. ") + Story.Objective());
    if (Prop == EProp::Radio && Story.NextProp() != EProp::Radio)
        return Decline(Story.Call == ECall::None ? TEXT("Radio locked. ") + Story.Objective() : Story.Reply());
    if (Prop == EProp::Switch && Story.Track != ETrack::Unsafe)
        return Decline(TEXT("The track is already safe."));
    if (Prop == EProp::Chest && Story.bTags && !CanFindCache())
        return Decline(bCacheFound ? TEXT("Empty. Tags and dressing recovered.") :
            FString::Printf(TEXT("Tags taken. Return with Fieldcraft 2 to search under the tray (%d/2)."),Profile.Rank(1)));

    FOrderInfo Plan;
    FString Label = ShaftNine::Label(Prop);
    if (Prop == EProp::Chest)
    {
        Label = CanFindCache() ? (Story.bTags ? TEXT("Hidden dressing") : TEXT("Tags + hidden dressing"))
            : TEXT("Tags only");
        Label += FString::Printf(TEXT("   /   Fieldcraft %d%s"),Profile.Rank(1),
            CanFindCache() ? TEXT("") : TEXT("/2 for dressing"));
    }
    if (!IsTactical())
    {
        Price(Plan,Label,0,AP);
        return Plan;
    }
    if (!InReach(Prop))
    {
        Plan = Route(FVector2D(ShaftNine::Anchor(Prop)), Prop == EProp::Rail ? 165.f : 120.f);
        if (!Plan.Path.Num()) return Plan;
    }
    const int32 MoveCost = Plan.Cost;
    const bool bSwitch = Prop == EProp::Switch;
    const int32 UseCost = Tactics::Use - int32(bSwitch && Profile.Rank(0) >= 2);
    if (bSwitch) Label += FString::Printf(TEXT("   /   Rigging %d%s"),Profile.Rank(0),
        UseCost == Tactics::Use ? TEXT("/2 for discount") : TEXT(" saves 1 AP"));
    const FString Detail = MoveCost ? FString::Printf(TEXT("%s  (%d move + %d use)"), *Label,MoveCost,UseCost) : Label;
    Price(Plan,Detail,MoveCost + UseCost,AP);
    return Plan;
}

// Share the actual attack requirements with the grid. A sweep of candidate cells
// needs neither a copy of the encounter nor the formatted hit-chance strings.
const TCHAR* FCaveEncounter::CheckAttack(EOrder Action, FVector2D From, int32& Target, int32& Cost) const
{
    if (Action == EOrder::Shot && Magazine == 0) return TEXT("Magazine empty. Reload or strike.");
    if (Target == INDEX_NONE)
    {
        float Best = MAX_flt;
        for (int32 I=0; I<Enemies.Num(); ++I)
        {
            const float Dist = FVector2D::DistSquared(From,Enemies[I].Position);
            if (Dist < Best && CanHitFrom(From,I)) { Best = Dist; Target = I; }
        }
        if (Target == INDEX_NONE) return TEXT("No visible crawler.");
    }
    else if (!Enemies.IsValidIndex(Target)) return TEXT("No visible crawler.");
    else if (!CanHitFrom(From,Target)) return TEXT("No clear line past cover.");

    if (Action == EOrder::Strike && FVector2D::Distance(From,Enemies[Target].Position) > Tactics::Reach)
        return TEXT("Out of reach. Move closer to strike.");
    Cost = Action == EOrder::Shot ? Tactics::Shot : Action == EOrder::Strike ? Tactics::Strike : SnareCost();
    return nullptr;
}

bool FCaveEncounter::CanAttackAfterMove(const FHexCell& Cell, EOrder Weapon) const
{
    if (!IsPlayerTurn() || Busy() || bPackOpen || bRadioOpen || Cell.Steps <= 0 || Cell.Steps >= AP ||
        (Weapon != EOrder::Shot && Weapon != EOrder::Strike)) return false;
    int32 Target = INDEX_NONE, Cost = 0;
    return !CheckAttack(Weapon,Cell.Center,Target,Cost) && Cost <= AP - Cell.Steps;
}

// Only the hovered movement cell needs per-target odds. Quoting uses the same
// origin for line of sight, range and cover, and never advances the roll stream.
TArray<FOrderInfo> FCaveEncounter::AttacksAfterMove(const FHexCell& Cell, EOrder Weapon) const
{
    TArray<FOrderInfo> Options;
    if (!CanAttackAfterMove(Cell,Weapon)) return Options;
    Options.Reserve(Enemies.Num());
    for (int32 I=0; I<Enemies.Num(); ++I)
    {
        FOrderInfo Option = QuoteAttack(Weapon,Cell.Center,I,AP-Cell.Steps);
        if (Option.bValid) Options.Add(MoveTemp(Option));
    }
    return Options;
}

FOrderInfo FCaveEncounter::QuoteAttack(EOrder Action, FVector2D From, int32 Target, int32 Available) const
{
    int32 Cost = 0;
    if (const TCHAR* Reason = CheckAttack(Action,From,Target,Cost)) return Decline(Reason);
    FOrderInfo Plan;
    Plan.Target = Target;
    const FVector2D Aim = Enemies[Target].Position;
    Plan.Distance = FVector2D::Distance(From,Aim);
    if (Action == EOrder::Shot)
    {
        const bool bFar = Plan.Distance > 450.f;
        const bool bGrazing = !HasPath(From,Aim,28.f);
        Plan.Chance = 85 - (bFar ? 15 : 0) - (bGrazing ? 20 : 0);
        const FString Label = FString::Printf(TEXT("Shoot  %d%%%s%s"),Plan.Chance,
            bFar ? TEXT("  range -15") : TEXT(""), bGrazing ? TEXT("  cover -20") : TEXT(""));
        Price(Plan,Label,Cost,Available);
    }
    else if (Action == EOrder::Strike)
        Price(Plan,TEXT("Strike  100%"),Cost,Available);
    else Price(Plan,TEXT("Snare"),Cost,Available);
    return Plan;
}

FOrderInfo FCaveEncounter::Quote(EOrder Action, int32 Target, FVector2D Point) const
{
    if (!bChapter || IsOver() || bRadioOpen) return Decline(TEXT("No action available."));
    if (Busy()) return Decline(TEXT("Wait for the action to finish."));
    if (bPackOpen && Action != EOrder::Dressing && Action != EOrder::Reload)
        return Decline(TEXT("Close the inventory first."));

    const bool bFight = IsTactical();
    FOrderInfo Plan;
    switch (Action)
    {
    case EOrder::Engage:
        if (bFight || Story.Track != ETrack::Unsafe) return Decline(TEXT("No new fight here."));
        Price(Plan,TEXT("Start combat"),0,AP);
        break;
    case EOrder::Move:
        if (!bFight) return Decline(TEXT("Explore freely."));
        return Route(Point,0.f);
    case EOrder::Shot:
    case EOrder::Strike:
    case EOrder::Snare:
    {
        if (Action == EOrder::Snare && (!bFight || bSnareUsed))
            return Decline(bSnareUsed ? TEXT("Snare already used.") : TEXT("Use a snare during combat."));
        return QuoteAttack(Action,Hero.Position,Target,AP);
    }
    case EOrder::Pack:
        Price(Plan,TEXT("Open inventory"),bFight ? Tactics::Pack : 0,AP);
        break;
    case EOrder::Dressing:
        if (!bPackOpen) return Decline(TEXT("Open inventory to use a dressing."));
        if (Dressings <= 0) return Decline(TEXT("No dressings left."));
        if (Hero.Health >= HeroMaxHealth) return Decline(TEXT("Already at full health."));
        Price(Plan,TEXT("Apply dressing"),bFight ? Tactics::Dressing : 0,AP);
        break;
    case EOrder::Reload:
        if (Magazine == Tactics::Clip) return Decline(TEXT("Magazine already full."));
        if (Reserve <= 0) return Decline(TEXT("No spare rivets."));
        Price(Plan,TEXT("Reload"),bFight ? ReloadCost() : 0,AP);
        break;
    case EOrder::FirstAid:
        if (bAidUsed) return Decline(TEXT("First aid already used this shift."));
        if (Hero.Health >= HeroMaxHealth) return Decline(TEXT("Already at full health."));
        Price(Plan,TEXT("First aid"),bFight ? Tactics::FirstAid : 0,AP);
        break;
    case EOrder::Defend:
        if (!bFight || bGuard) return Decline(bGuard ? TEXT("Already braced.") : TEXT("Brace in combat."));
        Price(Plan,TEXT("Brace"),Tactics::Defend,AP);
        break;
    case EOrder::EndTurn:
        if (!IsPlayerTurn()) return Decline(TEXT("No turn to end."));
        Price(Plan,TEXT("End turn"),0,AP);
        break;
    default: return Decline(TEXT("Unknown action."));
    }
    return Plan;
}

void FCaveEncounter::CommitRoute(const FOrderInfo& Plan, EProp Prop)
{
    PaidPath = Plan.Path;
    Pending = Prop;
    Destination = PaidPath.Last();
    bWalking = true;
}

void FCaveEncounter::ResolveAttack(EOrder Action, const FOrderInfo& Plan)
{
    LastTarget = Plan.Target;
    bLastMelee = Action == EOrder::Strike;
    FBody& Enemy = Enemies[LastTarget];
    Hero.Facing = (Enemy.Position - Hero.Position).GetSafeNormal();
    Hero.Attack = 1.f;
    bLastMiss = false;
    if (!bLastMelee)
    {
        --Magazine;
        FRandomStream Stream(RollSeed);
        bLastMiss = Stream.RandRange(1,100) > Plan.Chance;
        RollSeed = Stream.GetCurrentSeed();
    }
    if (bLastMiss)
    {
        Notify(FString::Printf(TEXT("Missed.  %d%% chance to hit."),Plan.Chance),2.f);
        return;
    }
    if (--Enemy.Health == 0)
    {
        Enemy.Attack = Enemy.Stride = 0.f;
        Enemy.bSnared = false;
    }
    Notify(Enemy.Health ? TEXT("Hit. Crawler lost 1 HP.") : TEXT("Crawler down."),1.6f);
    if (!Enemies.ContainsByPredicate([](const FBody& Body){ return Body.Health > 0; }))
        SecureTrack(ETrack::Cleared);
}

// Every input source revalidates the same quote at commit time, never on hover.
// Animations can only play back actions which have already paid their entire cost.
bool FCaveEncounter::Order(EOrder Action, int32 Target, FVector2D Point)
{
    const FOrderInfo Plan = Quote(Action,Target,Point);
    if (!Plan.bValid)
    {
        if (!Busy()) Notify(Plan.Text,2.4f);
        return false;
    }
    CancelWalk();
    if (!IsTactical() && (Action == EOrder::Engage || Action == EOrder::Shot || Action == EOrder::Strike))
        StartFight();
    AP -= Plan.Cost;
    NoticeTime = 0.f;
    switch (Action)
    {
    case EOrder::Move:
        CommitRoute(Plan,EProp::None);
        break;
    case EOrder::Shot:
    case EOrder::Strike:
        ResolveAttack(Action,Plan);
        break;
    case EOrder::Pack:
        bPackOpen = true;
        break;
    case EOrder::Dressing:
    case EOrder::FirstAid:
    {
        const bool bDressing = Action == EOrder::Dressing;
        if (bDressing) --Dressings;
        else bAidUsed = true;
        const int32 Amount = FMath::Min(HeroMaxHealth-Hero.Health,bDressing ? 40 : AidHealth());
        Hero.Health += Amount;
        Notify(FString::Printf(TEXT("Restored %d HP."), Amount),2.f);
        break;
    }
    case EOrder::Reload:
    {
        const int32 Count = FMath::Min(Tactics::Clip-Magazine,Reserve);
        Magazine += Count;
        Reserve -= Count;
        Notify(FString::Printf(TEXT("Reloaded %d rivets."),Count),1.6f);
        break;
    }
    case EOrder::Snare:
        Enemies[Plan.Target].bSnared = true;
        bSnareUsed = true;
        Notify(TEXT("Snared crawler will miss its next turn."),2.5f);
        break;
    case EOrder::Defend:
        bGuard = true;
        Notify(TEXT("Braced. The next bite deals 10 less damage."),2.5f);
        break;
    case EOrder::EndTurn:
        AdvanceActor();
        break;
    case EOrder::Engage:
        Notify(TEXT("Your turn. Spend AP, then end the turn."),2.4f);
        break;
    }
    return true;
}

void FCaveEncounter::AdvanceActor()
{
    while (++Actor <= Enemies.Num())
    {
        FBody& Next = Enemies[Actor-1];
        if (Next.Health <= 0) continue;
        if (Next.bSnared)
        {
            Next.bSnared = false;
            Notify(TEXT("The snare holds. Crawler skips its turn."),1.4f);
            continue;
        }
        AP = Tactics::MaxAP;
        EnemyDelay = .32f;
        return;
    }
    Actor = 0;
    ++Round;
    AP = Tactics::MaxAP;
    bGuard = false;
    EnemyDelay = 0.f;
}

void FCaveEncounter::AnimateRoute(FBody& Body, float Dt)
{
    float Budget = 465.f * Dt;
    while (PaidPath.Num() && Budget > 0.f)
    {
        const FVector2D Delta = PaidPath[0] - Body.Position;
        const float Travel = FMath::Min(Budget,Delta.Size());
        Body.Stride += Travel * (2.f*PI / 150.f);
        if (!Delta.IsNearlyZero()) Body.Facing = Delta.GetSafeNormal();
        Body.Position += Body.Facing * Travel;
        Budget -= Travel;
        if (!Body.Position.Equals(PaidPath[0],.01f)) break;
        Body.Position = PaidPath[0];
        PaidPath.RemoveAt(0,1,false);
    }
    if (PaidPath.Num()) return;
    Body.Stride = 0.f;
    if (Actor == 0)
    {
        bWalking = false;
        const EProp Prop = Pending;
        Pending = EProp::None;
        if (Prop != EProp::None) ApplyProp(Prop);
        else if (InReach(EProp::Exit)) CheckExit();
    }
    else EnemyDelay = .14f;
}

void FCaveEncounter::PlanCrawler(FBody& Body)
{
    const FVector2D ToHero = Hero.Position - Body.Position;
    if (ToHero.SizeSquared() <= FMath::Square(136.f) && HasPath(Body.Position,Hero.Position,0.f))
    {
        if (AP < 3)
        {
            AdvanceActor();
            return;
        }
        AP -= 3;
        Body.Facing = ToHero.GetSafeNormal();
        Body.Attack = 1.f;
        const int32 Damage = bGuard ? 5 : 15;
        bGuard = false;
        Hero.Health = FMath::Max(0,Hero.Health-Damage);
        Notify(FString::Printf(TEXT("Crawler bite   -%d HP"),Damage),1.25f);
        EnemyDelay = .47f;
        if (!Hero.Health)
        {
            Phase = EPhase::Lost;
            FinishFight();
            NoticeTime = 0.f;
        }
        return;
    }

    // Path to an unoccupied cell within bite range using the same 1 AP edges.
    const FOrderInfo Approach = HexRoute(Body,Hero.Position,136.f);
    if (!Approach.bValid)
    {
        AdvanceActor();
        return;
    }
    const int32 Count = FMath::Min(AP,Approach.Cost);
    PaidPath.Append(Approach.Path.GetData(),Count);
    AP -= Count;
}

void FCaveEncounter::StepTurn(float Dt)
{
    if (PaidPath.Num())
    {
        AnimateRoute(Actor == 0 ? Hero : Enemies[Actor-1],Dt);
        return;
    }
    if (Actor == 0) return;
    EnemyDelay -= Dt;
    if (EnemyDelay > 0.f) return;
    if (!AP) AdvanceActor();
    else PlanCrawler(Enemies[Actor-1]);
}
