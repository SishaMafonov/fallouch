#include "CaveGameMode.h"
#include "CaveFigures.h"
#include "CaveScenery.h"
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

void ACavePawn::HandleMouse(APlayerController& PC)
{
    Hover = INDEX_NONE;
    FVector Origin, Ray;
    if (PC.DeprojectMousePositionToWorld(Origin, Ray))
    {
        PointAt(Origin, Ray, PC.WasInputKeyJustPressed(EKeys::LeftMouseButton));
    }
    PC.CurrentMouseCursor = Hover == INDEX_NONE ? EMouseCursor::Default : EMouseCursor::Crosshairs;
}

void ACavePawn::PointAt(const FVector& Origin, const FVector& Ray, bool bClick)
{
    Hover = INDEX_NONE;
    if (FMath::IsNearlyZero(Ray.Z))
    {
        return;
    }
    const FVector2D Ground(Origin - Ray * (Origin.Z / Ray.Z));
    const FVector2D Chest(Origin + Ray * ((65.f - Origin.Z) / Ray.Z));
    float Best = 122.f;
    for (int32 I = 0; I < Game.Enemies.Num(); ++I)
    {
        const auto& Bug = Game.Enemies[I];
        const float Dist = FVector2D::Distance(Chest, Bug.Position);
        if (Bug.Health > 0 && Dist < Best)
        {
            Hover = I;
            Best = Dist;
        }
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
        Camera->OrthoWidth = FMath::Max(1960.f, 1180.f * W / H);
    }

    const int32 Health = Game.Hero.Health;
    const float PreviousAttack = Game.Hero.Attack;
    if (PC->WasInputKeyJustPressed(EKeys::R))
    {
        Game.Reset();
        Hurt = 0.f;
    }
    HandleMouse(*PC);
    const FVector2D Move(PC->IsInputKeyDown(EKeys::D) - PC->IsInputKeyDown(EKeys::A),
        PC->IsInputKeyDown(EKeys::S) - PC->IsInputKeyDown(EKeys::W));
    Game.Step(FMath::Min(DeltaSeconds, .15f), Move, PC->IsInputKeyDown(EKeys::SpaceBar));
    Hurt = Health > Game.Hero.Health ? 1.f : FMath::Max(0.f, Hurt - 3.f * DeltaSeconds);

    // Rebuild animated vertex positions at most 30 times/sec, plus immediate hit feedback.
    PoseTimer -= DeltaSeconds;
    if (PoseTimer <= 0.f || Game.Hero.Attack > PreviousAttack || Health != Game.Hero.Health)
    {
        PoseCharacters();
        PoseTimer = 1.f / 30.f;
    }
}

void ACavePawn::PoseCharacters()
{
    const float Time = GetWorld()->GetTimeSeconds();
    static const FName Names[] = { TEXT("Miner"), TEXT("BugA"), TEXT("BugB") };
    for (int32 I = 0; I < Figures.Num(); ++I)
    {
        const auto& Body = I ? Game.Enemies[I-1] : Game.Hero;
        const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Body.Facing.Y, Body.Facing.X));
        Geometry.Clear();
        Geometry.Yaw = Yaw;
        if (I == 0)
        {
            CaveFigures::Miner(Geometry, Time, Body.Stride, Body.Attack);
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
            FLinearColor(Body.Position.X, Body.Position.Y, FMath::Square(Body.Attack), 1.f));
    }
}
