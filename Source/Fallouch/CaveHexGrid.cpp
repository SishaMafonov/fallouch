#include "CaveEncounter.h"

namespace
{
    // Point-up hexagons in the cave's XY plane. Advancing one row shifts X by half a cell.
    constexpr float RowPitch = Tactics::Pace * .8660254037844386f;
    const FIntPoint Neighbors[] = { {1,0}, {0,1}, {-1,1}, {-1,0}, {0,-1}, {1,-1} };

    FIntPoint Nearest(FVector2D Offset)
    {
        // Compare the closest center on either side of the cursor. A blocked hex
        // is still the target; never slide an invalid click onto another one.
        const int32 Floor = FMath::FloorToInt(Offset.Y / RowPitch);
        float Best = MAX_flt;
        FIntPoint Result(0,0);
        for (int32 Row = Floor; Row <= Floor + 1; ++Row)
        {
            FIntPoint Cell(FMath::RoundToInt(Offset.X / Tactics::Pace - .5f*Row),Row);
            const float D = FVector2D::DistSquared(Offset,Tactics::HexOffset(Cell));
            if (D < Best)
            {
                Result = Cell;
                Best = D;
            }
        }
        return Result;
    }
}

FVector2D Tactics::HexOffset(FIntPoint Cell)
{
    return FVector2D((Cell.X + .5f*Cell.Y)*Pace, Cell.Y*RowPitch);
}

void FCaveEncounter::AlignCrawlers()
{
    // Never move the miner on entry. The current miner center is also a valid
    // lattice origin after every paid move, so a save needs no separate board.
    TArray<FIntPoint, TInlineAllocator<3>> Taken;
    Taken.Add(FIntPoint(0,0));
    for (FBody& Bug : Enemies)
    {
        if (Bug.Health <= 0) continue;
        const FVector2D Offset = Bug.Position - Hero.Position;
        const FIntPoint Closest = Nearest(Offset);
        FIntPoint Selected = Closest;
        float Best = MAX_flt;
        // Room edges, pillars or a second actor may rule out the nearest tile.
        for (int32 Y = -3; Y <= 3; ++Y)
        for (int32 X = -3; X <= 3; ++X)
        {
            const FIntPoint Candidate = Closest + FIntPoint(X,Y);
            if (Taken.Contains(Candidate)) continue;
            const FVector2D At = Hero.Position + Tactics::HexOffset(Candidate);
            const float D = FVector2D::DistSquared(At,Bug.Position);
            if (D >= Best || !Constrain(At,68.f).Equals(At,.01f)) continue;
            Best = D;
            Selected = Candidate;
        }
        if (Best == MAX_flt) continue;
        Taken.Add(Selected);
        const FVector2D At = Hero.Position + Tactics::HexOffset(Selected);
        if (!Bug.Position.Equals(At,.01f)) Bug.Position = At;
    }
}

TArray<FHexCell> FCaveEncounter::MovementGrid() const
{
    if (!IsPlayerTurn() || Busy() || bPackOpen || bRadioOpen) return {};
    return FloodHexes(Hero);
}

TArray<FHexCell> FCaveEncounter::FloodHexes(const FBody& Mover) const
{
    // Breadth-first traversal is optimal because every legal edge costs exactly one AP.
    // Continue beyond AP so an unaffordable preview can show the full price of the detour.
    TArray<FHexCell> Cells;
    Cells.Reserve(192);
    TSet<FIntPoint> Visited;
    Visited.Reserve(256);
    Visited.Add(FIntPoint(0,0));
    Cells.Add(FHexCell{FIntPoint(0,0),Mover.Position,0,INDEX_NONE});
    const float Radius = &Mover == &Hero ? 40.f : 68.f;
    auto Occupied = [this,&Mover](FVector2D Center)
    {
        const auto Blocks = [&Mover,Center](const FBody& Other)
        {
            return &Other != &Mover && Other.Health > 0 &&
                FVector2D::DistSquared(Center,Other.Position) < FMath::Square(Tactics::Pace-.01f);
        };
        return Blocks(Hero) || Enemies.ContainsByPredicate(Blocks);
    };

    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        const FHexCell From = Cells[Index];
        for (FIntPoint Delta : Neighbors)
        {
            const FIntPoint Next = From.Axial + Delta;
            if (Visited.Contains(Next)) continue;
            const FVector2D Center = Mover.Position + Tactics::HexOffset(Next);
            if (!Constrain(Center,Radius).Equals(Center,.01f) || Occupied(Center))
            {
                Visited.Add(Next);
                continue;
            }
            // A legal center can still have a blocked incoming edge. Another
            // direction may reach it, so do not mark it visited on edge failure.
            if (!HasPath(From.Center,Center,Radius)) continue;
            Visited.Add(Next);
            Cells.Add(FHexCell{Next,Center,From.Steps+1,Index});
        }
    }
    return Cells;
}

FOrderInfo FCaveEncounter::HexRoute(const FBody& Mover, FVector2D Point, float StopDistance) const
{
    FOrderInfo Plan;
    if (Point.ContainsNaN() || FMath::Abs(Point.X) > 1024.f || FMath::Abs(Point.Y) > 1024.f)
    {
        Plan.Text = TEXT("Outside the combat grid.");
        return Plan;
    }
    const FIntPoint Target = Nearest(Point - Mover.Position);
    const TArray<FHexCell> Cells = FloodHexes(Mover);
    int32 Goal = INDEX_NONE;
    float Best = MAX_flt;
    for (int32 I=0; I<Cells.Num(); ++I)
    {
        const FHexCell& Cell = Cells[I];
        if (Goal != INDEX_NONE && Cell.Steps > Cells[Goal].Steps) break;
        if (StopDistance == 0.f)
        {
            if (Cell.Axial != Target) continue;
            Goal = I;
            break;
        }
        // Approach a fixture or the miner only as far as necessary. Prefer the
        // closest usable tile when several approach tiles cost the same.
        const float D = FVector2D::DistSquared(Cell.Center,Point);
        if (D < Best && D <= FMath::Square(StopDistance+.01f) && HasPath(Cell.Center,Point,0.f))
        {
            Goal = I;
            Best = D;
        }
    }
    if (Goal == INDEX_NONE || Goal == 0)
    {
        Plan.Text = Goal == 0 ? TEXT("Already here.") : TEXT("No clear route to this hex.");
        return Plan;
    }
    Plan.Cost = Cells[Goal].Steps;
    Plan.Distance = Tactics::Pace * Plan.Cost;
    Plan.Path.SetNumUninitialized(Plan.Cost);
    for (int32 I = Goal; I > 0; I = Cells[I].Parent)
        Plan.Path[Cells[I].Steps-1] = Cells[I].Center;
    Plan.bValid = true;
    return Plan;
}
