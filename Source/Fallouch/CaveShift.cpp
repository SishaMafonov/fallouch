#include "CaveGameMode.h"
#include "CaveCampaign.h"
#include "CaveScenery.h"
#include "ChapterHUD.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"

void ACavePawn::SyncShift()
{
    Game.CancelWalk();
    Game.bRadioOpen = false;
    Selection = ECall::None;
    bJournal = false;
    bProfile = bCreating = bUpgradePending = false;
    Draft = Game.Profile;
    bSkills = false;
    bMelee = false;
    // The last target and weapon pose are transient. Never replay a strike as a shot on load.
    Game.Hero.Attack = 0.f;
    Preview.Reset();
    PreviewPath.Reset();
    bCanLoad = Campaign->HasManual();
    Hover = INDEX_NONE;
    HoverProp = EProp::None;
    Hurt = 0.f;
    NextKnock = .45f;
    PulseCount = Game.Story.bUnderstood ? 6 : 0;
    PulseGlow = 0.f;
    CartProgress = Game.Story.Track == ETrack::Diverted ? 1.f : 0.f;
    bSaveWhenSafe = Game.Story.bUnderstood && Game.Phase == FCaveEncounter::EPhase::Fighting;
    PropRevision = INDEX_NONE;
    PoseTimer = 0.f;
    bSkipStep = true;
}

void ACavePawn::NewShift()
{
    Campaign->Begin(Game);
    SyncShift();
    bCreating = bProfile = true;
    Draft.Preset(1);
}

void ACavePawn::ProfileAction(int32 Action)
{
    using namespace ChapterHUD;
    Game.NoticeTime = 0.f;
    if (bCreating)
    {
        if (Action >= Preset1 && Action <= Preset3) Draft.Preset(Action-Preset1+1);
        else if (Action >= Minus1 && Action <= Minus3) Draft.Adjust(Action-Minus1,-1);
        else if (Action >= Plus1 && Action <= Plus3) Draft.Adjust(Action-Plus1,1);
        else if (Action == Confirm && Draft.IsValid(0))
        {
            Game.Profile = Draft;
            Campaign->RetryPoint = Game;
            bCreating = bProfile = false;
        }
        return;
    }

    if (Action == Close || Action == Profile)
    {
        Draft = Game.Profile;
        bProfile = bUpgradePending = false;
        return;
    }
    const int32 Earned = Game.Story.Rewards.Num();
    if (Action == Confirm && bUpgradePending)
    {
        Game.Profile = Draft;
        bUpgradePending = false;
    }
    else if ((Action >= Plus1 && Action <= Plus3) || Action == QuickReload)
    {
        // Always start from the committed ranks. Comparing two options spends nothing.
        FCrewProfile Candidate = Game.Profile;
        if (Candidate.Train(Action == QuickReload ? 3 : Action-Plus1,Earned))
        {
            Draft = Candidate;
            bUpgradePending = true;
        }
    }
}

