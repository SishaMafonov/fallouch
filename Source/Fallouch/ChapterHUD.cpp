#include "ChapterHUD.h"
#include "CaveGameMode.h"
#include "CaveProfile.h"
#include "CaveTactics.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

namespace ChapterHUD
{
    namespace
    {
        using EPhase = FCaveEncounter::EPhase;

        struct FArea
        {
            float X, Y, W, H;

            bool Contains(FVector2D P) const
            {
                return P.X >= X && P.Y >= Y && P.X < X + W && P.Y < Y + H;
            }

            bool Overlaps(const FArea& Other) const
            {
                return X < Other.X+Other.W && Other.X < X+W && Y < Other.Y+Other.H && Other.Y < Y+H;
            }
        };

        // One coordinate system for rendering and hit tests, including non-widescreen views.
        struct FLayout
        {
            float Scale, Width, Height;
            FArea Vitals, Movement, Orders, Keys, Caption, Panel;
            FArea Buttons[Confirm + 1] = {};
            bool bModal, bCaption, bShowCount;

            FLayout(int32 W, int32 H, const ACavePawn& Pawn)
            {
                Scale = FMath::Max(.01f, FMath::Min(W / 1100.f, H / 800.f));
                Width = W / Scale;
                Height = H / Scale;
                const auto& Game = Pawn.Game;
                const bool bFinished = Game.Phase == EPhase::Won || Game.Phase == EPhase::Lost;
                bModal = bFinished || Game.bRadioOpen || Pawn.bJournal || Game.bPackOpen || Pawn.bSkills || Pawn.bProfile;
                bShowCount = !bModal && (!Game.Story.bUnderstood || Pawn.PulseCount < 6 || Pawn.PulseGlow > .01f);
                bCaption = Game.NoticeTime > 0.f || !bModal;
                Vitals = {20, 20, 234, 72};
                Movement = !bModal && Game.IsPlayerTurn() && !Game.Busy()
                    ? FArea{264,20,352,72} : FArea{};
                Orders = {Width-467, 20, 447, 72};
                Keys = {Width*.5f-530, Height-84, 1060, 74};
                Caption = {Keys.X, Height-124, Keys.W, 36};

                const float PH = bFinished ? 326.f : 432.f;
                const float X = (Width-692.f)*.5f, Y = (Height-PH)*.5f;
                Panel = {X, Y, 692.f, PH};
                if (Pawn.bProfile)
                {
                    Panel = {(Width-848.f)*.5f,(Height-624.f)*.5f,848,624};
                    Caption = {Panel.X,Panel.Y+637,Panel.W,40};
                    const float Left = Panel.X, Top = Panel.Y;
                    for (int32 I=0; I<3; ++I)
                    {
                        if (Pawn.bCreating)
                        {
                            Buttons[Preset1+I] = {Left+34+264*I,Top+104,252,64};
                            Buttons[Minus1+I] = {Left+653,Top+204+78*I,46,46};
                        }
                        Buttons[Plus1+I] = {Left+757,Top+204+78*I,46,46};
                    }
                    if (Pawn.bCreating)
                    {
                        Buttons[Checkpoint] = {Left+30,Top+546,204,48};
                        Buttons[Load] = {Left+244,Top+546,200,48};
                    }
                    else
                    {
                        Buttons[QuickReload] = {Left+34,Top+426,780,70};
                        Buttons[Close] = {Left+30,Top+546,204,48};
                    }
                    Buttons[Confirm] = {Left+545,Top+546,272,48};
                }
                else if (bFinished)
                {
                    Buttons[Game.Phase == EPhase::Lost ? Retry : NewRun] = {X+383, Y+246, 275, 49};
                }
                else if (Game.bRadioOpen)
                {
                    Buttons[Market] = {X+33, Y+122, 626, 91};
                    Buttons[Nell] = {X+33, Y+224, 626, 91};
                    Buttons[Close] = {X+33, Y+352, 190, 49};
                    Buttons[Transmit] = {X+336, Y+352, 323, 49};
                }
                else if (Game.bPackOpen || Pawn.bSkills)
                {
                    Buttons[Game.bPackOpen ? Dress : Aid] = {X+33,Y+122,626,91};
                    Buttons[Game.bPackOpen ? Reload : Snare] = {X+33,Y+224,626,91};
                    Buttons[Close] = {X+33,Y+352,190,49};
                }
                else if (Pawn.bJournal)
                {
                    Buttons[Profile] = {X+423,Y+25,236,48};
                    Buttons[Close] = {X+478, Y+352, 181, 49};
                    Buttons[Save] = {X+33, Y+342, 110, 39};
                    Buttons[Load] = {X+150, Y+342, 110, 39};
                    Buttons[Checkpoint] = {X+267, Y+342, 186, 39};
                }
                else
                {
                    Buttons[Profile] = Vitals;
                    Buttons[Journal] = {Orders.X+327, 32, 106, 48};
                    const float Row = Keys.Y+8;
                    Buttons[Mode] = {Keys.X+205,Row,160,58};
                    Buttons[Reload] = {Keys.X+372,Row,112,58};
                    Buttons[Inventory] = {Keys.X+492,Row,138,58};
                    Buttons[Skills] = {Keys.X+638,Row,100,58};
                    if (Game.IsTactical()) Buttons[Brace] = {Keys.X+746,Row,110,58};
                    Buttons[Game.IsTactical() ? EndTurn : Engage] = {Keys.X+870,Row,180,58};
                }
            }

            bool Enabled(int32 Id, const ACavePawn& Pawn) const
            {
                const auto& Game = Pawn.Game;
                if (Id == Transmit) return Pawn.Selection != ECall::None;
                if (Id == Engage && Game.Story.Track != ETrack::Unsafe) return false;
                if ((Id >= Inventory || Id == Journal) && Game.Busy()) return false;
                if (Id < Minus1) return true;

                const auto& Draft = Pawn.Draft;
                if (Id == Confirm) return Pawn.bCreating ? Draft.PointsLeft() == 0 : Pawn.bUpgradePending;
                if (Id <= Minus3) return Pawn.bCreating && Draft.Rank(Id-Minus1) > 0;
                if (Pawn.bCreating) return Id <= Plus3 && Draft.PointsLeft() > 0 && Draft.Rank(Id-Plus1) < 2;
                if (Game.Profile.Credits(Game.Story.Rewards.Num()) < 2) return false;
                if (Id == QuickReload) return !Game.Profile.bQuickReload;
                return Game.Profile.Rank(Id-Plus1) < 3;
            }

            int32 Pick(FVector2D Mouse, const ACavePawn& Pawn) const
            {
                const FVector2D P = Mouse / Scale;
                for (int32 I=Market; I<=Confirm; ++I)
                {
                    if (Buttons[I].Contains(P)) return Enabled(I,Pawn) ? I : Blocked;
                }
                if (bModal || Vitals.Contains(P) || Movement.Contains(P) || Orders.Contains(P) || Keys.Contains(P)
                    || (bCaption && Caption.Contains(P))) return Blocked;
                return World;
            }
        };

