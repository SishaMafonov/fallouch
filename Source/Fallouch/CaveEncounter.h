#pragma once

#include "CoreMinimal.h"

// Coordinates on the cave floor in centimetres. X goes right, Y goes towards the camera.
struct FCaveEncounter
{
    enum class EPhase { Ready, Fighting, Cleared, Won, Lost };

    struct FBody
    {
        FVector2D Position = FVector2D::ZeroVector;
        FVector2D Facing = FVector2D(0, -1);
        float Stride = 0.f;
        float Attack = 0.f;
        int32 Health = 0;
        float Death = 0.f;
        float Cooldown = 0.f;
    };

    struct FPillar
    {
        FVector2D Position;
        float Radius;
    };

    static constexpr int32 HeroMaxHealth = 100;
    static constexpr int32 EnemyMaxHealth = 3;
    static constexpr float FireInterval = .48f;

    FCaveEncounter() { Reset(); }

    void Reset();
    void Step(float Seconds, FVector2D Move, bool bFireNearest);
    bool WalkTo(FVector2D Point);
    bool CanHit(int32 TargetIndex) const;
    void Shoot(int32 TargetIndex);

    EPhase Phase;
    FBody Hero;
    TArray<FBody> Enemies;
    FVector2D Exit = FVector2D(260, -650);
    TArray<FPillar> Pillars = { { {-390, -105}, 93.f }, { {440, 150}, 78.f } };
    bool bWalking;
    FVector2D Destination;
    int32 LastTarget;

private:
    bool IsOver() const { return Phase == EPhase::Won || Phase == EPhase::Lost; }
    FVector2D Constrain(FVector2D Point, float Radius) const;
    bool HasPath(FVector2D From, FVector2D To, float Radius) const;
    FVector2D NextWaypoint(FVector2D From, FVector2D To, float Radius) const;
    void MoveHero(float Dt, FVector2D Direction);
    void FireNearest();
    void Pursue(FBody& Enemy, float Dt);
};