void ACavePawn::ActivateUI(int32 Action)
{
    using Phase = FCaveEncounter::EPhase;
    if (Game.Busy()) return;
    bSkipStep = true;
    Preview.Reset();
    PreviewPath.Reset();
    if (!Game.bRadioOpen && (Action == ChapterHUD::Load || Action == ChapterHUD::Checkpoint))
    {
        FString Message;
        if (Campaign->Read(Game, Action == ChapterHUD::Load, Message)) SyncShift();
        Game.Notify(Message);
        return;
    }
    if (bProfile)
    {
        ProfileAction(Action);
        return;
    }
    if (Game.bRadioOpen)
    {
        if (Action == ChapterHUD::Market) Selection = ECall::Public;
        if (Action == ChapterHUD::Nell) Selection = ECall::Private;
        if (Action == ChapterHUD::Close || (Action == ChapterHUD::Transmit && Selection != ECall::None))
        {
            Game.Choose(Action == ChapterHUD::Close ? ECall::None : Selection);
            Selection = ECall::None;
        }
        return;
    }
    if (Game.Phase == Phase::Lost)
    {
        if (Action == ChapterHUD::Retry)
        {
            Game = Campaign->RetryPoint;
            SyncShift();
            Game.Notify(Game.Story.bUnderstood ? TEXT("Back at the signal checkpoint.") : TEXT("Back at shift start."));
        }
        return;
    }
    if (Action == ChapterHUD::NewRun && (Game.Story.bHandoff ||
        (bJournal && Game.Phase != Phase::Fighting && !Game.bRetreating)))
    {
        NewShift();
        return;
    }
    if (Game.Story.bHandoff) return;
    if (Action == ChapterHUD::Save)
    {
        FString Message;
        if (Campaign->Write(Game, true, Message)) bCanLoad = true;
        Game.Notify(Message);
        return;
    }
    if (Game.bPackOpen)
    {
        if (Action == ChapterHUD::Dress) Game.Order(EOrder::Dressing);
        else if (Action == ChapterHUD::Reload) Game.Order(EOrder::Reload);
        else if (Action == ChapterHUD::Close || Action == ChapterHUD::Inventory) Game.ClosePack();
        return;
    }
    if (bSkills)
    {
        if (Action == ChapterHUD::Close || Action == ChapterHUD::Skills) bSkills = false;
        if (Action == ChapterHUD::Aid && Game.Order(EOrder::FirstAid)) bSkills = false;
        if (Action == ChapterHUD::Snare && Game.Order(EOrder::Snare)) bSkills = false;
        return;
    }
    if (Action == ChapterHUD::Profile)
    {
        Game.CancelWalk();
        Game.NoticeTime = 0.f;
        HoverProp = EProp::None;
        Hover = INDEX_NONE;
        bJournal = false;
        bProfile = true;
        Draft = Game.Profile;
        return;
    }
    if (Action == ChapterHUD::Journal || Action == ChapterHUD::Close)
    {
        bJournal = Action == ChapterHUD::Journal && !bJournal;
        Game.CancelWalk();
        HoverProp = EProp::None;
        Hover = INDEX_NONE;
        return;
    }
    if (bJournal) return;
    switch (Action)
    {
    case ChapterHUD::Inventory: Game.Order(EOrder::Pack); break;
    case ChapterHUD::Skills:
        Game.CancelWalk();
        Game.NoticeTime = 0.f;
        bSkills = true;
        break;
    case ChapterHUD::Mode: bMelee = !bMelee; break;
    case ChapterHUD::Reload: Game.Order(EOrder::Reload); break;
    case ChapterHUD::Brace: Game.Order(EOrder::Defend); break;
    case ChapterHUD::EndTurn: Game.Order(EOrder::EndTurn); break;
    case ChapterHUD::Engage: Game.Order(EOrder::Engage); break;
    default: break;
    }
}