        const FLinearColor Coal(FColor(14,19,21,244));
        const FLinearColor Rim(FColor(87,97,96));
        const FLinearColor Edge(FColor(50,62,64));
        const FLinearColor Ink(FColor(27,35,36));
        const FLinearColor Parchment(FColor(241,232,206));
        const FLinearColor Brass(FColor(244,182,89));
        const FLinearColor Copper(FColor(153,101,49));
        const FLinearColor Mint(FColor(137,224,193));
        const FLinearColor Violet(FColor(194,157,255));
        const FLinearColor Alert(FColor(255,123,83));
        const FLinearColor Faded(FColor(183,195,191));

        class FOverlay
        {
            ACaveHUD& HUD;
            UCanvas& ScreenCanvas;
            const ACavePawn& Pawn;
            const FCaveEncounter& Game;
            const FCampaignState& Story;
            FLayout L;
            int32 HotButton = World;
            bool bHasAttackMove = false;
            // Rebuilt each frame only for a hovered violet floor tile.
            TArray<FOrderInfo> Targets;
            TArray<FArea,TInlineAllocator<2>> TargetAreas;

            void Box(float X, float Y, float W, float H, FLinearColor Color) const
            {
                const float S = L.Scale;
                HUD.DrawRect(Color, FMath::RoundToFloat(X*S), FMath::RoundToFloat(Y*S),
                    FMath::Max(1.f,FMath::RoundToFloat(W*S)), FMath::Max(1.f,FMath::RoundToFloat(H*S)));
            }

            void Line(float X1, float Y1, float X2, float Y2, float Weight, FLinearColor Color) const
            {
                const float S = L.Scale;
                HUD.DrawLine(X1*S, Y1*S, X2*S, Y2*S, Color, FMath::Max(1.f, Weight*S));
            }

            void Label(const FString& Text, float X, float Y, float MaxWidth, float Height,
                FLinearColor Color, bool bCenter = false) const
            {
                if (Text.IsEmpty()) return;
                UFont* Font = GEngine->GetLargeFont();
                float W = 0.f, H = 0.f;
                HUD.GetTextSize(Text, W, H, Font);
                const float Factor = FMath::Min(MaxWidth/FMath::Max(W,1.f), Height/FMath::Max(H,1.f));
                if (bCenter) X += (MaxWidth-W*Factor)*.5f;
                Y += (Height-H*Factor)*.5f;
                HUD.DrawText(Text, Color, FMath::RoundToFloat(X*L.Scale),
                    FMath::RoundToFloat(Y*L.Scale), Font, Factor*L.Scale);
            }

            void Plate(const FArea& A, FLinearColor Accent, FLinearColor Body = Coal) const
            {
                Box(A.X-1, A.Y+2, A.W+2, A.H+2, FLinearColor(0,0,0,.5f));
                Box(A.X, A.Y, A.W, A.H, Body);
                Box(A.X, A.Y, A.W, 1, Rim);
                Box(A.X, A.Y, 4, A.H, Accent);
                Box(A.X+4, A.Y+1, 1, A.H-1, Edge);
            }

            void Button(EHit Id, const FString& Text, bool bPrimary = false, bool bEnabled = true) const
            {
                const FArea A = L.Buttons[Id];
                const bool bHover = bEnabled && HotButton == Id;
                const bool bLight = bEnabled && (bPrimary || bHover);
                Box(A.X, A.Y, A.W, A.H, bLight ? Copper : Rim);
                Box(A.X+1, A.Y+1, A.W-2, A.H-3, bLight ? (bHover ? Parchment : Brass) : Edge);
                Label(Text, A.X+10, A.Y+11, A.W-20, 23, bLight ? Ink : bEnabled ? Parchment : Faded, true);
            }

            void Instruments() const
            {
                const float X = L.Vitals.X, Y = L.Vitals.Y;
                const FLinearColor Color = Game.Hero.Health <= 30 ? Alert : Brass;
                const bool bReady = Game.Profile.Credits(Story.Rewards.Num()) >= 2 && !Game.Busy();
                Plate(L.Vitals, Color, HotButton == Profile ? Edge : Coal);
                Box(X+17,Y+8,26,26,bReady ? Mint : Rim);
                Label(TEXT("P"),X+17,Y+10,26,21,bReady ? Ink : Parchment,true);
                Label(bReady ? FString(TEXT("Train +")) : Game.Profile.Name(),
                    X+52,Y+10,89,22,bReady ? Mint : Parchment);
                Label(FString::Printf(TEXT("%d HP"), Game.Hero.Health), X+146, Y+13, 72, 20, Color, true);
                for (int32 I=0; I<20; ++I)
                {
                    Box(X+18+I*10, Y+44, 8, 12, I*5 < Game.Hero.Health ? Color : Edge);
                }

                if (L.Movement.W > 0)
                {
                    const float Left = L.Movement.X;
                    const FLinearColor Hue = Game.AP > 0 ? Mint : Faded;
                    Plate(L.Movement,Hue);
                    const FString Range = Game.AP > 0 ? FString::Printf(TEXT("Move up to %d %s"),
                        Game.AP,Game.AP == 1 ? TEXT("hex") : TEXT("hexes")) : FString(TEXT("No movement"));
                    Box(Left+18,Y+15,12,12,Hue);
                    Label(Range,Left+40,Y+9,169,22,Hue);
                    const FLinearColor Mark = bHasAttackMove ? Violet : Faded;
                    const TCHAR* Attack = Pawn.bMelee
                        ? (bHasAttackMove ? TEXT("Move + strike") : TEXT("No strike after move"))
                        : (bHasAttackMove ? TEXT("Move + shoot") : TEXT("No shot after move"));
                    for (int32 I=-3; I<=3; ++I)
                    {
                        const float Half = 7.f-2.f*FMath::Abs(I);
                        Box(Left+24-Half,Y+49+2*I,Half*2,2+1.f/L.Scale,Mark);
                    }
                    Label(Attack,Left+40,Y+38,169,22,Mark);
                    Box(Left+220,Y+12,1,48,Rim);
                    Label(TEXT("Shift + click"),Left+228,Y+11,116,20,Parchment,true);
                    Label(TEXT("Select floor"),Left+228,Y+39,116,19,Faded,true);
                }

                const bool bCombat = Game.IsTactical();
                const bool bEnemy = bCombat && !Game.IsPlayerTurn();
                const FLinearColor Signal = bEnemy ? Alert : Mint;
                Plate(L.Orders, Signal);
                FString Status = Game.bRetreating ? TEXT("SIDING ACTIVE")
                    : Game.Phase == EPhase::Ready ? TEXT("THE EMPTY SHIFT") : TEXT("TRACK SECURE");
                if (bCombat)
                {
                    Status = bEnemy ? FString::Printf(TEXT("ROUND %d    /    CRAWLER %d"),Game.Round,Game.Actor)
                        : FString::Printf(TEXT("ROUND %d    /    YOUR TURN"), Game.Round);
                }
                Label(Status, L.Orders.X+18, Y+9, 292, 18, Signal);
                Label(Game.bRetreating ? FString(TEXT("Wait for the gate.")) : Story.Objective(),
                    L.Orders.X+18, Y+32, 296, 24, Parchment);
                Button(Journal, TEXT("J   Journal"), false, !Game.Busy());
                ActionBar();
            }

            FString Cost(int32 Amount) const
            {
                return Game.IsTactical() ? FString::Printf(TEXT("%d AP"), Amount) : FString(TEXT("Free"));
            }

