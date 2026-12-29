#include "CaveGameMode.h"
#include "CaveFigures.h"
#include "CaveScenery.h"
#include "ChapterHUD.h"
#include "CaveCampaign.h"
#include "Engine/GameInstance.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ACaveGameMode::ACaveGameMode()
{
    DefaultPawnClass = ACavePawn::StaticClass();
    HUDClass = ACaveHUD::StaticClass();
}

ACavePawn::ACavePawn()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Stage"));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Survey"));
    Camera->SetupAttachment(RootComponent);
    Camera->ProjectionMode = ECameraProjectionMode::Orthographic;
    Camera->OrthoWidth = 2100.f;
    Camera->bConstrainAspectRatio = false;
    const FRotator Angle(-35.26439f, -90.f, 0.f);
    Camera->SetRelativeLocationAndRotation(FVector(0,0,85) - Angle.Vector()*3000.f, Angle);
    Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
    Camera->PostProcessSettings.VignetteIntensity = .42f;

    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/Cave/M_Stone.M_Stone"));
    Pigment = Material.Object;

    auto Part = [this](const FName Name)
    {
        auto* Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(Name);
        Mesh->SetupAttachment(RootComponent);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        return Mesh;
    };
    Cave = Part(TEXT("Shaft"));
    Figures.Add(Part(TEXT("Miner")));
    Figures.Add(Part(TEXT("CrawlerA")));
    Figures.Add(Part(TEXT("CrawlerB")));
}

void ACavePawn::BeginPlay()
{
    Super::BeginPlay();
    SetActorLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
    Surface = UMaterialInstanceDynamic::Create(Pigment, this);
    if (!FParse::Param(FCommandLine::Get(), TEXT("FallouchBaseline")))
    {
        // Frame the whole board above the action bar, even on a wide viewport.
        // Keep this framing during exploration so starting combat never shifts the cursor's aim.
        Camera->SetRelativeLocation(FVector(0,0,24.f) - Camera->GetRelativeRotation().Vector()*3000.f);
        Campaign = GetGameInstance()->GetSubsystem<UCaveCampaign>();
        Mechanisms = NewObject<UProceduralMeshComponent>(this, TEXT("Mechanisms"));
        Mechanisms->SetupAttachment(RootComponent);
        Mechanisms->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mechanisms->SetCastShadow(false);
        Mechanisms->RegisterComponent();
        Mechanisms->SetMaterial(0, Surface);
        NewShift();
    }
    Cave->SetMaterial(0, Surface);
    for (UProceduralMeshComponent* Figure : Figures)
    {
        Figure->SetMaterial(0, Surface);
    }

    FCaveMesh Landscape;
    CaveScenery::Build(Landscape, Game);
    Landscape.Upload(*Cave);
    PoseCharacters();
}

void ACavePawn::PawnClientRestart()
{
    Super::PawnClientRestart();
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor = true;
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    }
}

bool ACavePawn::ReadPointer(APlayerController& PC, FVector2D& Screen) const
{
#if WITH_DEV_AUTOMATION_TESTS
    if (TestPointer.IsSet())
    {
        Screen = TestPointer.GetValue();
        return true;
    }
#endif
    return PC.GetMousePosition(Screen.X,Screen.Y);
}

void ACavePawn::HandleMouse(APlayerController& PC)
{
    Preview.Reset();
    PreviewPath.Reset();
    Hover = INDEX_NONE;
    HoverProp = EProp::None;
    const bool bClick = PC.WasInputKeyJustPressed(EKeys::LeftMouseButton);
    FVector2D Mouse;
    if (!ReadPointer(PC,Mouse)) return;
    if (Game.bChapter)
    {
        int32 W = 0, H = 0;
        PC.GetViewportSize(W,H);
        const int32 Hit = ChapterHUD::Hit(W,H,Mouse,*this);
        if (Hit != ChapterHUD::World)
        {
            PC.CurrentMouseCursor = Hit > 0 ? EMouseCursor::Hand : EMouseCursor::Default;
            if (bClick && Hit > 0) ActivateUI(Hit);
            return;
        }
    }
    FVector Origin, Ray;
    if (PC.DeprojectScreenPositionToWorld(Mouse.X,Mouse.Y,Origin,Ray))
    {
        PointAt(Origin, Ray, bClick, PC.IsInputKeyDown(EKeys::LeftShift) || PC.IsInputKeyDown(EKeys::RightShift));
    }
    PC.CurrentMouseCursor = HoverProp != EProp::None ? EMouseCursor::Hand :
        Hover == INDEX_NONE ? EMouseCursor::Default : EMouseCursor::Crosshairs;
}

