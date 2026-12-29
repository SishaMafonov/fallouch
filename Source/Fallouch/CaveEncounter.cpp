#include "CaveEncounter.h"

namespace
{
    constexpr float MinerRadius = 40.f;
    constexpr float CrawlerRadius = 68.f;
    constexpr float BiteRange = 136.f;

    void AdvanceTimers(FCaveEncounter::FBody& Body, float Dt)
    {
        Body.Attack = FMath::Max(0.f, Body.Attack - Dt * 4.f);
        Body.Cooldown = FMath::Max(0.f, Body.Cooldown - Dt);
        if (Body.Health <= 0)
        {
            Body.Death = FMath::Min(1.f, Body.Death + Dt * 2.f);
        }
    }

    void MoveBody(FCaveEncounter::FBody& Body, FVector2D Next)
    {
        const FVector2D Delta = Next - Body.Position;
        Body.Position = Next;
        if (Delta.IsNearlyZero(.01f))
        {
            Body.Stride = 0.f;
            return;
        }

        Body.Stride += Delta.Size() * (2.f * PI / 150.f);
        if (Body.Attack <= 0.f)
        {
            Body.Facing = Delta.GetSafeNormal();
        }
    }
}

void FCaveEncounter::Reset()
{
    Hero = FBody();
    Hero.Position = FVector2D(10, 300);
    Hero.Facing = FVector2D(-.6f, -.8f);
    Hero.Health = HeroMaxHealth;

    Enemies.Reset();
    for (FVector2D Start : { FVector2D(-185, -240), FVector2D(295, -130) })
    {
        FBody& Enemy = Enemies.AddDefaulted_GetRef();
        Enemy.Position = Start;
        Enemy.Facing = (Hero.Position - Start).GetSafeNormal();
        Enemy.Health = EnemyMaxHealth;
    }

    Phase = EPhase::Ready;
    ResetTactics();
    LastTarget = INDEX_NONE;
    bChapter = false;
    Profile = FCrewProfile();
    bCacheFound = false;
    Story = FCampaignState();
    bRadioOpen = false;
    bRetreating = false;
    SignalTaps = 0;
    Notice.Reset();
    NoticeTime = 0.f;
    CancelWalk();
}

FVector2D FCaveEncounter::Constrain(FVector2D Point, float Radius) const
{
    Point.X = FMath::Clamp(Point.X, Radius - 825.f, 825.f - Radius);
    Point.Y = FMath::Clamp(Point.Y, Radius - 690.f, 690.f - Radius);
    const float Excess = FMath::Abs(Point.X) + FMath::Abs(Point.Y) - 1280.f + Radius * 1.414214f;
    if (Excess > 0.f)
    {
        Point -= FVector2D(FMath::Sign(Point.X), FMath::Sign(Point.Y)) * (Excess * .5f);
    }

    for (const FPillar& Pillar : Pillars)
    {
        const FVector2D Offset = Point - Pillar.Position;
        const float Clearance = Radius + Pillar.Radius;
        if (Offset.SizeSquared() < FMath::Square(Clearance))
        {
            const FVector2D Normal = Offset.IsNearlyZero() ? FVector2D(0, 1) : Offset.GetSafeNormal();
            Point = Pillar.Position + Normal * Clearance;
        }
    }
    return Point;
}

bool FCaveEncounter::HasPath(FVector2D From, FVector2D To, float Radius) const
{
    const FVector2D Segment = To - From;
    const float LengthSq = FMath::Max(Segment.SizeSquared(), SMALL_NUMBER);
    for (const FPillar& Pillar : Pillars)
    {
        const float Along = FVector2D::DotProduct(Pillar.Position - From, Segment);
        const float T = FMath::Clamp(Along / LengthSq, 0.f, 1.f);
        const float DistanceSq = FVector2D::DistSquared(Pillar.Position, From + Segment * T);
        if (DistanceSq < FMath::Square(Pillar.Radius + Radius - .01f))
        {
            return false;
        }
    }
    return true;
}