void ACavePawn::ChapterInput(APlayerController& PC)
{
    if (Game.Busy()) return;
    auto Key = [&PC](FKey K) { return PC.WasInputKeyJustPressed(K); };
    // Let HandleMouse resolve this press against the UI that was visible on click.
    // A simultaneous hotkey must not issue a second order or remove a modal first.
    if (Key(EKeys::LeftMouseButton)) return;
    const bool bCancel = Key(EKeys::BackSpace) || Key(EKeys::RightMouseButton);
    if (Game.bRadioOpen)
    {
        if (bCancel) ActivateUI(ChapterHUD::Close);
        else if (Key(EKeys::One)) ActivateUI(ChapterHUD::Market);
        else if (Key(EKeys::Two)) ActivateUI(ChapterHUD::Nell);
        else if (Key(EKeys::Enter)) ActivateUI(ChapterHUD::Transmit);
        return;
    }
    if (Key(EKeys::F9) || Key(EKeys::F8))
    {
        ActivateUI(Key(EKeys::F9) ? ChapterHUD::Load : ChapterHUD::Checkpoint);
        return;
    }
    if (bProfile)
    {
        if (Key(EKeys::Enter)) ActivateUI(ChapterHUD::Confirm);
        else if (bCancel || Key(EKeys::P)) ActivateUI(ChapterHUD::Close);
        else if (Key(EKeys::One)) ActivateUI(bCreating ? ChapterHUD::Preset1 : ChapterHUD::Plus1);
        else if (Key(EKeys::Two)) ActivateUI(bCreating ? ChapterHUD::Preset2 : ChapterHUD::Plus2);
        else if (Key(EKeys::Three)) ActivateUI(bCreating ? ChapterHUD::Preset3 : ChapterHUD::Plus3);
        else if (!bCreating && Key(EKeys::Four)) ActivateUI(ChapterHUD::QuickReload);
        else if (bCreating)
        {
            if (Key(EKeys::Q)) ActivateUI(ChapterHUD::Plus1);
            else if (Key(EKeys::W)) ActivateUI(ChapterHUD::Plus2);
            else if (Key(EKeys::E)) ActivateUI(ChapterHUD::Plus3);
            else if (Key(EKeys::A)) ActivateUI(ChapterHUD::Minus1);
            else if (Key(EKeys::S)) ActivateUI(ChapterHUD::Minus2);
            else if (Key(EKeys::D)) ActivateUI(ChapterHUD::Minus3);
        }
        return;
    }
    if (Game.Story.bHandoff || Game.Hero.Health == 0)
    {
        if (Key(EKeys::R)) ActivateUI(ChapterHUD::Retry);
        else if (Key(EKeys::N)) ActivateUI(ChapterHUD::NewRun);
        return;
    }
    if (Key(EKeys::F5)) ActivateUI(ChapterHUD::Save);
    else if (bCancel) ActivateUI(ChapterHUD::Close);
    else if (Game.bPackOpen || bSkills)
    {
        if (Key(EKeys::One)) ActivateUI(Game.bPackOpen ? ChapterHUD::Dress : ChapterHUD::Aid);
        else if (Key(EKeys::Two)) ActivateUI(Game.bPackOpen ? ChapterHUD::Reload : ChapterHUD::Snare);
        else if ((Key(EKeys::I) && Game.bPackOpen) || (Key(EKeys::K) && bSkills)) ActivateUI(ChapterHUD::Close);
    }
    else if (Key(EKeys::P)) ActivateUI(ChapterHUD::Profile);
    else if (Key(EKeys::J)) ActivateUI(ChapterHUD::Journal);
    else if (bJournal)
    {
        if (Key(EKeys::N)) ActivateUI(ChapterHUD::NewRun);
    }
    else if (Key(EKeys::I)) ActivateUI(ChapterHUD::Inventory);
    else if (Key(EKeys::K)) ActivateUI(ChapterHUD::Skills);
    else if (Key(EKeys::M)) ActivateUI(ChapterHUD::Mode);
    else if (Key(EKeys::R)) ActivateUI(ChapterHUD::Reload);
    else if (Key(EKeys::B)) ActivateUI(ChapterHUD::Brace);
    else if (Key(EKeys::C)) ActivateUI(ChapterHUD::Engage);
    else if (Key(EKeys::Enter)) ActivateUI(ChapterHUD::EndTurn);
    else if (Key(EKeys::SpaceBar)) Game.Order(bMelee ? EOrder::Strike : EOrder::Shot);
    else if (Key(EKeys::E))
    {
        EProp Target = HoverProp;
        if (Target == EProp::None && Game.InReach(Game.Story.NextProp())) Target = Game.Story.NextProp();
        if (Target == EProp::None)
        {
            float Distance = MAX_flt;
            for (EProp P : { EProp::Rail, EProp::Chest, EProp::Switch, EProp::Radio, EProp::Exit })
            {
                const float D = FVector2D::DistSquared(Game.Hero.Position, FVector2D(ShaftNine::Anchor(P)));
                if (Game.InReach(P) && D < Distance) { Target = P; Distance = D; }
            }
        }
        if (Target == EProp::None) Game.Notify(TEXT("Move closer or point to a fixture."));
        else Game.Interact(Target);
    }
    else if (Game.IsPlayerTurn())
    {
        // Q W / A D / Z X mirror the six neighbors. S also reverses W.
        FIntPoint Step(0,0);
        if (Key(EKeys::Q)) Step = FIntPoint(0,-1);
        else if (Key(EKeys::W)) Step = FIntPoint(1,-1);
        else if (Key(EKeys::A)) Step = FIntPoint(-1,0);
        else if (Key(EKeys::D)) Step = FIntPoint(1,0);
        else if (Key(EKeys::Z) || Key(EKeys::S)) Step = FIntPoint(-1,1);
        else if (Key(EKeys::X)) Step = FIntPoint(0,1);
        if (Step != FIntPoint::ZeroValue)
        {
            const FVector2D Next = Game.Hero.Position + Tactics::HexOffset(Step);
            const FOrderInfo Plan = Game.Quote(EOrder::Move,INDEX_NONE,Next);
            if (Plan.Cost > 1) Game.Notify(TEXT("No direct step. Click to take the detour."));
            else Game.WalkTo(Next);
        }
    }
}

