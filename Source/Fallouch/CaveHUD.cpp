#include "CaveGameMode.h"
#include "ChapterHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

namespace
{
    const FLinearColor Gold(FColor(245,181,87));
    const FLinearColor Paper(FColor(242,236,215));
    const FLinearColor Slate(FColor(15,21,29,235));
    const FLinearColor Steel(FColor(137,160,169));
    const FLinearColor Hot(FColor(242,90,54));
}

void ACaveHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Pawn = Cast<ACavePawn>(GetOwningPawn());
    if (!Canvas || !Pawn) return;
    const auto& Game = Pawn->Game;
    using Phase = FCaveEncounter::EPhase;
    const bool bFinished = Game.Phase == Phase::Won || Game.Phase == Phase::Lost;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float S = FMath::Max(.55f, FMath::Min(W / 1320.f, H / 744.f));
    UFont* Font = GEngine->GetLargeFont();

    // Text positions and plate dimensions below use a 1320 x 744 reference viewport.
    auto Text = [&](const FString& Label, float X, float Y, float Size, FLinearColor Ink, bool bCenter = false)
    {
        float Width = 0, Height = 0;
        GetTextSize(Label, Width, Height, Font, 1.f);
        const float Scale = Size*S / FMath::Max(Height,1.f);
        DrawText(Label, Ink, bCenter ? X-Width*Scale*.5f : X, Y, Font, Scale);
    };
    auto Plate = [&](float X, float Y, float Width, float Height)
    {
        DrawRect(Slate, X, Y, Width*S, Height*S);
        DrawRect(FLinearColor(.25f,.31f,.32f,.55f), X, Y, Width*S, S);
        DrawRect(FLinearColor(.02f,.025f,.03f), X, Y+(Height-2)*S, Width*S, 2*S);
        DrawRect(Gold, X, Y, 3*S, Height*S);
    };
    auto Line = [&](FVector A, FVector B, FLinearColor Ink, float Weight)
    {
        const FVector P = Project(A), Q = Project(B);
        DrawLine(P.X,P.Y,Q.X,Q.Y,Ink,S*Weight);
    };
    auto Ring = [&](FVector2D Center, float Radius, FLinearColor Color)
    {
        const FVector P(Center,4);
        for (int32 I=0; I<32; ++I)
        {
            if (I%8>=5) continue;
            const FVector Offset(Radius,0,0);
            Line(P+Offset.RotateAngleAxis(I*11.25f,FVector::UpVector),
                 P+Offset.RotateAngleAxis((I+1)*11.25f,FVector::UpVector),Color,1.8f);
        }
    };

    // Short, projected muzzle streak and sparks at the point of impact.
    const auto& Hero = Game.Hero;
    if (Game.Enemies.IsValidIndex(Game.LastTarget) && Hero.Attack > 0.f)
    {
        const FVector Hit(Game.Enemies[Game.LastTarget].Position, 63);
        const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Hero.Facing.Y,Hero.Facing.X));
        const FVector Muzzle = FVector(Hero.Position,0) + FVector(83,10,119).RotateAngleAxis(Yaw,FVector::UpVector);
        if (Hero.Attack > .5f && !Game.bLastMelee)
        {
            Line(Muzzle,Hit,FLinearColor(1,.35f,.04f,.4f),4);
            Line(Muzzle,Hit,Paper,1);
        }
        for (int32 I=0; I<9 && !Game.bLastMiss; ++I)
        {
            const FVector Dir = FVector(58,0,I*11).RotateAngleAxis(137.f*I,FVector::UpVector);
            const FVector Spark = Hit + Dir * (1.f-Hero.Attack);
            Line(Spark, Spark+Dir*.19f, Gold, Hero.Attack*3);
        }
    }

    if (Game.bWalking && !bFinished) Ring(Game.Destination, 39, Paper);
    if (Game.IsPlayerTurn()) Ring(Game.Hero.Position,72,FLinearColor(FColor(137,224,193)));
    if (!Game.bChapter && Game.Phase == Phase::Cleared)
    {
        Ring(Game.Exit, 92, Gold);
        const FVector Mark = Project(FVector(Game.Exit,47));
        Text(TEXT("EXIT"), Mark.X, Mark.Y-17*S, 16, Gold, true);
    }
    int32 Kills = 0;
    for (int32 I=0; I<Game.Enemies.Num(); ++I)
    {
        const auto& Enemy = Game.Enemies[I];
        if (Enemy.Health == 0)
        {
            ++Kills;
            continue;
        }
        if (Game.bRetreating || Game.HiddenInSiding(Enemy)) continue;
        const bool bAiming = I == Pawn->Hover && !bFinished && !Game.Busy();
        const bool bActive = Game.IsTactical() && Game.Actor == I+1;
        if (bActive)
        {
            Ring(Enemy.Position,120,Hot);
        }
        else if (bAiming)
        {
            const bool bAllowed = Game.bChapter
                ? Game.Quote(Pawn->bMelee ? EOrder::Strike : EOrder::Shot,I).bValid : Game.CanHit(I);
            Ring(Enemy.Position,120,bAllowed ? Hot : Steel);
        }
        if (Game.IsTactical() || bAiming || (Enemy.Health < Game.EnemyMaxHealth && !bFinished))
        {
            const FVector Top = Project(FVector(Enemy.Position,145));
            DrawRect(Slate, Top.X-25*S, Top.Y-6*S, 50*S, 8*S);
            for (int32 J=0; J<Enemy.Health; ++J)
            {
                DrawRect(Hot, Top.X+(J*16-23)*S, Top.Y-4*S, 14*S, 4*S);
            }
            if (Enemy.bSnared || bActive)
            {
                DrawRect(Slate, Top.X-52*S, Top.Y-32*S, 104*S, 24*S);
                const FString Label = Enemy.bSnared ? FString(TEXT("SNARED")) : FString::Printf(TEXT("Crawler %d"), I+1);
                Text(Label,Top.X,Top.Y-30*S,18,Enemy.bSnared ? Gold : Paper,true);
            }
            else if (!Game.bChapter && bAiming && !Game.CanHit(I))
            {
                Text(TEXT("BLOCKED"),Top.X,Top.Y-25*S,15,Paper,true);
            }
        }
    }

    if (Pawn->Hurt>0.f) DrawRect(FLinearColor(.88f,.09f,.04f,.2f*Pawn->Hurt),0,0,W,H);
    if (Game.bChapter)
    {
        ChapterHUD::Draw(*this, *Pawn, *Canvas);
        return;
    }

    Plate(20*S,20*S,205,64);
    Text(TEXT("SHAFT   IX"),35*S,28*S,20,Paper);
    Text(FString::Printf(TEXT("%03d HP"), Hero.Health),145*S,31*S,15,Gold);
    for (int32 I=0; I<20; ++I)
    {
        const float X = (35+I*8.9f)*S;
        DrawRect(I*5 < Hero.Health ? Gold : FLinearColor(.1f,.12f,.13f),X,59*S,7*S,9*S);
    }
    if (!bFinished)
    {
        Plate(W-254*S,20*S,234,43);
        if (Game.Phase == Phase::Cleared)
        {
            Text(TEXT("Reach the lit tunnel"), W-237*S,31*S,19,Gold);
        }
        else
        {
            Text(TEXT("Clear the chamber"), W-237*S,31*S,18,Paper);
            Text(FString::Printf(TEXT("%d / %d"), Kills, Game.Enemies.Num()), W-72*S,31*S,18,Gold);
        }
        if (Game.Phase == Phase::Ready)
        {
            const float X = (W-664*S)*.5f, Y = H-58*S;
            Plate(X,Y,664,39);
            Text(TEXT("CLICK"),X+20*S,Y+11*S,16,Gold);
            Text(TEXT("Walk or shoot"),X+75*S,Y+11*S,16,Paper);
            Text(TEXT("WASD"),X+203*S,Y+11*S,16,Gold);
            Text(TEXT("Move"),X+258*S,Y+11*S,16,Paper);
            Text(TEXT("SPACE"),X+329*S,Y+11*S,16,Gold);
            Text(TEXT("Fire at nearest"),X+392*S,Y+11*S,16,Paper);
            Text(TEXT("R"),X+547*S,Y+11*S,16,Gold);
            Text(TEXT("Restart"),X+568*S,Y+11*S,16,Paper);
        }
    }
    else
    {
        const bool Won = Game.Phase == Phase::Won;
        const float Y = H*.50f-58*S;
        DrawRect(FLinearColor(0,0,0,.42f),0,0,W,H);
        Plate(W*.5f-196*S,Y,392,116);
        Text(Won ? TEXT("SHAFT CLEARED") : TEXT("MINER DOWN"), W*.5f,Y+20*S,33,Won ? Gold : Hot,true);
        Text(TEXT("Press R to play again"), W*.5f,Y+70*S,19,Paper,true);
    }
}