FVector2D FCaveEncounter::NextWaypoint(FVector2D From, FVector2D To, float Radius) const
{
    if (HasPath(From, To, Radius))
    {
        return To;
    }

    // A small visibility graph. Each octagon's sides clear its pillar even for a crawler.
    struct FNode
    {
        FVector2D Point;
        float Cost = MAX_flt;
        int32 Next = INDEX_NONE;
        bool bVisited = false;
    };
    TArray<FNode, TInlineAllocator<18>> Nodes;
    Nodes.Add(FNode{From});
    Nodes.Add(FNode{To, 0.f});
    for (const FPillar& Pillar : Pillars)
    {
        const FVector2D Offset(Pillar.Radius + Radius + 18.f, 0);
        for (int32 Side = 0; Side < 8; ++Side)
        {
            Nodes.Add(FNode{Pillar.Position + Offset.GetRotated(Side * 45.f)});
        }
    }

    // Search backwards from the goal so the start's next hop is available directly.
    for (;;)
    {
        int32 Best = INDEX_NONE;
        for (int32 I = 0; I < Nodes.Num(); ++I)
        {
            if (!Nodes[I].bVisited && Nodes[I].Cost < (Best == INDEX_NONE ? MAX_flt : Nodes[Best].Cost))
            {
                Best = I;
            }
        }
        if (Best == INDEX_NONE)
        {
            return From;
        }
        if (Best == 0)
        {
            return Nodes[Nodes[0].Next].Point;
        }
        FNode& Current = Nodes[Best];
        Current.bVisited = true;
        for (FNode& Node : Nodes)
        {
            const float Cost = Current.Cost + FVector2D::Distance(Current.Point, Node.Point);
            if (!Node.bVisited && Cost < Node.Cost && HasPath(Current.Point, Node.Point, Radius))
            {
                Node.Cost = Cost;
                Node.Next = Best;
            }
        }
    }
}

bool FCaveEncounter::WalkTo(FVector2D Point)
{
    if (IsTactical()) return Order(EOrder::Move, INDEX_NONE, Point);
    if (IsOver() || bRadioOpen || bPackOpen || bRetreating)
    {
        return false;
    }
    Pending = EProp::None;
    Destination = Constrain(Point, MinerRadius);
    bWalking = !Hero.Position.Equals(Destination, 1.f);
    return bWalking;
}

void FCaveEncounter::MoveHero(float Dt, FVector2D Direction)
{
    const float StepSize = 320.f * Dt;
    FVector2D Next = Hero.Position;
    if (!Direction.IsZero())
    {
        CancelWalk();
        Next = Constrain(Hero.Position + Direction * StepSize, MinerRadius);
    }
    else if (bWalking)
    {
        const FVector2D Delta = NextWaypoint(Hero.Position, Destination, MinerRadius) - Hero.Position;
        Next += Delta.GetSafeNormal() * FMath::Min(Delta.Size(), StepSize);
        bWalking = !Next.Equals(Destination, 1.f);
    }
    MoveBody(Hero, Next);
    if (Phase == EPhase::Ready && !bRetreating
        && (bChapter ? Hero.Position.Y <= ShaftNine::DangerY : Hero.Stride > 0.f))
    {
        if (bChapter)
        {
            StartFight();
            Notify(TEXT("Over the line! Your turn. Fight or use the siding switch."));
        }
        else Phase = EPhase::Fighting;
    }
}

bool FCaveEncounter::CanHit(int32 TargetIndex) const
{
    return CanHitFrom(Hero.Position,TargetIndex);
}

bool FCaveEncounter::CanHitFrom(FVector2D From, int32 TargetIndex) const
{
    return !IsOver() && !bRadioOpen && !bRetreating && Story.Track != ETrack::Diverted
        && Enemies.IsValidIndex(TargetIndex) && Enemies[TargetIndex].Health > 0
        && HasPath(From, Enemies[TargetIndex].Position, 0.f);
}

void FCaveEncounter::Shoot(int32 TargetIndex)
{
    if (bChapter)
    {
        Order(EOrder::Shot,TargetIndex);
        return;
    }
    if (Hero.Cooldown > 0.f || !CanHit(TargetIndex))
    {
        return;
    }

    LastTarget = TargetIndex;
    FBody& Enemy = Enemies[TargetIndex];
    Hero.Facing = (Enemy.Position - Hero.Position).GetSafeNormal();
    Hero.Attack = 1.f;
    Hero.Cooldown = FireInterval;
    if (--Enemy.Health == 0)
    {
        Enemy.Stride = 0.f;
        Enemy.Attack = 0.f;
    }
    const bool bRemaining = Enemies.ContainsByPredicate([](const FBody& Body) { return Body.Health > 0; });
    Phase = bRemaining ? EPhase::Fighting : EPhase::Cleared;
}

void FCaveEncounter::FireNearest()
{
    int32 Nearest = INDEX_NONE;
    float BestDistanceSq = MAX_flt;
    for (int32 I = 0; I < Enemies.Num(); ++I)
    {
        const float DistanceSq = FVector2D::DistSquared(Hero.Position, Enemies[I].Position);
        if (DistanceSq < BestDistanceSq && CanHit(I))
        {
            BestDistanceSq = DistanceSq;
            Nearest = I;
        }
    }
    Shoot(Nearest);
}