void ACavePawn::PoseProps()
{
    // Only the moving mechanism mesh changes. Quantize the lamp fade and cart travel.
    const int32 Revision = PulseCount + 8 * FMath::RoundToInt(12 * PulseGlow)
        + 128 * FMath::RoundToInt(CartProgress * 32.f) + 8192 * int32(Game.Story.bTags)
        + 16384 * int32(Game.bRetreating) + 32768 * int32(Game.Story.Track)
        + 131072 * int32(Game.Story.Call) + 524288 * int32(Game.bRadioOpen)
        + 1048576 * int32(Game.Story.bUnderstood);
    if (Revision == PropRevision) return;
    PropRevision = Revision;
    Geometry.Clear();
    Geometry.Yaw = 0.f;
    Geometry.LightScale = 1.f;
    CaveScenery::BuildProps(Geometry, Game, PulseCount, PulseGlow, CartProgress);
    Geometry.Upload(*Mechanisms, true);
}

void ACavePawn::TickSignal(float Dt)
{
    if (Game.bRetreating) CartProgress = FMath::Min(1.f, CartProgress + Dt / .8f);
    if (Game.Story.Track == ETrack::Diverted) CartProgress = 1.f;
    PulseGlow = FMath::Max(0.f, PulseGlow - 3.2f * Dt);
    if (Game.Story.bHandoff || Game.Hero.Health == 0 || (PulseCount == 6 && Game.Story.bUnderstood)) return;
    NextKnock -= Dt;
    if (NextKnock > 0.f) return;
    PulseCount = PulseCount % 6 + 1;
    PulseGlow = 1.f;
    NextKnock += PulseCount == 6 ? 5.2f : .65f;
    const float Pitch[] = {1.f, .94f, 1.05f, .9f, 1.03f, .96f};
    Impact(Pitch[PulseCount-1], .75f);
}

// A short struck steel resonance. Each blow starts with its lamp rather than
// following an audio playback cursor, so pausing never loses a count.
void ACavePawn::Impact(float Pitch, float Gain)
{
    if (!GetWorld()->AllowAudioPlayback()) return;
    constexpr int32 Rate = 24000;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(Rate * 3 / 5);
    FRandomStream Noise(97 + PulseCount);
    for (int32 I=0; I<Samples.Num(); ++I)
    {
        const float T = float(I) / Rate, P = T * Pitch * 2.f * PI;
        const float Hit = Noise.FRandRange(-.32f,.32f) * FMath::Exp(-176.f*T);
        const float Ring = .35f * FMath::Sin(217.f*P) * FMath::Exp(-13.f*T)
            + .19f * FMath::Sin(746.f*P) * FMath::Exp(-10.f*T)
            + .13f * FMath::Sin(1568.f*P) * FMath::Exp(-27.f*T);
        Samples[I] = int16(32760.f * Gain * (Hit + Ring));
    }
    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels = 1;
    Wave->Duration = .6f;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num()*sizeof(int16));
    if (UAudioComponent* Voice = UGameplayStatics::SpawnSound2D(this, Wave))
    {
        Voice->FadeOut(.65f,0.f);
    }
}