void ACavePawn::PointAt(const FVector& Origin, const FVector& Ray, bool bClick, bool bFloorOnly)
{
    Hover = INDEX_NONE;
    HoverProp = EProp::None;
    Preview.Reset();
    PreviewPath.Reset();
    if (FMath::IsNearlyZero(Ray.Z) || bProfile || bJournal || Game.bRadioOpen || Game.bPackOpen || bSkills || Game.Busy() ||
        Game.Phase == FCaveEncounter::EPhase::Won || Game.Phase == FCaveEncounter::EPhase::Lost)
    {
        return;
    }
    const FVector2D Ground(Origin - Ray * (Origin.Z / Ray.Z));
    bFloorOnly = bFloorOnly && Game.IsPlayerTurn();
    const FVector2D Chest(Origin + Ray * ((65.f - Origin.Z) / Ray.Z));
    // Let the shell itself win over a nearby fixture's generous hover padding.
    const bool bAiming = Game.Phase == FCaveEncounter::EPhase::Fighting &&
        Game.Enemies.ContainsByPredicate([Chest](const FCaveEncounter::FBody& Bug)
        {
            return Bug.Health > 0 && FVector2D::DistSquared(Chest,Bug.Position) < FMath::Square(70.f);
        });
    if (Game.bChapter && !bAiming && !bFloorOnly)
    {
        // Project each prop at its own height. Include the raised handle and objective marker.
        for (EProp Prop : { EProp::Rail, EProp::Chest, EProp::Switch, EProp::Radio, EProp::Exit })
        {
            const FVector At = ShaftNine::Anchor(Prop);
            const FVector2D Offset = Ground - FVector2D(At);
            const float Above = Game.Story.NextProp() == Prop ? 105.f : 65.f;
            const float HalfWidth = Prop == EProp::Exit ? 147.f : Prop == EProp::Switch ? 72.f : 96.f;
            const float Top = Prop == EProp::Chest ? 210.f : Prop == EProp::Exit ? 270.f : At.Z + Above;
            if (FMath::Abs(Offset.X) <= HalfWidth && Offset.Y >= -Top * FMath::Abs(Ray.Y / Ray.Z) - 30.f
                && Offset.Y <= 64.f)
            {
                HoverProp = Prop;
                if (Game.IsPlayerTurn() || Prop == EProp::Chest)
                {
                    const FOrderInfo Plan = Game.QuoteUse(Prop);
                    Preview = Plan.Text;
                    PreviewPath = Plan.Path;
                }
                if (bClick) Game.Interact(Prop);
                return;
            }
        }
    }
    float Best = bFloorOnly ? 0.f : Game.IsPlayerTurn() ? 94.f : 122.f;
    for (int32 I = 0; I < Game.Enemies.Num(); ++I)
    {
        const auto& Bug = Game.Enemies[I];
        const float Dist = FVector2D::Distance(Chest, Bug.Position);
        if (Bug.Health > 0 && !Game.bRetreating && !Game.HiddenInSiding(Bug) && Dist < Best)
        {
            Hover = I;
            Best = Dist;
        }
    }
    if (Game.bChapter && Hover != INDEX_NONE)
    {
        const EOrder Action = bMelee ? EOrder::Strike : EOrder::Shot;
        Preview = Game.Quote(Action,Hover).Text;
        if (bClick) Game.Order(Action,Hover);
        return;
    }
    if (Game.IsPlayerTurn())
    {
        const FOrderInfo Plan = Game.Quote(EOrder::Move,INDEX_NONE,Ground);
        // Only show a movement tooltip on the board. Invalid clicks still explain the refusal.
        if (Plan.Path.Num()) Preview = Plan.Text;
        PreviewPath = Plan.Path;
    }
    if (bClick)
    {
        if (Hover != INDEX_NONE)
        {
            Game.Shoot(Hover);
        }
        else
        {
            Game.WalkTo(Ground);
        }
    }
}

void ACavePawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC)
    {
        return;
    }

    int32 W = 0, H = 0;
    PC->GetViewportSize(W, H);
    if (H > 0)
    {
        Camera->OrthoWidth = FMath::Max(1960.f, (Game.bChapter ? 1280.f : 1180.f) * W / H);
    }

    const int32 Health = Game.Hero.Health;
    const float PreviousAttack = Game.Hero.Attack;
    const bool bKnown = Game.Story.bUnderstood;
    const bool bEnded = Game.Story.bHandoff;
    const int32 Taps = Game.SignalTaps;
    const bool bCart = Game.bRetreating;
    const float Dt = FMath::Min(DeltaSeconds, .15f);
    bSkipStep = false;
    if (Game.bChapter)
    {
        ChapterInput(*PC);
    }
    else if (PC->WasInputKeyJustPressed(EKeys::R))
    {
        Game.Reset();
        Hurt = 0.f;
    }
    if (!bSkipStep) HandleMouse(*PC);
    const FVector2D Move(PC->IsInputKeyDown(EKeys::D) - PC->IsInputKeyDown(EKeys::A),
        PC->IsInputKeyDown(EKeys::S) - PC->IsInputKeyDown(EKeys::W));
    if (!bSkipStep && !bProfile && !bJournal && !bSkills)
        Game.Step(Dt, Move, !Game.bChapter && PC->IsInputKeyDown(EKeys::SpaceBar));
    if (Game.bChapter && !bSkipStep)
    {
        if (!bProfile && !bJournal && !Game.bRadioOpen && !Game.bPackOpen && !bSkills)
        {
            if (Game.SignalTaps > Taps)
            {
                PulseCount = 0;
                NextKnock = .32f;
                PulseGlow = 0.f;
            }
            TickSignal(Dt);
            if (Game.Hero.Attack > PreviousAttack) Impact(Game.bLastMelee ? .72f : 1.7f, .52f);
            if (Game.bRetreating && !bCart) Impact(.63f, .9f);
            if (bCart && !Game.bRetreating) Impact(.4f, 1.f);
        }
        else Game.NoticeTime = FMath::Max(0.f, Game.NoticeTime - Dt);

        bSaveWhenSafe |= !bKnown && Game.Story.bUnderstood;
        const bool bSafeSignal = bSaveWhenSafe && !Game.bRetreating &&
            (Game.Phase == FCaveEncounter::EPhase::Ready || Game.Phase == FCaveEncounter::EPhase::Cleared);
        if (bSafeSignal || (!bEnded && Game.Story.bHandoff))
        {
            FString Result;
            bSaveWhenSafe = false;
            if (!Campaign->Write(Game, false, Result)) Game.Notify(Result);
        }
    }
    Hurt = Health > Game.Hero.Health ? 1.f : FMath::Max(0.f, Hurt - 3.f * DeltaSeconds);

    // Rebuild animated vertex positions at most 30 times/sec, plus immediate hit feedback.
    PoseTimer -= DeltaSeconds;
    if (PoseTimer <= 0.f || Game.Hero.Attack > PreviousAttack || Health != Game.Hero.Health)
    {
        PoseCharacters();
        if (Game.bChapter) PoseProps();
        PoseTimer = 1.f / 30.f;
    }
}

void ACavePawn::PoseCharacters()
{
    if (!Surface || !GetWorld()) return;
    const float Time = GetWorld()->GetTimeSeconds();
    static const FName Names[] = { TEXT("Miner"), TEXT("BugA"), TEXT("BugB") };
    for (int32 I = 0; I < Figures.Num(); ++I)
    {
        if (!Figures[I] || (I && !Game.Enemies.IsValidIndex(I-1))) continue;
        const auto& Body = I ? Game.Enemies[I-1] : Game.Hero;
        const bool bInSiding = I && Game.HiddenInSiding(Body);
        Figures[I]->SetVisibility(!bInSiding);
        if (bInSiding)
        {
            Surface->SetVectorParameterValue(Names[I], FLinearColor(5000,5000,0,1));
            continue;
        }
        const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Body.Facing.Y, Body.Facing.X));
        Geometry.Clear();
        Geometry.Yaw = Yaw;
        // Put shell and cloth in the shade while preserving the luminous eyes and headlamp.
        Geometry.LightScale = Game.bChapter ? (I == 0 ? .87f : .69f) : 1.f;
        if (I == 0)
        {
            CaveFigures::Miner(Geometry, Time, Body.Stride, Body.Attack, Game.bChapter && Game.bLastMelee);
        }
        else
        {
            CaveFigures::Crawler(Geometry, Time + I, Body.Stride, Body.Attack, Body.Death);
        }
        const float Fall = I ? 0.f : Body.Death;
        Figures[I]->SetRelativeLocationAndRotation(FVector(Body.Position, 19.f * Fall),
            FRotator(-88.f * Fall, Yaw, 0));
        Geometry.Upload(*Figures[I], true);
        Surface->SetVectorParameterValue(Names[I],
            FLinearColor(Body.Position.X, Body.Position.Y, !I && Game.bLastMelee ? 0.f : FMath::Square(Body.Attack), 1.f));
    }
}
