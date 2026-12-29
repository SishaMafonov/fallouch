#include "../CaveEncounter.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../CaveGameMode.h"
#include "../CaveCampaign.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "ProceduralMeshComponent.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCaveMovementTest, "Fallouch.Encounter.Movement",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FCaveMovementTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    const FVector2D Start = Game.Hero.Position;
    const FVector2D EnemyStart = Game.Enemies[0].Position;
    Game.Step(10.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("No attack before input"), Game.Phase == FCaveEncounter::EPhase::Ready);
    TestTrue(TEXT("Beetles wait for the player"), Game.Enemies[0].Position.Equals(EnemyStart));

    Game.WalkTo(Game.Exit);
    Game.Step(.25f, FVector2D(1, 1), false);
    TestFalse(TEXT("WASD cancels the route"), Game.bWalking);
    TestEqual(TEXT("Diagonal motion has normal speed"), FVector2D::Distance(Start, Game.Hero.Position), 80.f, .01f);

    Game.Reset();
    Game.Hero.Position = FVector2D(-690, -192);
    const FVector2D Goal(715, 235);
    Game.WalkTo(Goal);
    bool bSafe = true;
    for (int32 Frame = 0; Frame < 360 && Game.bWalking; ++Frame)
    {
        Game.Step(1.f / 60.f, FVector2D::ZeroVector, false);
        for (const FCaveEncounter::FPillar& Pillar : Game.Pillars)
        {
            bSafe &= FVector2D::Distance(Game.Hero.Position, Pillar.Position) >= Pillar.Radius + 39.9f;
        }
    }
    TestTrue(TEXT("Route detours around both pillars"), bSafe);
    TestTrue(TEXT("Route reaches the requested point"), Game.Hero.Position.Equals(Goal, 1.f));
    Game.WalkTo(FVector2D(5000, 5000));
    TestTrue(TEXT("Clicks beyond the corner stop inside the cave"), Game.Destination.X + Game.Destination.Y < 1280.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCaveCombatTest, "Fallouch.Encounter.Combat",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FCaveCombatTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    Game.Enemies[0].Position = FVector2D(610, 80);
    Game.Enemies[1].Position = FVector2D(-690, 450);
    TestFalse(TEXT("Stone blocks the shot"), Game.CanHit(0));
    Game.Shoot(0);
    TestEqual(TEXT("Blocked shot does no damage"), Game.Enemies[0].Health, Game.EnemyMaxHealth);
    Game.Step(.01f, FVector2D::ZeroVector, true);
    TestEqual(TEXT("Auto aim skips the nearer obscured enemy"), Game.LastTarget, 1);
    Game.Shoot(1);
    TestEqual(TEXT("Gun must cycle before the next shot"), Game.Enemies[1].Health, Game.EnemyMaxHealth - 1);

    Game.Reset();
    Game.Step(5.f, FVector2D::ZeroVector, true);
    TestTrue(TEXT("Holding fire clears the chamber"), Game.Phase == FCaveEncounter::EPhase::Cleared);
    TestEqual(TEXT("Death animation finishes"), Game.Enemies[0].Death, 1.f);
    TestFalse(TEXT("Dead beetles cannot be targeted"), Game.CanHit(1));
    Game.WalkTo(Game.Exit);
    Game.Step(4.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("Walking to the exit wins"), Game.Phase == FCaveEncounter::EPhase::Won);
    TestFalse(TEXT("No movement after victory"), Game.WalkTo(FVector2D::ZeroVector));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCaveRestartTest, "Fallouch.Encounter.Restart",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FCaveRestartTest::RunTest(const FString& Parameters)
{
    FCaveEncounter Game;
    Game.WalkTo(Game.Exit);
    Game.Step(3.5f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("Exit remains locked"), Game.Phase == FCaveEncounter::EPhase::Fighting);
    TestTrue(TEXT("Miner reached the locked exit"), Game.Hero.Position.Equals(Game.Exit, 1.f));
    Game.Step(20.f, FVector2D::ZeroVector, false);
    TestTrue(TEXT("Unopposed pursuit causes defeat"), Game.Phase == FCaveEncounter::EPhase::Lost);
    TestEqual(TEXT("Health stops at zero"), Game.Hero.Health, 0);
    Game.Reset();
    TestTrue(TEXT("Restart returns to safety"), Game.Phase == FCaveEncounter::EPhase::Ready);
    TestEqual(TEXT("Restart restores health"), Game.Hero.Health, Game.HeroMaxHealth);
    TestEqual(TEXT("Restart restores the original two enemies"), Game.Enemies.Num(), 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCaveStageTest, "Fallouch.Game.Stage",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FCaveStageTest::RunTest(const FString& Parameters)
{
    if (!FParse::Param(FCommandLine::Get(), TEXT("FallouchBaseline")))
    {
        AddInfo(TEXT("Use -FallouchBaseline for the original room. See Scripts/TestGame.ps1."));
        return true;
    }
    UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
    ACavePawn* Pawn = PC ? Cast<ACavePawn>(PC->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Shaft Nine spawns the cave pawn"), Pawn))
    {
        return false;
    }
    TestTrue(TEXT("Survey camera"), Pawn->FindComponentByClass<UCameraComponent>()->ProjectionMode == ECameraProjectionMode::Orthographic);
    TestTrue(TEXT("Mouse input enabled"), PC->bShowMouseCursor);
    TestNotNull(TEXT("Game HUD"), Cast<ACaveHUD>(PC->GetHUD()));
    TArray<UProceduralMeshComponent*> Meshes;
    Pawn->GetComponents(Meshes);
    TestEqual(TEXT("Chamber, miner, two crawlers"), Meshes.Num(), 4);
    for (UProceduralMeshComponent* Mesh : Meshes)
    {
        TestNotNull(TEXT("Geometry"), Mesh->GetProcMeshSection(0));
        TestNotNull(TEXT("Cave material"), Mesh->GetMaterial(0));
    }
    // Round-trip a location through the actual orthographic view and action selection.
    auto Click = [PC, Pawn](FVector Point)
    {
        FVector2D Screen;
        FVector Origin, Ray;
        if (PC->ProjectWorldLocationToScreen(Point, Screen) &&
            PC->DeprojectScreenPositionToWorld(Screen.X, Screen.Y, Origin, Ray))
        {
            Pawn->PointAt(Origin, Ray, true);
        }
    };
    const FVector2D Floor(242,364);
    Click(FVector(Floor,0));
    // SceneView truncates the incoming pointer to an integer pixel. Compare in that space.
    FVector2D ExpectedPixel, DestinationPixel;
    const bool bProjected = PC->ProjectWorldLocationToScreen(FVector(Floor,0), ExpectedPixel)
        && PC->ProjectWorldLocationToScreen(FVector(Pawn->Game.Destination,0), DestinationPixel);
    TestTrue(TEXT("Floor click sets a route"), bProjected && Pawn->Game.bWalking);
    if (bProjected)
    {
        TestEqual(TEXT("Destination pixel X"), DestinationPixel.X, FMath::TruncToFloat(ExpectedPixel.X), .1f);
        TestEqual(TEXT("Destination pixel Y"), DestinationPixel.Y, FMath::TruncToFloat(ExpectedPixel.Y), .1f);
    }
    Click(FVector(Pawn->Game.Enemies[0].Position,65));
    TestEqual(TEXT("Crawler click fires at the intended target"), Pawn->Game.LastTarget, 0);
    Pawn->Game.Reset();
    Pawn->Hover = INDEX_NONE;

    if (FParse::Param(FCommandLine::Get(), TEXT("FallouchPreview")))
    {
        // The script launches the chapter in a fresh Unreal process after this room.
        // Send a real save through that boundary, independent of the player's slots.
        FString Transfer;
        FGuid Id;
        if (FParse::Value(FCommandLine::Get(),TEXT("FallouchTransfer="),Transfer) &&
            FGuid::ParseExact(Transfer,EGuidFormats::Digits,Id))
        {
            FCaveEncounter Shift;
            Shift.BeginChapter();
            Shift.Interact(EProp::Rail);
            FString Result;
            TestTrue(TEXT("Write the inspected rail for the next process"),
                UCaveCampaign::SaveSlot(Shift,TEXT("ChapterBoot_") + Id.ToString(),Result));
        }
        FScreenshotRequest::RequestScreenshot(TEXT("ShaftNineBaseline.png"), false, false);
        ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
    }
    // Send synthetic input through the game controller. No desktop input or cursor movement.
    ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([PC]()
    {
        PC->InputKey(EKeys::D, IE_Pressed, 1.f, false);
        PC->InputKey(EKeys::SpaceBar, IE_Pressed, 1.f, false);
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, PC, Pawn]()
    {
        PC->InputKey(EKeys::D, IE_Released, 0.f, false);
        PC->InputKey(EKeys::SpaceBar, IE_Released, 0.f, false);
        TestTrue(TEXT("Move input reaches the miner"), Pawn->Game.Hero.Position.X > 10.f);
        TestTrue(TEXT("Space fires"), Pawn->Game.LastTarget != INDEX_NONE);
        PC->InputKey(EKeys::R, IE_Pressed, 1.f, false);
    }, .28f));
    ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, PC, Pawn]()
    {
        PC->InputKey(EKeys::R, IE_Released, 0.f, false);
        TestTrue(TEXT("Restart key resets the arena"), Pawn->Game.Phase == FCaveEncounter::EPhase::Ready);
    }, .2f));
    return true;
}
#endif