            void Control(EHit Id, const FString& Title, const FString& Detail, bool bEnabled = true) const
            {
                const FArea A = L.Buttons[Id];
                const bool bHot = Id == HotButton && bEnabled;
                const bool bPrimary = bEnabled && (Id == EndTurn || bHot);
                const FLinearColor Mark = bPrimary ? (bHot ? Parchment : Brass) : Rim;
                Box(A.X,A.Y,A.W,A.H,Mark);
                Box(A.X+1,A.Y+1,A.W-2,A.H-4,bPrimary ? Mark : bEnabled ? Edge : Ink);
                Label(Title,A.X+7,A.Y+5,A.W-14,22,bPrimary ? Ink : bEnabled ? Parchment : Faded,true);
                Label(Detail,A.X+7,A.Y+30,A.W-14,19,bPrimary ? Ink : bEnabled ? Brass : Faded,true);
            }

            void ActionBar() const
            {
                const float X = L.Keys.X+17, Y = L.Keys.Y;
                const bool bCombat = Game.IsTactical();
                const bool bEnemy = bCombat && !Game.IsPlayerTurn();
                const bool bIdle = !Game.Busy();
                Plate(L.Keys, bEnemy ? Alert : bCombat ? Mint : Rim);
                if (bCombat)
                {
                    const FLinearColor Color = bEnemy ? Alert : Game.AP > 0 ? Mint : Brass;
                    Label(FString::Printf(TEXT("%d / %d AP"), Game.AP,Tactics::MaxAP),X,Y+9,101,25,Color);
                    const TCHAR* State = bEnemy ? TEXT("Enemy") : Game.bGuard ? TEXT("Braced")
                        : Game.bWalking ? TEXT("Moving") : TEXT("Miner");
                    Label(State,X+108,Y+12,71,20,Faded,true);
                    for (int32 I=0; I<Tactics::MaxAP; ++I)
                    {
                        const float Span = 180.f/Tactics::MaxAP;
                        Box(X+I*Span,Y+43,Span-4,15,I<Game.AP ? Color : Edge);
                    }
                }
                else
                {
                    Label(TEXT("EXPLORE"),X,Y+10,176,22,Mint,true);
                    Label(TEXT("WASD    Move"),X,Y+38,176,20,Parchment,true);
                }

                const int32 AttackCost = Pawn.bMelee ? Tactics::Strike : Tactics::Shot;
                const FString Weapon = Pawn.bMelee ? TEXT("M    Melee") : TEXT("M    Rivet gun");
                Control(Mode,Weapon,FString::Printf(TEXT("Attack   %d AP"),AttackCost),bIdle);
                Control(Reload,TEXT("R   Reload"),Cost(Game.ReloadCost()),bIdle);
                Control(Inventory,TEXT("I   Inventory"),TEXT("Open   ")+Cost(Tactics::Pack),bIdle);
                const FString SkillCost = Game.SnareCost() == Tactics::FirstAid
                    ? FString::Printf(TEXT("Use  %d AP"),Tactics::FirstAid)
                    : FString::Printf(TEXT("%d / %d AP"),Tactics::FirstAid,Game.SnareCost());
                Control(Skills,TEXT("K   Skills"),bCombat ? SkillCost : FString(TEXT("Browse")),bIdle);
                if (bCombat)
                {
                    Control(Brace,TEXT("B   Brace"),Game.bGuard ? FString(TEXT("Braced")) : Cost(Tactics::Defend),bIdle);
                    Control(EndTurn,TEXT("Enter   End turn"), bEnemy ? TEXT("Enemy turn") :
                        Game.bWalking ? TEXT("Moving") : Game.AP > 0 ? TEXT("Pass remaining AP") : TEXT("Out of AP"), bIdle);
                }
                else
                {
                    Label(TEXT("DRESSINGS"),L.Keys.X+748,Y+15,106,17,Faded,true);
                    Label(FString::FromInt(Game.Dressings),L.Keys.X+748,Y+35,106,22,Brass,true);
                    const bool bCanStart = bIdle && Story.Track == ETrack::Unsafe;
                    Control(Engage,bCanStart ? TEXT("C   Start combat") : TEXT("Combat off"),
                        bCanStart ? TEXT("You act first") : Game.bRetreating ? TEXT("Diverting") : TEXT("Track secure"),bCanStart);
                }
            }

            void Message() const
            {
                if (!L.bCaption) return;
                if (!Pawn.bProfile && (Pawn.bJournal || Story.bHandoff) && Game.Notice == Story.Reply()) return;
                const FArea& A = L.Caption;
                const float Width = A.W - (L.bShowCount ? 277.f : 0.f);
                Plate({A.X,A.Y,Width,A.H},Game.NoticeTime > 0.f ? Brass : Rim);
                const float Ammo = L.bModal ? 0.f : 202.f;
                if (!L.bModal)
                {
                    Label(FString::Printf(TEXT("Rivets    %d/%d   +%d"), Game.Magazine,Tactics::Clip,Game.Reserve),
                        A.X+13,A.Y+7,176,21,Game.Magazine ? Brass : Alert,true);
                    Box(A.X+Ammo-2,A.Y+7,1,22,Rim);
                }
                if (Game.NoticeTime > 0.f)
                {
                    Label(Game.Notice, A.X+Ammo+11, A.Y+7, Width-Ammo-22, 21, Parchment, true);
                }
                else
                {
                    const TCHAR* Help = Game.IsTactical()
                        ? TEXT("Click   Move / attack       E   Use       Space   Attack nearest       RMB   Cancel")
                        : TEXT("Click   Walk / use       E   Inspect       Space   Attack       RMB   Cancel");
                    Label(Help,A.X+Ammo+11,A.Y+7,Width-Ammo-22,20,Parchment,true);
                }
                if (!L.bShowCount) return;

                const float Left = A.X+A.W-273.f;
                Plate({Left,A.Y,273.f,A.H},Mint);
                const int32 Count = FMath::Clamp(Pawn.PulseCount,0,6);
                Label(FString::Printf(TEXT("Rail knocks   %d/6"),Count),Left+14,A.Y+7,151,21,Parchment);
                for (int32 I=0; I<6; ++I)
                {
                    const float Flash = I == Count-1 ? 5.f*Pawn.PulseGlow : 0.f;
                    Box(Left+175+15*I,A.Y+11-Flash,11,14+2*Flash,I<Count ? Mint : Edge);
                }
            }

