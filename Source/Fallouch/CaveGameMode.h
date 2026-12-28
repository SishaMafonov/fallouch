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

    void PointAt(const FVector& Origin, const FVector& Ray, bool bClick);

    FCaveEncounter Game;
    int32 Hover = INDEX_NONE;
    float Hurt = 0.f;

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

    FCaveMesh Geometry;
    float PoseTimer = 0.f;

    void HandleMouse(APlayerController& PC);
    void PoseCharacters();
};

UCLASS()
class ACaveHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
