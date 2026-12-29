#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "CaveEncounter.h"
#include "CaveMesh.h"
#include "CaveGameMode.generated.h"

class UCameraComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UCaveCampaign;

UCLASS()
class ACaveGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACaveGameMode();
};

// The pawn owns the whole diorama. The camera stays put when the miner moves.
UCLASS()
class ACavePawn : public APawn
{
    GENERATED_BODY()
public:
    ACavePawn();
    virtual void BeginPlay() override;
    virtual void PawnClientRestart() override;
    virtual void Tick(float DeltaSeconds) override;

    void PointAt(const FVector& Origin, const FVector& Ray, bool bClick, bool bFloorOnly = false);
    void ActivateUI(int32 Action);
    void NewShift();
    bool ReadPointer(APlayerController& PC, FVector2D& Screen) const;
#if WITH_DEV_AUTOMATION_TESTS
    // Let the rendered gameplay test hover a real tile without moving the system cursor.
    TOptional<FVector2D> TestPointer;
#endif

    FCaveEncounter Game;
    int32 Hover = INDEX_NONE;
    float Hurt = 0.f;
    EProp HoverProp = EProp::None;
    ECall Selection = ECall::None;
    bool bJournal = false;
    // The card owns its preview until the miner confirms a new shift or a training purchase.
    FCrewProfile Draft;
    bool bProfile = false;
    bool bCreating = false;
    bool bUpgradePending = false;
    bool bMelee = false;
    bool bSkills = false;
    FString Preview;
    TArray<FVector2D> PreviewPath;
    bool bCanLoad = false;
    int32 PulseCount = 0;
    float PulseGlow = 0.f;

private:
    UPROPERTY()
    UCameraComponent* Camera;
    UPROPERTY()
    UProceduralMeshComponent* Cave;
    UPROPERTY()
    TArray<UProceduralMeshComponent*> Figures;
    UPROPERTY()
    UMaterialInterface* Pigment;
    UPROPERTY()
    UMaterialInstanceDynamic* Surface;
    UPROPERTY()
    UProceduralMeshComponent* Mechanisms;
    UPROPERTY()
    UCaveCampaign* Campaign;

    FCaveMesh Geometry;
    float PoseTimer = 0.f;
    float NextKnock = .45f;
    float CartProgress = 0.f;
    int32 PropRevision = INDEX_NONE;
    bool bSkipStep = false;
    bool bSaveWhenSafe = false;

    void HandleMouse(APlayerController& PC);
    void ChapterInput(APlayerController& PC);
    void ProfileAction(int32 Action);
    void SyncShift();
    void TickSignal(float Dt);
    void PoseProps();
    void Impact(float Pitch, float Gain);
    void PoseCharacters();
};

UCLASS()
class ACaveHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