            // Orthographic projection gives every cell the same six screen offsets.
            // Batch the grid as translucent triangles. Canvas lines ignore alpha.
            void DrawMovement()
            {
                const FTexture* White = ScreenCanvas.DefaultTexture ? ScreenCanvas.DefaultTexture->GetResource() : nullptr;
                if (!White) return;
                const TArray<FHexCell> Cells = Game.MovementGrid();
                if (!Cells.Num()) return;

                auto Floor = [this](FVector2D P) { return FVector2D(HUD.Project(FVector(P, 0.f))); };
                const FVector2D Origin = Floor(FVector2D::ZeroVector);
                const FVector2D Radius(Tactics::Pace / FMath::Sqrt(3.f), 0.f);
                FVector2D Corners[6];
                for (int32 I=0; I<6; ++I)
                {
                    Corners[I] = Floor(Radius.GetRotated(30.f+I*60.f)) - Origin;
                }
                // Neighbors across edges 30-90, 90-150, etc. in world XY.
                const FIntPoint Across[] = {{0,1},{-1,1},{-1,0},{0,-1},{1,-1},{1,0}};
                enum class ERange : uint8 { Outside, Move, Attack };
                const EOrder Weapon = Pawn.bMelee ? EOrder::Strike : EOrder::Shot;
                TMap<FIntPoint, ERange> Range;
                Range.Reserve(Cells.Num());
                for (const FHexCell& Cell : Cells)
                {
                    ERange Kind = ERange::Outside;
                    if (Game.AP > 0 && Cell.Steps <= Game.AP)
                    {
                        Kind = Game.CanAttackAfterMove(Cell,Weapon) ? ERange::Attack : ERange::Move;
                        bHasAttackMove |= Kind == ERange::Attack;
                    }
                    Range.Add(Cell.Axial,Kind);
                }

                FCanvasTriangleItem Batch(Origin,Origin,Origin,White);
                Batch.BlendMode = SE_BLEND_Translucent;
                Batch.TriangleList.Reset(Cells.Num()*18);
                auto Triangle = [&](FVector2D A, FVector2D B, FVector2D C, FLinearColor Color)
                {
                    auto& Tri = Batch.TriangleList.AddDefaulted_GetRef();
                    Tri.V0_Pos = A;
                    Tri.V1_Pos = B;
                    Tri.V2_Pos = C;
                    Tri.V0_UV = Tri.V1_UV = Tri.V2_UV = FVector2D::ZeroVector;
                    Tri.V0_Color = Tri.V1_Color = Tri.V2_Color = Color;
                };
                auto EdgeStrip = [&](FVector2D A, FVector2D B, float Weight, FLinearColor Color)
                {
                    const FVector2D Side(B.Y-A.Y, A.X-B.X);
                    const FVector2D N = Side.GetSafeNormal() * (.5f * FMath::Max(1.f,Weight*L.Scale));
                    Triangle(A-N,A+N,B+N,Color);
                    Triangle(A-N,B+N,B-N,Color);
                };
                const bool bPath = HotButton == World && Pawn.PreviewPath.Num() > 0 && Game.AP > 0;
                for (const FHexCell& Cell : Cells)
                {
                    const FVector2D Center = Floor(Cell.Center);
                    const ERange Kind = Range.FindChecked(Cell.Axial);
                    const bool bReachable = Kind != ERange::Outside;
                    const bool bAttack = Kind == ERange::Attack;
                    const bool bGoal = bPath && Cell.Center.Equals(Pawn.PreviewPath.Last(),1.f);
                    const FLinearColor GoalTint = bReachable ? Brass : Alert;
                    if (bGoal && bAttack && Pawn.HoverProp == EProp::None)
                        Targets = Game.AttacksAfterMove(Cell,Weapon);
                    const FLinearColor Fill = bAttack ? Violet.CopyWithNewOpacity(.25f)
                        : bGoal ? GoalTint.CopyWithNewOpacity(.24f) : Mint.CopyWithNewOpacity(.095f);
                    for (int32 I=0; I<6; ++I)
                    {
                        const FVector2D A = Center+Corners[I], B = Center+Corners[(I+1)%6];
                        if ((bReachable && Cell.Steps > 0) || bGoal)
                        {
                            Triangle(Center,A,B,Fill);
                        }
                        const ERange* Neighbor = Range.Find(Cell.Axial+Across[I]);
                        if (!Neighbor || I < 3) // Draw a shared edge once.
                        {
                            const bool bRim = bReachable != (Neighbor && *Neighbor != ERange::Outside);
                            const bool bAttackRim = bAttack != (Neighbor && *Neighbor == ERange::Attack);
                            const FLinearColor Tint = bRim ? Mint.CopyWithNewOpacity(.77f)
                                : bAttackRim ? Violet.CopyWithNewOpacity(.95f)
                                : bAttack ? Violet.CopyWithNewOpacity(.52f)
                                : bReachable ? Mint.CopyWithNewOpacity(.36f) : Faded.CopyWithNewOpacity(.17f);
                            EdgeStrip(A,B,bRim || bAttackRim ? 2.2f : 1.15f,Tint);
                        }
                        if (bGoal)
                        {
                            EdgeStrip(Center+Corners[I]*.87f,Center+Corners[(I+1)%6]*.87f,2.7f,GoalTint);
                        }
                    }
                    if (bAttack)
                    {
                        // Repeat the legend's diamond so the distinction survives desaturation.
                        for (float Size : {5.f,3.5f})
                        {
                            const FVector2D X(Size*L.Scale,0), Y(0,Size*L.Scale);
                            const FLinearColor Color = Size > 4.f ? Coal : Violet;
                            Triangle(Center-X,Center-Y,Center+X,Color);
                            Triangle(Center-X,Center+X,Center+Y,Color);
                        }
                    }
                }
                ScreenCanvas.DrawItem(Batch);
                if (!bPath) return;

                // Show the exact ordered steps used by the quote and execution.
                FVector2D From = Game.Hero.Position;
                int32 Step = 0;
                for (const FVector2D To : Pawn.PreviewPath)
                {
                    const FLinearColor StepTint = ++Step <= Game.AP ? Brass : Alert;
                    const FVector2D Start = Floor(From)/L.Scale;
                    const FVector2D End = Floor(To)/L.Scale;
                    const float Length = FVector2D::Distance(Start,End);
                    const int32 Count = FMath::CeilToInt(Length / 13.f);
                    for (int32 I=0; I<Count; ++I)
                    {
                        const FVector2D Dot = Start + (End-Start)*((I+.5f)/Count);
                        Box(Dot.X-3,Dot.Y-3,6,6,Coal);
                        Box(Dot.X-2,Dot.Y-2,4,4,StepTint);
                    }
                    Box(End.X-5,End.Y-5,10,10,Coal);
                    Box(End.X-3,End.Y-3,6,6,StepTint);
                    From = To;
                }
            }

