#include "../CaveGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "../ChapterHUD.h"
#include "../CaveCampaign.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/AutomationTest.h"
#include "ProceduralMeshComponent.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterStageTest, "Fallouch.Chapter.Stage",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FChapterStageTest::RunTest(const FString& Parameters)
{
    UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
    APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
    ACavePawn* Pawn = PC ? Cast<ACavePawn>(PC->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Playable pawn"), Pawn) ||
        !TestTrue(TEXT("Chapter is the default"), Pawn->Game.bChapter)) return false;
    TArray<UProceduralMeshComponent*> Meshes;
    Pawn->GetComponents(Meshes);
    TestEqual(TEXT("Independent mechanism mesh"), Meshes.Num(), 5);
    for (auto* Mesh : Meshes) TestNotNull(TEXT("Visible geometry"), Mesh->GetProcMeshSection(0));
    // Keep latent input and all automated checkpoint writes away from the player's profile.
    if (!FParse::Param(FCommandLine::Get(), TEXT("FallouchPreview"))) return true;
    // When an old build's isolated test slots are available, exercise the real on-disk migration too.
    for (const TCHAR* Prefix : { TEXT("FallouchLegacyFixture_"), TEXT("FallouchTurnFixture_") })
    for (const TCHAR* Suffix : { TEXT("Manual"), TEXT("Checkpoint") })
    {
        const FString Slot = FString(Prefix) + Suffix;
        if (!FPaths::FileExists(FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Slot + TEXT(".sav")))) continue;
        FCaveEncounter Legacy;
        FString Message;
        TestTrue(TEXT("Prior chapter save keeps the private reply and gains the starting kit"),
            UCaveCampaign::LoadSlot(Legacy,Slot,Message) && Legacy.Story.Call == ECall::Private &&
            Legacy.Story.bTags && Legacy.Story.Track == ETrack::Diverted &&
            Legacy.AP == Tactics::MaxAP && Legacy.Magazine == Tactics::Clip &&
            Legacy.Profile.Background == 0 && Legacy.Story.PrivateSupport == 0 &&
            Legacy.Profile.Credits(Legacy.Story.Rewards.Num()) >= 4);
        AddInfo(FString::Printf(TEXT("Checked legacy %s."),*Slot));
    }
    FString Transfer;
    FGuid Id;
    if (FParse::Value(FCommandLine::Get(),TEXT("FallouchTransfer="),Transfer))
    {
        if (!TestTrue(TEXT("Valid isolated transfer ID"),FGuid::ParseExact(Transfer,EGuidFormats::Digits,Id)))
            return false;
        const FString Slot = TEXT("ChapterBoot_") + Id.ToString();
        FString Result;
        const bool bLoaded = UCaveCampaign::LoadSlot(Pawn->Game,Slot,Result);
        const FString Path = FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Slot + TEXT(".sav"));
        IFileManager::Get().Delete(*Path,false);
        TestTrue(TEXT("Restore an inspection written before process restart"),
            bLoaded && Pawn->Game.Story.bUnderstood && Pawn->Game.Story.Rewards.Num() == 1);
        Pawn->Game.Interact(EProp::Rail);
        TestTrue(TEXT("Repeat inspection after restart earns no extra credit"),
            Pawn->Game.Story.Rewards.Num() == 1 && Pawn->Game.Story.NextProp() == EProp::Switch
            && Pawn->Game.Phase == FCaveEncounter::EPhase::Ready);
        if (bLoaded) AddInfo(TEXT("Inspected rail loaded from previous Unreal process."));
    }
    auto Point = [this, PC, Pawn](EProp Prop, bool bClick)
    {
        FVector2D Screen;
        FVector Origin, Ray;
        const bool bProjected = PC->ProjectWorldLocationToScreen(ShaftNine::Anchor(Prop), Screen) &&
            PC->DeprojectScreenPositionToWorld(Screen.X,Screen.Y,Origin,Ray);
        TestTrue(TEXT("Projects a fixture"), bProjected);
        if (bProjected) Pawn->PointAt(Origin,Ray,bClick);
    };
    Pawn->NewShift();
    TestTrue(TEXT("New shift waits for a miner"),Pawn->bCreating && Pawn->bProfile);
    Point(EProp::Rail,true);
    Pawn->ActivateUI(ChapterHUD::Engage);
    TestTrue(TEXT("The draft blocks the world"),!Pawn->Game.Story.bUnderstood && !Pawn->Game.IsTactical());
    Pawn->ActivateUI(ChapterHUD::Confirm);
    for (EProp P : {EProp::Rail,EProp::Chest,EProp::Switch,EProp::Radio,EProp::Exit})
    {
        Point(P,false);
        TestTrue(ShaftNine::Label(P), Pawn->HoverProp == P);
    }
    Point(EProp::Exit,true);
    TestTrue(TEXT("Refusal leaves the miner safe"), !Pawn->Game.bWalking && Pawn->Game.NoticeTime>0.f);
    Point(EProp::Chest,true);
    TestTrue(TEXT("Deferred use"), Pawn->Game.Pending == EProp::Chest);
    Pawn->Game.Step(.1f,FVector2D(1,0),false);
    TestTrue(TEXT("Keyboard interrupts interaction"), Pawn->Game.Pending == EProp::None);
    Pawn->NewShift();

    auto Later = [this](TFunction<void()> Fn, float Wait = .15f)
    {
        ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand(Fn, Wait));
    };
    auto Capture = [&Later](const TCHAR* Filename, float Wait)
    {
        Later([Filename](){ FScreenshotRequest::RequestScreenshot(Filename, false, false); }, Wait);
        Later([](){}, .45f);
    };
    auto CardClick = [PC,Pawn](float X, float Y)
    {
        int32 W = 0, H = 0;
        PC->GetViewportSize(W,H);
        const float S = FMath::Min(W/1100.f,H/800.f);
        Pawn->ActivateUI(ChapterHUD::Hit(W,H,FVector2D(W*.5f,H*.5f)+FVector2D(X,Y)*S,*Pawn));
    };
    Capture(TEXT("CrewCard.png"),.22f);
    Later([this,Pawn,PC,CardClick]()
    {
        TestTrue(TEXT("Signal waits for confirmation"),Pawn->PulseCount == 0);
        CardClick(0,-176);
        CardClick(252,71);
        CardClick(257,258);
        TestTrue(TEXT("One unallocated point blocks confirmation"),Pawn->bCreating &&
            Pawn->Draft.Background == 2 && Pawn->Draft.PointsLeft() == 1 && Pawn->Game.Profile.Background == 0);
        CardClick(356,-85);
        PC->InputKey(EKeys::Enter,IE_Pressed,1.f,false);
    });
    Later([this,Pawn,PC,World]()
    {
        PC->InputKey(EKeys::Enter,IE_Released,0.f,false);
        const FCrewProfile& Profile = Pawn->Game.Profile;
        const auto* Campaign = World->GetGameInstance()->GetSubsystem<UCaveCampaign>();
        TestTrue(TEXT("Enter commits a custom Scout and preserves it on early retry"),
            !Pawn->bCreating && !Pawn->bProfile && Profile.Background == 2 && Profile.Rank(0) == 1 &&
            Profile.Rank(1) == 2 && Profile.Rank(2) == 0 && Campaign->RetryPoint.Profile.Rank(0) == 1 &&
            Campaign->RetryPoint.Profile.Background == 2);
    });
    Capture(TEXT("ShaftNine.png"), 1.15f);
    Later([this, Pawn, Point, PC]()
    {
        TestTrue(TEXT("Signal animates while waiting"), Pawn->PulseCount > 0);
        Point(EProp::Rail,true);
        TestTrue(TEXT("Rail click decodes signal"), Pawn->Game.Story.bUnderstood);
        Point(EProp::Chest,true);
        Pawn->Game.Step(2.5f,FVector2D::ZeroVector,false);
        TestTrue(TEXT("The Scout finds tags and the hidden dressing"),
            Pawn->Game.Story.bTags && Pawn->Game.bCacheFound && Pawn->Game.Dressings == 2);
        PC->InputKey(EKeys::P,IE_Pressed,1.f,false);
    });
    Later([this,Pawn,PC,CardClick,Point]()
    {
        PC->InputKey(EKeys::P,IE_Released,0.f,false);
        CardClick(356,149);
        Point(EProp::Switch,true);
        TestTrue(TEXT("Training previews a technique without payment or world input"),
            Pawn->bProfile && Pawn->bUpgradePending && Pawn->Draft.bQuickReload &&
            !Pawn->Game.Profile.bQuickReload && !Pawn->Game.bWalking);
        CardClick(-292,258);
        TestTrue(TEXT("Cancel preserves both credits"),
            !Pawn->bProfile && Pawn->Game.Profile.Credits(Pawn->Game.Story.Rewards.Num()) == 2);
        int32 W = 0, H = 0;
        PC->GetViewportSize(W,H);
        const float S = FMath::Min(W/1100.f,H/800.f);
        Pawn->ActivateUI(ChapterHUD::Hit(W,H,FVector2D(137,56)*S,*Pawn));
        CardClick(356,-7);
        TestTrue(TEXT("Profile button and rank preview"),Pawn->bProfile && Pawn->bUpgradePending &&
            Pawn->Draft.Rank(1) == 3 && Pawn->Game.Profile.Rank(1) == 2);
    });
    Capture(TEXT("Training.png"),.15f);
    Later([this,Pawn,PC,CardClick,Point]()
    {
        CardClick(257,258);
        Pawn->ActivateUI(ChapterHUD::Confirm);
        TestTrue(TEXT("Confirmed rank costs two credits only once"),
            Pawn->Game.Profile.Credits(Pawn->Game.Story.Rewards.Num()) == 0 && Pawn->Game.AidHealth() == 40);
        Pawn->ActivateUI(ChapterHUD::Close);
        Point(EProp::Switch,true);
        Pawn->Game.Step(6.f,FVector2D::ZeroVector,false);
        TestTrue(TEXT("Nonlethal route closes the gate"), Pawn->Game.Story.Track == ETrack::Diverted);
        Point(EProp::Radio,true);
        Pawn->Game.Step(4.f,FVector2D::ZeroVector,false);
        TestTrue(TEXT("Radio focuses"),Pawn->Game.bRadioOpen);
        Pawn->Game.NoticeTime = 0.f;
        PC->InputKey(EKeys::D,IE_Pressed,1.f,false);
        PC->InputKey(EKeys::SpaceBar,IE_Pressed,1.f,false);
        PC->InputKey(EKeys::One,IE_Pressed,1.f,false);
    });
    Later([this, Pawn, PC, Point]()
    {
        PC->InputKey(EKeys::D,IE_Released,0.f,false);
        PC->InputKey(EKeys::SpaceBar,IE_Released,0.f,false);
        PC->InputKey(EKeys::One,IE_Released,0.f,false);
        TestTrue(TEXT("Pending channel does not transmit"), Pawn->Selection == ECall::Public &&
            Pawn->Game.Story.Call == ECall::None && Pawn->Game.InReach(EProp::Radio));
        Point(EProp::Exit,true);
        TestTrue(TEXT("No click-through"),!Pawn->Game.bWalking && Pawn->Game.bRadioOpen);
    },.35f);
    Capture(TEXT("ShiftRadio.png"),.15f);
    Later([this, Pawn, PC]()
    {
        int32 W = 0, H = 0;
        PC->GetViewportSize(W,H);
        const float S = FMath::Min(W/1100.f,H/800.f);
        auto Click = [Pawn, W, H, S](float X, float Y)
        {
            const FVector2D At = FVector2D(W*.5f,H*.5f) + FVector2D(X,Y)*S;
            Pawn->ActivateUI(ChapterHUD::Hit(W,H,At,*Pawn));
        };
        Click(-218,160);
        TestTrue(TEXT("Cancel preserves both channels"),!Pawn->Game.bRadioOpen && Pawn->Game.Story.Call == ECall::None);
        Pawn->Game.Interact(EProp::Radio);
        Click(151,160);
        TestTrue(TEXT("No implicit channel"), Pawn->Game.bRadioOpen);
        Click(0,53);
        Click(151,160);
        TestTrue(TEXT("Tags brought dockhands without a public warning"),
            Pawn->Game.Story.Call == ECall::Private && Pawn->Game.Story.PrivateSupport == 1);
        PC->InputKey(EKeys::J,IE_Pressed,1.f,false);
    });
    Later([this, PC, Pawn]()
    {
        PC->InputKey(EKeys::J,IE_Released,0.f,false);
        TestTrue(TEXT("Readable journal"), Pawn->bJournal);
    });
    Capture(TEXT("ShiftJournal.png"),.15f);
    Later([this,Pawn,Point]()
    {
        Pawn->ActivateUI(ChapterHUD::Save);
        Pawn->NewShift();
        Pawn->ActivateUI(ChapterHUD::Load);
        TestTrue(TEXT("Loading from creation restores the trained Scout and support"),
            !Pawn->bProfile && Pawn->Game.Profile.Rank(1) == 3 && Pawn->Game.bCacheFound &&
            Pawn->Game.Story.PrivateSupport == 1 && Pawn->Game.Profile.Credits(Pawn->Game.Story.Rewards.Num()) == 2);
        Point(EProp::Exit,true);
        Pawn->Game.Step(2.f,FVector2D::ZeroVector,false);
    });
    Capture(TEXT("TunnelIX.png"), .12f);
    Capture(TEXT("TallyHouse.png"), 3.2f);
    Later([this, Pawn, World]()
    {
        TestTrue(TEXT("Arrived at the tally house"), Pawn->Game.Story.bHandoff);
        auto* Campaign = World->GetGameInstance()->GetSubsystem<UCaveCampaign>();
        FCaveEncounter Handoff;
        FString Message;
        TestTrue(TEXT("Automatic exit checkpoint"), Campaign->Read(Handoff,false,Message)
            && Handoff.Story.bHandoff && Handoff.Story.bTags && Handoff.Story.Call == ECall::Private);
        Pawn->NewShift();
        Pawn->ActivateUI(ChapterHUD::Confirm);
    });
    auto Button = [PC, Pawn](float X)
    {
        int32 W = 0, H = 0;
        PC->GetViewportSize(W,H);
        const float S = FMath::Min(W/1100.f,H/800.f);
        return ChapterHUD::Hit(W,H,FVector2D(W*.5f+X*S,H-47*S),*Pawn);
    };
    Later([this, Button, PC]()
    {
        TestTrue(TEXT("Combat can be started from the bar"), Button(430) == ChapterHUD::Engage);
        PC->InputKey(EKeys::SpaceBar,IE_Pressed,1.f,false);
    });
    Later([this, PC, Pawn]()
    {
        PC->InputKey(EKeys::SpaceBar,IE_Released,0.f,false);
        TestTrue(TEXT("Holding fire spends exactly one shot"), Pawn->Game.IsPlayerTurn() &&
            Pawn->Game.AP == 3 && Pawn->Game.Magazine == 5 && Pawn->Game.Round == 1);
        Pawn->ActivateUI(ChapterHUD::Profile);
        Pawn->ActivateUI(ChapterHUD::QuickReload);
        Pawn->ActivateUI(ChapterHUD::Confirm);
        Pawn->ActivateUI(ChapterHUD::EndTurn);
        TestTrue(TEXT("Training on a turn blocks orders, keeps the AP and requires credits"),
            Pawn->bProfile && !Pawn->bUpgradePending && !Pawn->Game.Profile.bQuickReload &&
            Pawn->Game.AP == 3 && Pawn->Game.IsPlayerTurn());
        Pawn->ActivateUI(ChapterHUD::Close);
    },.8f);
    Capture(TEXT("Combat.png"),.15f);
    Later([this, Pawn, Button]()
    {
        Pawn->ActivateUI(Button(31));
        TestTrue(TEXT("Opening inventory spends two AP"), Pawn->Game.bPackOpen && Pawn->Game.AP == 1);
        Pawn->ActivateUI(Button(430));
        TestTrue(TEXT("Open inventory blocks the turn button"), Pawn->Game.IsPlayerTurn());
    });
    Capture(TEXT("Inventory.png"),.15f);
    Later([this, Pawn, Button]()
    {
        Pawn->ActivateUI(ChapterHUD::Close);
        Pawn->ActivateUI(Button(430));
        TestTrue(TEXT("End turn passes control to enemies"), Pawn->Game.Busy() && !Pawn->Game.IsPlayerTurn());
        Pawn->Game.Step(8.f,FVector2D::ZeroVector,false);
        Pawn->ActivateUI(Button(158));
        TestTrue(TEXT("Browsing skills doesn't spend the new turn"), Pawn->bSkills &&
            Pawn->Game.Round == 2 && Pawn->Game.AP == Tactics::MaxAP);
    });
    Capture(TEXT("Skills.png"),.15f);
    Later([PC](){ PC->InputKey(EKeys::Two,IE_Pressed,1.f,false); });
    Later([this, Pawn, PC, Button]()
    {
        PC->InputKey(EKeys::Two,IE_Released,0.f,false);
        TestTrue(TEXT("Using a skill closes its menu and spends AP"),
            !Pawn->bSkills && Pawn->Game.bSnareUsed && Pawn->Game.AP == 3);
        Pawn->ActivateUI(Button(-245));
        TestTrue(TEXT("Switching to melee is free"), Pawn->bMelee && Pawn->Game.AP == 3);
        PC->InputKey(EKeys::SpaceBar,IE_Pressed,1.f,false);
    });
    Later([this, PC, Pawn, Button]()
    {
        PC->InputKey(EKeys::SpaceBar,IE_Released,0.f,false);
        TestTrue(TEXT("Close strike costs two AP and no ammunition"),
            Pawn->Game.bLastMelee && Pawn->Game.AP == 1 && Pawn->Game.Magazine == 5);
        Pawn->NewShift();
        Pawn->ActivateUI(ChapterHUD::Confirm);
        Pawn->ActivateUI(Button(430));
    });
    auto HoverHex = [this, PC, Pawn](FIntPoint Hex)
    {
        const FVector Floor(Pawn->Game.Hero.Position+Tactics::HexOffset(Hex),0);
        FVector2D Pointer;
        if (TestTrue(TEXT("Project a violet combat hex"),PC->ProjectWorldLocationToScreen(Floor,Pointer)))
            Pawn->TestPointer = Pointer;
    };
    Capture(TEXT("HexRange.png"),.22f);
    Later([HoverHex](){ HoverHex(FIntPoint(1,-1)); });
    Capture(TEXT("ShotPreview.png"),.2f);
    Later([this, Pawn, PC]()
    {
        TestFalse(TEXT("New fight starts with the rivet gun"),Pawn->bMelee);
        TestTrue(TEXT("Gun hover previews a single step and leaves the turn intact"),
            Pawn->PreviewPath.Num() == 1 && !Pawn->Game.bWalking && Pawn->Game.AP == 6 &&
            Pawn->Game.Magazine == 6 && Pawn->Game.LastTarget == INDEX_NONE);
        Pawn->TestPointer.Reset();
        PC->InputKey(EKeys::M,IE_Pressed,1.f,false);
    });
    Later([this, Pawn, PC]()
    {
        PC->InputKey(EKeys::M,IE_Released,0.f,false);
        TestTrue(TEXT("Switch mode before comparing attack positions"),Pawn->bMelee && Pawn->Game.AP == 6);
        int32 ShotOnly = 0, StrikeOnly = 0;
        for (const FHexCell& Cell : Pawn->Game.MovementGrid())
        {
            const bool Shot = Pawn->Game.CanAttackAfterMove(Cell,EOrder::Shot);
            const bool Strike = Pawn->Game.CanAttackAfterMove(Cell,EOrder::Strike);
            if (Shot && !Strike) ++ShotOnly;
            if (Strike && !Shot) ++StrikeOnly;
        }
        TestTrue(TEXT("The opening position offers distinct weapon overlays"),ShotOnly > 0 && StrikeOnly > 0);
    });
    Capture(TEXT("StrikeRange.png"),.22f);
    Later([HoverHex](){ HoverHex(FIntPoint(3,-3)); });
    Capture(TEXT("StrikePreview.png"),.2f);
    Later([this, Pawn, Button]()
    {
        TestTrue(TEXT("Strike hover keeps the miner still and ready to choose"),
            Pawn->PreviewPath.Num() == 3 && !Pawn->Game.bWalking && Pawn->Game.AP == 6 &&
            Pawn->Game.LastTarget == INDEX_NONE);
        Pawn->TestPointer.Reset();
        Pawn->ActivateUI(Button(-245));
    });
    Later([this, Pawn, PC]()
    {
        TestFalse(TEXT("Action bar switches back to the gun"),Pawn->bMelee);
        const TArray<FHexCell> Board = Pawn->Game.MovementGrid();
        TestTrue(TEXT("Fresh combat offers a six AP movement range"),Pawn->Game.AP == 6 && Board.Num() > 6);
        int32 W = 0, H = 0;
        PC->GetViewportSize(W,H);
        bool bAccessible = true;
        for (const FHexCell& Cell : Board)
        {
            FVector2D Screen;
            bAccessible &= PC->ProjectWorldLocationToScreen(FVector(Cell.Center,0.f),Screen) &&
                Screen.X > 0 && Screen.X < W && Screen.Y > 0 && Screen.Y < H &&
                ChapterHUD::Hit(W,H,Screen,*Pawn) == ChapterHUD::World;
        }
        TestTrue(TEXT("No hex center lies under the action bar or outside the view"),bAccessible);
        PC->InputKey(EKeys::D,IE_Pressed,1.f,false);
    });
    Later([this, PC, Pawn]()
    {
        PC->InputKey(EKeys::D,IE_Released,0.f,false);
        auto& Game = Pawn->Game;
        Game.Step(1.f,FVector2D::ZeroVector,false);
        TestTrue(TEXT("Held keyboard movement costs one hex and ends"),
            Game.AP == 5 && !Game.bWalking && Game.Hero.Position.Equals(FVector2D(130,300),.01f));
        const auto PointTarget = [this, PC, Pawn](FVector At, bool bClick, bool bFloorOnly = false)
        {
            FVector2D Screen;
            FVector Origin, Ray;
            const bool bProjected = PC->ProjectWorldLocationToScreen(At,Screen) &&
                PC->DeprojectScreenPositionToWorld(Screen.X,Screen.Y,Origin,Ray);
            TestTrue(TEXT("Projects tactical target"),bProjected);
            if (bProjected) Pawn->PointAt(Origin,Ray,bClick,bFloorOnly);
        };
        const FVector SwitchFloor(FVector2D(ShaftNine::Anchor(EProp::Switch)),0);
        PointTarget(SwitchFloor,false);
        TestTrue(TEXT("Ordinary hover offers the fixture"),Pawn->HoverProp == EProp::Switch);
        PointTarget(SwitchFloor,false,true);
        TestTrue(TEXT("Floor modifier reaches the hex under the fixture"),
            Pawn->HoverProp == EProp::None && Pawn->PreviewPath.Num() && Game.AP == 5);
        const FVector2D Next = Game.Hero.Position + Tactics::HexOffset(FIntPoint(0,-1));
        const FVector Floor(Next + FVector2D(17,9),0);
        PointTarget(Floor,false);
        const FVector2D PreviewEnd = Pawn->PreviewPath.Num() ? Pawn->PreviewPath.Last() : FVector2D::ZeroVector;
        TestTrue(TEXT("Off-center hover previews the snapped cell without committing a move"),
            Pawn->Preview.Contains(TEXT("1 AP")) && PreviewEnd.Equals(Next,.01f) && Game.AP == 5);
        PointTarget(Floor,true);
        Game.Step(1.f,FVector2D::ZeroVector,false);
        TestEqual(TEXT("Floor click pays the previewed AP"),Game.AP,4);
        TestTrue(TEXT("Move ends at the exact previewed position"),Game.Hero.Position.Equals(PreviewEnd,.01f));
        AddInfo(FString::Printf(TEXT("Projected move %s, preview %s, arrival %s"),
            *FVector2D(Floor).ToString(),*PreviewEnd.ToString(),*Game.Hero.Position.ToString()));
        const FVector Shell(Game.Enemies[1].Position,65);
        PointTarget(Shell,false);
        TestTrue(TEXT("Aiming previews chance and cost"), Pawn->Hover == 1 &&
            Pawn->Preview.Contains(TEXT("%")) && Pawn->Preview.Contains(TEXT("3 AP")) && Game.AP == 4);
        PointTarget(Shell,true);
        TestTrue(TEXT("Click fires at the selected shell"),
            Game.LastTarget == 1 && Game.AP == 1 && Game.Magazine == 5);
        Pawn->NewShift();
    },.7f);
    return true;
}
#endif
