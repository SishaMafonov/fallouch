#pragma once

#include "CoreMinimal.h"
#include "CaveChapter.h"
#include "CaveProfile.h"
#include "CaveTactics.h"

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
        bool bSnared = false;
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
    void BeginChapter();
    void CancelWalk();
    void Interact(EProp Prop);
    void Choose(ECall Channel);
    void Notify(const FString& Text, float Duration = 4.f);
    bool InReach(EProp Prop) const;
    bool HiddenInSiding(const FBody& Enemy) const;
    void Step(float Seconds, FVector2D Move, bool bFireNearest);
    bool WalkTo(FVector2D Point);
    bool CanHit(int32 TargetIndex) const;
    void Shoot(int32 TargetIndex);
    bool IsTactical() const { return bChapter && Phase == EPhase::Fighting; }
    bool IsPlayerTurn() const { return IsTactical() && Actor == 0; }
    bool Busy() const { return bRetreating || (IsTactical() && (Actor != 0 || bWalking)); }
    FOrderInfo Quote(EOrder Action, int32 Target = INDEX_NONE, FVector2D Point = FVector2D::ZeroVector) const;
    bool Order(EOrder Action, int32 Target = INDEX_NONE, FVector2D Point = FVector2D::ZeroVector);
    FOrderInfo QuoteUse(EProp Prop) const;
    int32 ReloadCost() const { return Tactics::Reload - int32(Profile.bQuickReload); }
    int32 SnareCost() const { return Tactics::Snare - int32(Profile.Rank(0) >= 3); }
    int32 AidHealth() const { return Profile.Rank(1) >= 3 ? 40 : 25; }
    bool CanFindCache() const { return !bCacheFound && Profile.Rank(1) >= 2; }
    int32 PrivateCallSupport() const;
    TArray<FHexCell> MovementGrid() const;
    // Cell must come from the current MovementGrid. No movement or roll is performed.
    bool CanAttackAfterMove(const FHexCell& Cell, EOrder Weapon) const;
    TArray<FOrderInfo> AttacksAfterMove(const FHexCell& Cell, EOrder Weapon) const;
    void AlignCrawlers();
    void ClosePack() { bPackOpen = false; }

    int32 AP = Tactics::MaxAP;
    int32 Actor = 0;
    int32 Round = 0;
    int32 Magazine = Tactics::Clip;
    int32 Reserve = 12;
    int32 Dressings = 1;
    bool bGuard = false;
    bool bAidUsed = false;
    bool bSnareUsed = false;
    bool bPackOpen = false;
    bool bLastMelee = false;
    bool bLastMiss = false;
    int32 RollSeed = 82719;

    EPhase Phase;
    FBody Hero;
    TArray<FBody> Enemies;
    FVector2D Exit = FVector2D(260, -650);
    TArray<FPillar> Pillars = { { {-390, -105}, 93.f }, { {440, 150}, 78.f } };
    bool bWalking;
    FVector2D Destination;
    int32 LastTarget;

    bool bChapter = false;
    FCrewProfile Profile;
    bool bCacheFound = false;
    FCampaignState Story;
    EProp Pending = EProp::None;
    bool bRadioOpen = false;
    bool bRetreating = false;
    int32 SignalTaps = 0;
    FString Notice;
    float NoticeTime = 0.f;

private:
    TArray<FVector2D> PaidPath;
    float EnemyDelay = 0.f;
    void StartFight();
    void FinishFight();
    void StepTurn(float Dt);
    void AdvanceActor();
    void ResetTactics();
    void ApplyProp(EProp Prop);
    FOrderInfo Route(FVector2D Point, float StopDistance) const;
    TArray<FHexCell> FloodHexes(const FBody& Mover) const;
    FOrderInfo HexRoute(const FBody& Mover, FVector2D Point, float StopDistance) const;
    void AnimateRoute(FBody& Body, float Dt);
    void PlanCrawler(FBody& Body);
    void CommitRoute(const FOrderInfo& Plan, EProp Prop);
    void ResolveAttack(EOrder Action, const FOrderInfo& Plan);
    bool CanHitFrom(FVector2D From, int32 TargetIndex) const;
    const TCHAR* CheckAttack(EOrder Action, FVector2D From, int32& Target, int32& Cost) const;
    FOrderInfo QuoteAttack(EOrder Action, FVector2D From, int32 Target, int32 Available) const;
    bool IsOver() const { return Phase == EPhase::Won || Phase == EPhase::Lost; }
    FVector2D Constrain(FVector2D Point, float Radius) const;
    bool HasPath(FVector2D From, FVector2D To, float Radius) const;
    FVector2D NextWaypoint(FVector2D From, FVector2D To, float Radius) const;
    void MoveHero(float Dt, FVector2D Direction);
    void FireNearest();
    void Pursue(FBody& Enemy, float Dt);
    void Retreat(float Dt);
    void SecureTrack(ETrack Outcome);
    void CheckExit();
};