            void DrawTargets()
            {
                // Outline the shell on the same plane as the floor grid. A dark
                // underlay keeps the lavender arcs visible over lamps and rails.
                TArray<FArea,TInlineAllocator<2>> Badges;
                for (const FOrderInfo& Option : Targets)
                {
                    const auto& Bug = Game.Enemies[Option.Target];
                    auto Screen = [&](float Z)
                    {
                        return FVector2D(HUD.Project(FVector(Bug.Position,Z))) / L.Scale;
                    };
                    const FVector2D Center = Screen(24.f);
                    const FVector2D Radius = FVector2D(HUD.Project(FVector(Bug.Position+FVector2D(118,118),24.f)))
                        / L.Scale - Center;
                    for (int32 I=0; I<48; ++I)
                    {
                        if (I%12 < 2 || I%12 >= 10) continue;
                        const FVector2D A = Center + Radius * FVector2D(1,0).GetRotated(I*7.5f);
                        const FVector2D B = Center + Radius * FVector2D(1,0).GetRotated((I+1)*7.5f);
                        Line(A.X,A.Y,B.X,B.Y,5.f,Coal);
                        Line(A.X,A.Y,B.X,B.Y,2.5f,Violet);
                    }

                    // Keep the health bar and any snare label visible, even with adjacent crawlers.
                    const FVector2D Top = Screen(145.f);
                    FArea Badge{Top.X-37.f,Top.Y-(Bug.bSnared ? 72.f : 44.f),74.f,30.f};
                    if (Badge.Y < 99.f)
                    {
                        Badge.X += Top.X < L.Width*.5f ? 101.f : -101.f;
                        Badge.Y = 99.f;
                    }
                    for (const FArea& Used : Badges)
                    {
                        if (!Badge.Overlaps(Used)) continue;
                        Badge.X = Badge.X < Used.X ? Used.X-Badge.W-5.f : Used.X+Used.W+5.f;
                    }
                    Badges.Add(Badge);
                    TargetAreas.Add(FArea{FMath::Min(Center.X-Radius.X,Badge.X)-4.f,Badge.Y-4.f,
                        FMath::Max(Center.X+Radius.X,Badge.X+Badge.W)-FMath::Min(Center.X-Radius.X,Badge.X)+8.f,
                        Center.Y+Radius.Y-Badge.Y+8.f});
                }

                for (int32 I=0; I<Badges.Num(); ++I)
                {
                    const FArea& B = Badges[I];
                    const auto& Bug = Game.Enemies[Targets[I].Target];
                    const FVector2D Pin = FVector2D(HUD.Project(FVector(Bug.Position,145.f))) / L.Scale;
                    if (FMath::Abs(Pin.X-B.X-B.W*.5f) > 1.f)
                    {
                        const float End = Pin.X + (Pin.X < B.X ? 1.f : -1.f)*(Bug.bSnared ? 59.f : 30.f);
                        Line(B.X+B.W*.5f,B.Y+B.H*.5f,End,Pin.Y,3.f,Coal);
                        Line(B.X+B.W*.5f,B.Y+B.H*.5f,End,Pin.Y,1.5f,Violet);
                    }
                    Box(B.X-2,B.Y-2,B.W+4,B.H+5,Coal);
                    Box(B.X,B.Y,B.W,B.H,Violet);
                    const float X = B.X+14, Y = B.Y+15;
                    Box(X-7,Y-1,14,2,Ink);
                    Box(X-1,Y-7,2,14,Ink);
                    Box(X-3,Y-3,6,6,Violet);
                    Box(X-1,Y-1,2,2,Ink);
                    Label(FString::Printf(TEXT("%d%%"),Targets[I].Chance),B.X+23,B.Y+2,B.W-27,25,Ink,true);
                }
            }

            void Preview(FVector2D Mouse) const
            {
                if (Game.Busy() || HotButton != World || Pawn.Preview.IsEmpty()) return;
                FVector2D P = Mouse/L.Scale;
                float W = 0.f, H = 0.f;
                FString Detail = Pawn.Preview;
                if (Targets.Num())
                {
                    Detail += FString::Printf(TEXT("   /   %d AP left   /   %s"),Game.AP-Pawn.PreviewPath.Num(),
                        Pawn.bMelee ? TEXT("Can strike") : TEXT("Can shoot"));
                }
                HUD.GetTextSize(Detail,W,H,GEngine->GetLargeFont());
                const float Width = FMath::Clamp(W*20.f/FMath::Max(H,1.f)+28.f,146.f,665.f);
                const float Right = FMath::Min(P.X+20,L.Width-10-Width);
                const float Left = FMath::Max(10.f,P.X-20-Width);
                float X = P.X+20+Width <= L.Width-10 ? Right : Left;
                float Y = FMath::Clamp(P.Y+22.f,101.f,L.Caption.Y-43.f);
                // A long movement tooltip must not cover an enemy's hit chance.
                for (const FArea& Avoid : TargetAreas)
                {
                    if (!Avoid.Overlaps({X,Y,Width,36})) continue;
                    const float Other = X == Right ? Left : Right;
                    if (!TargetAreas.ContainsByPredicate([&](const FArea& A){return A.Overlaps({Other,Y,Width,36});}))
                    {
                        X = Other;
                        break;
                    }
                    Y = L.Caption.Y-43.f;
                }
                Plate({X,Y,Width,36},Targets.Num() ? Violet : Brass);
                Label(Detail,X+12,Y+7,Width-24,20,Parchment,true);
            }

            void Guide() const
            {
                const EProp Prop = Pawn.HoverProp != EProp::None ? Pawn.HoverProp : Game.Pending;
                const EProp Objective = Story.NextProp();
                if (Prop == EProp::None && (Objective == EProp::None || Game.bRetreating)) return;
                const bool bFocus = Prop != EProp::None;
                const EProp Target = bFocus ? Prop : Objective;
                // Clear the chest's stenciled board and tunnel lamp at both camera widths.
                const float Lift = Target == EProp::Exit ? 124.f : Target == EProp::Chest ? 104.f : 64.f;
                const FVector Screen = HUD.Project(ShaftNine::Anchor(Target) + FVector::UpVector*Lift);
                const float X = Screen.X / L.Scale;
                const float Y = Screen.Y / L.Scale - 6.f;
                const FLinearColor Tint = bFocus ? Parchment : Brass;
                for (float Sign : {-1.f, 1.f})
                {
                    Line(X+Sign*10,Y-8,X,Y,7,Coal);
                    Line(X+Sign*10,Y-9,X,Y-1,3,Tint);
                }
                if (bFocus)
                {
                    const FString Prompt = Game.Pending == Target ? TEXT("Approaching  ") : TEXT("E   ");
                    // IX is high enough for its tooltip to collide with the orders panel.
                    const bool bNearOrders = Y-54 < L.Orders.Y+L.Orders.H+8 && X+102 > L.Orders.X;
                    const float Left = bNearOrders ? FMath::Min(X-220.f, L.Orders.X-216.f) : X-102.f;
                    const bool bNearLegend = L.Movement.W > 0 && Left < L.Movement.X+L.Movement.W+8;
                    const float Top = FMath::Max(bNearLegend ? 100.f : 12.f,bNearOrders ? Y-26.f : Y-54.f);
                    Plate({Left,Top,204,36}, Mint);
                    Label(Prompt+ShaftNine::Label(Target), Left+8,Top+7,188,21,Parchment,true);
                }
            }
            void Channel(EHit Id, const TCHAR* Key, const TCHAR* Name, const TCHAR* Effect, bool bSelected) const
            {
                const FArea A = L.Buttons[Id];
                const FLinearColor Color = bSelected ? Mint : HotButton == Id ? Brass : Rim;
                Box(A.X, A.Y, A.W, A.H, Color);
                Box(A.X+2, A.Y+2, A.W-4, A.H-4, bSelected ? FLinearColor(FColor(26,53,49)) : Ink);
                Box(A.X+16, A.Y+21, 48, 48, Color);
                Label(Key, A.X+16, A.Y+29, 48, 30, Coal, true);
                Label(Name, A.X+83, A.Y+14, A.W-108, 27, bSelected ? Mint : Parchment);
                Label(Effect, A.X+83, A.Y+49, A.W-103, 22, Parchment);
            }