void FCaveEncounter::Pursue(FBody& Enemy, float Dt)
{
    const FVector2D ToHero = Hero.Position - Enemy.Position;
    FVector2D Next = Enemy.Position;
    if (ToHero.SizeSquared() > FMath::Square(BiteRange))
    {
        const FVector2D Goal = Constrain(Hero.Position, CrawlerRadius);
        const FVector2D Delta = NextWaypoint(Next, Goal, CrawlerRadius) - Next;
        Next += Delta.GetSafeNormal() * FMath::Min(Delta.Size(), 135.f * Dt);
    }
    else
    {
        Enemy.Facing = ToHero.GetSafeNormal();
        if (Enemy.Cooldown <= 0.f && HasPath(Enemy.Position, Hero.Position, 0.f))
        {
            Enemy.Attack = 1.f;
            Enemy.Cooldown = 1.45f;
            Hero.Health = FMath::Max(0, Hero.Health - 15);
        }
        if (ToHero.SizeSquared() < FMath::Square(MinerRadius + CrawlerRadius))
        {
            Next = Hero.Position - Enemy.Facing * (MinerRadius + CrawlerRadius);
        }
    }

    // Separate the two shells when both approach the miner from the same side.
    for (const FBody& Other : Enemies)
    {
        if (&Enemy != &Other && Other.Health > 0)
        {
            const FVector2D Away = Next - Other.Position;
            Next += Away.GetSafeNormal() * FMath::Max(0.f, CrawlerRadius - Away.Size() * .5f);
        }
    }
    MoveBody(Enemy, Constrain(Next, CrawlerRadius));
}

bool FCaveEncounter::HiddenInSiding(const FBody& Enemy) const
{
    return Enemy.Health > 0 && (Story.Track == ETrack::Diverted
        || (bRetreating && Enemy.Position.Equals(ShaftNine::Siding(), 1.f)));
}

void FCaveEncounter::Retreat(float Dt)
{
    // Turn north between the posts instead of cutting through the west post.
    const FVector2D Approach(ShaftNine::Siding().X, -218.f);
    bool bAllInside = true;
    for (FBody& Enemy : Enemies)
    {
        if (Enemy.Health <= 0 || HiddenInSiding(Enemy)) continue;
        const bool bAligned = FMath::IsNearlyEqual(Enemy.Position.X, Approach.X, 1.f)
            && Enemy.Position.Y <= Approach.Y + 1.f;
        const FVector2D Goal = bAligned ? ShaftNine::Siding() : Approach;
        const FVector2D Delta = NextWaypoint(Enemy.Position, Goal, CrawlerRadius) - Enemy.Position;
        const float Travel = FMath::Min(Delta.Size(), 320.f * Dt);
        MoveBody(Enemy, Enemy.Position + Delta.GetSafeNormal() * Travel);
        if (!HiddenInSiding(Enemy)) bAllInside = false;
    }
    if (bAllInside)
    {
        bRetreating = false;
        SecureTrack(ETrack::Diverted);
    }
}

void FCaveEncounter::Step(float Seconds, FVector2D Move, bool bFireNearest)
{
    // Short steps keep movement and cooldowns consistent across frame hitches.
    const int32 Count = FMath::CeilToInt(Seconds * 30.f);
    if (Count <= 0)
    {
        return;
    }
    const float Dt = Seconds / Count;
    Move.Normalize();
    for (int32 I = 0; I < Count; ++I)
    {
        if (bRadioOpen || bPackOpen) return;
        NoticeTime = FMath::Max(0.f, NoticeTime - Dt);
        AdvanceTimers(Hero, Dt);
        for (FBody& Enemy : Enemies)
        {
            AdvanceTimers(Enemy, Dt);
        }
        if (IsOver())
        {
            continue;
        }

        if (IsTactical())
        {
            StepTurn(Dt);
            continue;
        }
        if (bRetreating)
        {
            Retreat(Dt);
            continue;
        }
        const bool bAtExit = bChapter && InReach(EProp::Exit);
        MoveHero(Dt, Move);
        if (IsTactical()) continue;
        if (Pending != EProp::None && InReach(Pending))
        {
            Interact(Pending);
            if (bRadioOpen || IsOver()) return;
        }
        if (!bChapter && bFireNearest && Hero.Cooldown <= 0.f && Phase != EPhase::Cleared)
        {
            FireNearest();
        }
        if (!bChapter && Phase == EPhase::Fighting)
        {
            for (FBody& Enemy : Enemies)
            {
                if (Enemy.Health > 0)
                {
                    Pursue(Enemy, Dt);
                }
            }
            if (Hero.Health == 0)
            {
                Phase = EPhase::Lost;
                CancelWalk();
                Hero.Stride = 0.f;
                for (FBody& Enemy : Enemies)
                {
                    Enemy.Stride = 0.f;
                }
            }
        }
        if (bChapter && !bAtExit && !IsOver() && InReach(EProp::Exit))
        {
            CheckExit();
        }
        else if (!bChapter && Phase == EPhase::Cleared && InReach(EProp::Exit))
        {
            CheckExit();
        }
    }
}
