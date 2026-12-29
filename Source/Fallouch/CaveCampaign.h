#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CaveEncounter.h"
#include "CaveCampaign.generated.h"

// Named crew and crawler records survive changes in presentation order.
USTRUCT()
struct FShaftBodySave
{
    GENERATED_BODY()

    UPROPERTY() FVector2D Position = FVector2D::ZeroVector;
    UPROPERTY() FVector2D Facing = FVector2D::ZeroVector;
    UPROPERTY() int32 Health = 0;
    UPROPERTY() float Cooldown = 0.f;
    UPROPERTY() float Attack = 0.f;
    UPROPERTY() float Death = 0.f;
};

UCLASS()
class UShaftSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 Version = 0;
    UPROPERTY() FName Location;
    UPROPERTY() FShaftBodySave Miner;
    UPROPERTY() FShaftBodySave WestCrawler;
    UPROPERTY() FShaftBodySave EastCrawler;
    UPROPERTY() bool bHostile = false;
    UPROPERTY() bool bSignal = false;
    UPROPERTY() bool bShiftTags = false;
    UPROPERTY() FName Track;
    UPROPERTY() FName Channel;
    UPROPERTY() TSet<FName> Claims;
    UPROPERTY() TArray<uint8> RetryBytes;

    // Schema 2 only captures decisions on the miner's turn. No actor index
    // or in-flight animation is needed to reconstruct the next legal move.
    UPROPERTY() int32 AP = -1;
    UPROPERTY() int32 Round = -1;
    UPROPERTY() int32 Magazine = -1;
    UPROPERTY() int32 Reserve = -1;
    UPROPERTY() int32 Dressings = -1;
    UPROPERTY() int32 RollSeed = 0;
    UPROPERTY() bool bGuard = false;
    UPROPERTY() bool bPackOpen = false;
    UPROPERTY() bool bAidUsed = false;
    UPROPERTY() bool bSnareUsed = false;
    UPROPERTY() bool bWestSnared = false;
    UPROPERTY() bool bEastSnared = false;

    // Schema 3 keeps initial ranks separate from purchases. Claims determine
    // available credit, while cache and radio outcomes are historical facts.
    UPROPERTY() int32 Background = -1;
    UPROPERTY() TArray<int32> Initial;
    UPROPERTY() TArray<int32> Trained;
    UPROPERTY() bool bQuickReload = false;
    UPROPERTY() bool bCacheFound = false;
    UPROPERTY() int32 PrivateSupport = 0;

    void Capture(const FCaveEncounter& Game);
    bool Restore(FCaveEncounter& Game) const;
};

UCLASS()
class UCaveCampaign : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    // The safe retry point is distinct from the explicit save and final handoff.
    FCaveEncounter RetryPoint;
    void Begin(FCaveEncounter& Game);
    bool HasManual() const;
    bool Write(const FCaveEncounter& Game, bool bManual, FString& Message);
    bool Read(FCaveEncounter& Game, bool bManual, FString& Message);

    static bool SaveSlot(const FCaveEncounter& Game, const FString& Slot, FString& Message,
        const FCaveEncounter* SafePoint = nullptr);
    static bool LoadSlot(FCaveEncounter& Game, const FString& Slot, FString& Message,
        FCaveEncounter* SafePoint = nullptr);
private:
    FString SlotName(bool bManual) const;
};