            void Receiver() const
            {
                const float X = L.Panel.X, Y = L.Panel.Y;
                const bool bMarket = Pawn.Selection == ECall::Public, bNell = Pawn.Selection == ECall::Private;
                Plate(L.Panel, Mint);
                Label(TEXT("SHAFT   IX     /     DISPATCH RADIO"), X+34, Y+26, 369, 18, Mint);
                Label(TEXT("Who should hear the call?"), X+32, Y+57, 464, 34, Parchment);

                // Two tuning bands, separated by the parked position of the needle.
                Box(X+520, Y+31, 138, 56, Copper);
                Box(X+522, Y+33, 134, 52, Parchment);
                for (int32 I=0; I<21; ++I)
                {
                    Box(X+529+I*6, Y+37, 2, I%5 == 0 ? 14 : 6, Ink);
                }
                Line(X+589, Y+81, X+(bMarket ? 546 : bNell ? 632 : 589), Y+40, 3, FLinearColor(FColor(172,49,26)));
                Box(X+581,Y+75,16,10,Ink);

                Channel(Market, TEXT("1"), TEXT("Warn the market"),
                    TEXT("Orrin evacuates the stalls and sends dockhands."), bMarket);
                const int32 Help = Game.PrivateCallSupport();
                const FString Outcome = Help == 3 ? TEXT("Workshop, dockhands and a confession (Persuasion 3).")
                    : Help == 2 ? TEXT("Workshop and dockhands through Persuasion 2.")
                    : Help == 1 ? TEXT("Workshop access. The tags bring dockhands.")
                    : FString::Printf(TEXT("Workshop only. Help needs tags or Persuasion 2 (you have %d)."),
                        Game.Profile.Rank(2));
                Channel(Nell, TEXT("2"), TEXT("Call Nell alone   /   No market warning"), *Outcome, bNell);
                Button(Close, TEXT("Backspace   Cancel"));
                Button(Transmit, bMarket ? TEXT("Enter   Warn the market") : bNell ? TEXT("Enter   Call Nell alone")
                    : TEXT("Select a channel"), true, bMarket || bNell);
            }

            FString TrackNote() const
            {
                if (Game.bRetreating) return TEXT("The cart is drawing the crawlers into the siding.");
                if (Story.Track == ETrack::Cleared) return TEXT("Both crawlers are down.");
                if (Story.Track == ETrack::Diverted) return TEXT("Siding shut. The line is clear.");
                if (Game.Phase == EPhase::Fighting) return TEXT("Under attack. The siding switch can still draw them away.");
                return TEXT("Crossing the marked line or firing will draw the crawlers.");
            }

            void Option(EHit Id, EOrder Order, const TCHAR* Key, const FString& Name,
                const TCHAR* Description, const FString& Uses, int32 Price) const
            {
                const FArea A = L.Buttons[Id];
                const FOrderInfo Info = Game.Quote(Order);
                const FLinearColor Color = HotButton == Id ? Brass : Info.bValid ? Mint : Rim;
                Box(A.X,A.Y,A.W,A.H,Color);
                Box(A.X+2,A.Y+2,A.W-4,A.H-4,Ink);
                Box(A.X+16,A.Y+21,48,48,Color);
                Label(Key,A.X+16,A.Y+29,48,30,Coal,true);
                Label(Name,A.X+81,A.Y+12,297,26,Info.bValid ? Parchment : Faded);
                Label(Uses,A.X+391,A.Y+15,134,20,Faded,true);
                const FString ActionCost = Id == Snare && !Game.IsTactical()
                    ? FString::Printf(TEXT("%d AP"),Price) : Cost(Price);
                Label(ActionCost,A.X+535,A.Y+13,76,23,Brass,true);
                const FString Detail = HotButton == Id && !Info.bValid ? Info.Text : FString(Description);
                Label(Detail,A.X+81,A.Y+51,528,21,Faded);
            }

            void Equipment() const
            {
                const float X = L.Panel.X, Y = L.Panel.Y;
                const bool bInventory = Game.bPackOpen;
                Plate(L.Panel,Mint);
                const FString Turn = Game.IsTactical()
                    ? FString::Printf(TEXT("ROUND %d    /    YOUR TURN"), Game.Round) : FString(TEXT("EXPLORATION"));
                Label(Turn,X+34,Y+24,350,18,Mint);
                Label(bInventory ? TEXT("Inventory") : TEXT("Field skills"),X+33,Y+53,310,36,Parchment);
                Label(FString::Printf(TEXT("%d / %d HP"),Game.Hero.Health,Game.HeroMaxHealth),
                    X+476,Y+24,181,20,Brass,true);
                const FString Points = Game.IsTactical()
                    ? FString::Printf(TEXT("%d / %d AP"), Game.AP,Tactics::MaxAP) : FString(TEXT("Free actions"));
                Label(Points,X+476,Y+57,181,24,Mint,true);

                if (bInventory)
                {
                    Option(Dress,EOrder::Dressing,TEXT("1"),TEXT("Use dressing"),TEXT("Restore up to 40 HP."),
                        FString::Printf(TEXT("%d in pack"),Game.Dressings),Tactics::Dressing);
                    Option(Reload,EOrder::Reload,TEXT("2"),TEXT("Reload rivet gun"),
                        TEXT("Fill the magazine from your reserve."),
                        FString::Printf(TEXT("%d/%d   +%d"),Game.Magazine,Tactics::Clip,Game.Reserve),Game.ReloadCost());
                }
                else
                {
                    Option(Aid,EOrder::FirstAid,TEXT("1"),TEXT("First aid"),
                        *FString::Printf(TEXT("Restore up to %d HP once per shift."),Game.AidHealth()),
                        Game.bAidUsed ? TEXT("Used") : TEXT("1 use"),Tactics::FirstAid);
                    Option(Snare,EOrder::Snare,TEXT("2"),TEXT("Rigging   /   Snare"),
                        TEXT("In combat, the nearest visible crawler skips its next turn."),
                        Game.bSnareUsed ? TEXT("No kit") : TEXT("1 kit"),Game.SnareCost());
                }
                Button(Close,TEXT("Backspace   Close"));
                const TCHAR* Note = bInventory
                    ? (Story.bTags ? TEXT("Evidence    /    Six dated shift tags") : TEXT("No evidence collected"))
                    : TEXT("Choose a skill to use it now.");
                Label(Note,X+241,Y+364,419,21,Faded,true);
            }

            // Stamped trade symbols share the same plate and clipping margins as the number keys.
            void TradeMark(int32 Index, float X, float Y, FLinearColor Hue) const
            {
                if (Index == 0) // Pick
                {
                    Line(X-11,Y+14,X+8,Y-9,5,Hue);
                    Line(X-10,Y-12,X+5,Y-8,4,Hue);
                    Line(X+5,Y-8,X+14,Y+5,4,Hue);
                    Box(X+1,Y-12,9,9,Hue);
                }
                else if (Index == 1) // Compass
                {
                    for (int32 I=0; I<12; ++I)
                    {
                        const FVector2D A = FVector2D(15,0).GetRotated(I*30.f);
                        const FVector2D B = FVector2D(15,0).GetRotated((I+1)*30.f);
                        Line(X+A.X,Y+A.Y,X+B.X,Y+B.Y,2,Hue);
                    }
                    Line(X-7,Y+9,X+7,Y-9,3,Hue);
                    Line(X-3,Y-5,X+7,Y-9,3,Hue);
                    Line(X+5,Y+2,X+7,Y-9,3,Hue);
                }
                else // Tally sheet
                {
                    Box(X-12,Y-13,24,28,Hue);
                    Box(X-6,Y-16,12,6,Hue);
                    for (int32 I=0; I<3; ++I) Box(X-7,Y-7+I*7,14,3,Ink);
                }
            }

            void PresetButton(int32 I) const
            {
                const int32 Id = Preset1+I;
                const auto& A = L.Buttons[Id];
                FCrewProfile Template;
                Template.Preset(I+1);
                const bool bActive = Pawn.Draft.Background == I+1;
                const FLinearColor Hue = HotButton == Id ? Parchment : bActive ? Brass : Faded;
                Box(A.X,A.Y,A.W,A.H,bActive || HotButton == Id ? Hue : Rim);
                Box(A.X+2,A.Y+2,A.W-4,A.H-4,bActive ? FLinearColor(FColor(62,48,30)) : Ink);
                TradeMark(I,A.X+32,A.Y+32,Hue);
                Label(FString::Printf(TEXT("%d   %s"),I+1,*Template.Name()),A.X+62,A.Y+6,172,23,Hue);
                Label(FString::Printf(TEXT("%d   /   %d   /   %d"),Template.Rank(0),Template.Rank(1),Template.Rank(2)),
                    A.X+62,A.Y+34,114,19,Faded);
                if (bActive)
                {
                    Line(A.X+211,A.Y+32,A.X+217,A.Y+38,3,Hue);
                    Line(A.X+217,A.Y+38,A.X+231,A.Y+23,3,Hue);
                }
            }

            void RankButton(int32 Id, bool bAdd) const
            {
                const auto& B = L.Buttons[Id];
                const bool bEnabled = L.Enabled(Id,Pawn);
                const FLinearColor Text = bEnabled ? Brass : Rim;
                Box(B.X,B.Y,B.W,B.H,HotButton == Id ? Parchment : bEnabled ? Edge : Ink);
                const FLinearColor Hue = HotButton == Id ? Ink : Text;
                Box(B.X+13,B.Y+21,20,4,Hue);
                if (bAdd) Box(B.X+21,B.Y+13,4,20,Hue);
            }

            void TrainingRow(int32 I, const TCHAR* Skill, const TCHAR* RankTwo, const TCHAR* RankThree) const
            {
                const float X = L.Panel.X+34, Y = L.Panel.Y+192+I*78;
                const int32 Level = Pawn.Draft.Rank(I);
                const bool bPending = !Pawn.bCreating && Level > Game.Profile.Rank(I);
                Box(X,Y,780,70,Ink);
                Box(X,Y,3,70,bPending ? Brass : Level >= 2 ? Mint : Rim);
                const FString Title = Pawn.bCreating ? FString(Skill) : FString::Printf(TEXT("%d    %s"),I+1,Skill);
                Label(Title,X+17,Y+10,176,24,bPending ? Brass : Parchment);
                for (int32 J=0; J<3; ++J)
                {
                    const FLinearColor Fill = J >= Level ? Edge : bPending && J+1 == Level ? Brass : Mint;
                    Box(X+18+J*47,Y+46,41,9,Fill);
                }
                auto Effect = [&](int32 Threshold, const TCHAR* Detail, float Offset)
                {
                    const FLinearColor Hue = Level >= Threshold ? Mint : Faded;
                    Label(FString::FromInt(Threshold),X+205,Y+Offset,18,19,Hue);
                    Label(Detail,X+232,Y+Offset,366,20,Hue);
                };
                Effect(2,RankTwo,10);
                Effect(3,RankThree,39);
                if (Pawn.bCreating) RankButton(Minus1+I,false);
                if (bPending)
                {
                    Label(FString::Printf(TEXT("%d  >  %d"),Game.Profile.Rank(I),Level),X+610,Y+20,107,28,Brass,true);
                }
                else Label(FString::FromInt(Level),X+667,Y+19,54,30,Parchment,true);
                RankButton(Plus1+I,true);
            }

            void CrewCard() const
            {
                const float X = L.Panel.X, Y = L.Panel.Y;
                const auto& Draft = Pawn.Draft;
                const int32 Earned = Story.Rewards.Num();
                const int32 Credits = Game.Profile.Credits(Earned);
                const bool bStart = Pawn.bCreating;
                Plate(L.Panel,Brass);
                Box(X+4,Y,840,3,Copper);
                Label(TEXT("BRINEHOOK    /    SHAFT   IX     +     CREW REGISTER"),X+34,Y+19,502,18,Brass);
                Label(bStart ? FString(TEXT("Choose a background")) : TEXT("Training   /   ")+Draft.Name(),
                    X+33,Y+43,496,37,Parchment);
                const FString Count = bStart ? FString::Printf(TEXT("%d / 3 points assigned"),3-Draft.PointsLeft())
                    : FString::Printf(TEXT("%d %s available"),Credits,Credits == 1 ? TEXT("credit") : TEXT("credits"));
                Label(Count,X+557,Y+19,257,25,Mint,true);
                const FString Limit = bStart ? FString(TEXT("Starting rank limit    2"))
                    : FString::Printf(TEXT("%d earned     /     %d spent"),Earned,Earned-Credits);
                Label(Limit,X+557,Y+52,257,19,Faded,true);

                if (bStart)
                {
                    for (int32 I=0; I<3; ++I) PresetButton(I);
                }
                else
                {
                    Box(X+34,Y+104,780,64,Edge);
                    Label(TEXT("Each new objective earns one credit. Spend two credits to train once."),
                        X+50,Y+112,748,21,Parchment);
                    Label(TEXT("Choose 1, 2 or 3 for a skill rank, or 4 for quick reload. Confirm to spend."),
                        X+50,Y+139,748,20,Faded);
                }

                TrainingRow(0,TEXT("Rigging"),TEXT("Use the siding switch for 1 AP."),TEXT("Set a snare for 2 AP."));
                TrainingRow(1,TEXT("Fieldcraft"),TEXT("Find an extra dressing in the pay chest."),TEXT("First aid restores up to 40 HP."));
                TrainingRow(2,TEXT("Persuasion"),TEXT("Nell sends dockhands without tags."),TEXT("Nell also admits what she did."));

                const bool bPending = !bStart && Draft.bQuickReload && !Game.Profile.bQuickReload;
                const FLinearColor Mark = bPending ? Brass : Draft.bQuickReload ? Mint : Faded;
                Box(X+34,Y+426,780,70,HotButton == QuickReload ? Edge : Ink);
                Label(bStart ? TEXT("Quick reload") : TEXT("4    Quick reload"),X+51,Y+445,184,26,Mark);
                Label(TEXT("Reload for 1 AP in combat."),X+239,Y+437,390,21,Mark);
                Label(bStart ? TEXT("Learn this technique after two objectives.") : TEXT("Costs two credits. Learn once per shift."),
                    X+239,Y+465,397,19,Faded);
                const TCHAR* Action = bStart ? TEXT("Train later") : bPending ? TEXT("Selected")
                    : Draft.bQuickReload ? TEXT("Learned") : Credits >= 2 ? TEXT("+   Learn") : TEXT("Locked");
                Label(Action,X+651,Y+447,152,24,HotButton == QuickReload ? Brass : Mark,true);

                const TCHAR* Hint = bStart ? TEXT("Adjust the three ranks with + and -    /    Q W E   Add      A S D   Remove")
                    : Pawn.bUpgradePending ? TEXT("The gold change is a preview. Closing this card discards it.")
                    : Credits < 2 ? TEXT("Complete more objectives to train.") : TEXT("Preview one upgrade at a time.");
                Label(Hint,X+35,Y+507,778,20,Faded,true);
                if (bStart)
                {
                    Button(Checkpoint,TEXT("F8   Checkpoint"));
                    Button(Load,TEXT("F9   Load save"));
                }
                else Button(Close,TEXT("P   Close"));
                Button(Confirm,bStart ? TEXT("Enter   Begin shift") : TEXT("Enter   Apply training"),
                    true,L.Enabled(Confirm,Pawn));
            }

            FString SupportNote() const
            {
                if (Story.Call == ECall::None) return TEXT("No promises yet.");
                if (Story.Call == ECall::Public) return TEXT("Market warned. Orrin sends dockhands.");
                switch (Story.PrivateSupport)
                {
                case 3: return TEXT("Nell trusts you. Dockhands and a confession.");
                case 2: return TEXT("Nell trusts you. Your account brings dockhands.");
                case 1: return TEXT("Nell trusts you. The shift tags bring dockhands.");
                default: return TEXT("Nell trusts you. Workshop access only.");
                }
            }

            void Ledger() const
            {
                const float X = L.Panel.X, Y = L.Panel.Y;
                const FLinearColor PaperInk(FColor(65,67,56));
                const FLinearColor StampInk(FColor(131,60,31));
                Plate(L.Panel, Copper, Parchment);
                Box(X+4,Y+5,688,2,Copper);
                Label(TEXT("BRINEHOOK    /    SHAFT   IX"), X+34, Y+23, 308, 19, StampInk);
                Label(TEXT("The empty shift"), X+32, Y+50, 365, 36, Ink);
                const int32 Credits = Game.Profile.Credits(Story.Rewards.Num());
                Button(Profile,FString::Printf(TEXT("P   Training    /    %d %s"),Credits,
                    Credits == 1 ? TEXT("credit") : TEXT("credits")),Credits>=2);

                auto Record = [&](float Offset, const TCHAR* Field, const FString& Value)
                {
                    Box(X+33, Y+Offset, 626, 1, FLinearColor(FColor(174,158,127)));
                    Label(Field, X+34, Y+12+Offset, 109, 18, StampInk);
                    Label(Value, X+160, Y+10+Offset, 498, 22, Ink);
                };
                Record(94, TEXT("RAIL"), Story.bUnderstood
                    ? TEXT("Six miners trapped below. The shift board says zero.") : TEXT("Knocking from below. Inspect the rail."));
                Record(134, TEXT("TRACK"), TrackNote());
                Record(174, TEXT("EVIDENCE"), Story.bTags
                    ? (Game.CanFindCache() ? TEXT("Six tags. Recheck the pay chest for a dressing.")
                        : TEXT("Six brass tags stamped with today's date."))
                    : TEXT("The pay chest may hold a record of the shift."));
                Record(214, TEXT("RADIO"), Story.Call == ECall::None
                    ? FString(TEXT("No call made.")) : Story.Reply());
                Record(254, TEXT("SUPPORT"), SupportNote());
                Record(294, TEXT("NEXT"), Game.bRetreating ? FString(TEXT("Wait for the gate.")) : Story.Objective());
                Button(Close, TEXT("J   Resume"), true);
                Button(Save, TEXT("F5   Save"));
                Button(Load, TEXT("F9   Load"));
                Button(Checkpoint, TEXT("F8   Checkpoint"));
                if (Game.Phase != EPhase::Fighting && !Game.bRetreating)
                {
                    Label(TEXT("N   Start a new run"), X+34, Y+392, 412, 19, PaperInk);
                }
            }

            void Ending() const
            {
                const float X = L.Panel.X, Y = L.Panel.Y;
                const bool bLost = Game.Phase == EPhase::Lost;
                const FLinearColor Color = bLost ? Alert : Mint;
                Plate(L.Panel, Color);
                Label(bLost ? TEXT("SHAFT   IX     /     SIGNAL LOST") : TEXT("THE EMPTY SHIFT     /     CHAPTER COMPLETE"),
                    X+34,Y+26,624,19,Color);
                Label(bLost ? TEXT("Miner down") : TEXT("The tally house"), X+32,Y+59,620,37,Parchment);
                Box(X+34,Y+115,624,1,Rim);

                if (bLost)
                {
                    Label(TEXT("The crawlers hunt by vibration."), X+34,Y+139,620,24,Parchment);
                    Label(TEXT("Try sending an empty cart down the siding."), X+34,Y+182,620,22,Faded);
                    Button(Retry, TEXT("R   Retry checkpoint"), true);
                }
                else
                {
                    Label(Story.Reply(), X+34,Y+135,624,24,Parchment);
                    const FString Tags = Story.bTags ? TEXT("Six tags in hand.") : TEXT("No shift tags recovered.");
                    Label(TrackNote()+TEXT("   ")+Tags, X+34,Y+181,624,22,Faded);
                    Button(NewRun, TEXT("N   New run"), true);
                }
                if (Pawn.bCanLoad) Label(TEXT("F9   Load manual save"), X+34,Y+257,315,22,Brass);
            }

        public:
            FOverlay(ACaveHUD& InHUD, const ACavePawn& InPawn, UCanvas& InCanvas)
                : HUD(InHUD), ScreenCanvas(InCanvas), Pawn(InPawn), Game(Pawn.Game), Story(Game.Story),
                  L(InCanvas.SizeX,InCanvas.SizeY,InPawn)
            {}

            void Draw()
            {
                FVector2D Mouse = FVector2D::ZeroVector;
                auto* PC = HUD.GetOwningPlayerController();
                const bool bPointer = PC && Pawn.ReadPointer(*PC,Mouse);
                if (bPointer)
                {
                    HotButton = L.Pick(Mouse,Pawn);
                }
                if (!L.bModal)
                {
                    if (L.Movement.W > 0) DrawMovement();
                    Guide();
                    if (Targets.Num()) DrawTargets();
                    Instruments();
                    if (bPointer) Preview(Mouse);
                }
                else
                {
                    Box(0,0,L.Width,L.Height,FLinearColor(.002f,.004f,.005f,.52f));
                    if (Pawn.bProfile) CrewCard();
                    else if (Game.Phase == EPhase::Won || Game.Phase == EPhase::Lost) Ending();
                    else if (Game.bRadioOpen) Receiver();
                    else if (Game.bPackOpen || Pawn.bSkills) Equipment();
                    else Ledger();
                }
                Message();
            }
        };
    }

    int32 Hit(int32 W, int32 H, FVector2D Mouse, const ACavePawn& Pawn)
    {
        if (!Pawn.Game.bChapter || W <= 0 || H <= 0) return World;
        return FLayout(W,H,Pawn).Pick(Mouse,Pawn);
    }

    void Draw(ACaveHUD& HUD, const ACavePawn& Pawn, UCanvas& Canvas)
    {
        FOverlay(HUD,Pawn,Canvas).Draw();
    }
}
