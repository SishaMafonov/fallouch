#pragma once

#include "CoreMinimal.h"

class ACaveHUD;
class ACavePawn;
class UCanvas;

namespace ChapterHUD
{
    // Clicks on a panel must never turn into movement or a shot.
    enum EHit : int32
    {
        Blocked = -1, World = 0, Market = 1, Nell = 2, Close = 3,
        Journal = 4, Transmit = 5, Retry = 6, NewRun = 7, Save = 8, Load = 9, Checkpoint = 10,
        Inventory, Skills, Mode, Reload, Brace, EndTurn, Engage, Dress, Aid, Snare,
        Profile, Preset1, Preset2, Preset3, Minus1, Minus2, Minus3, Plus1, Plus2, Plus3,
        QuickReload, Confirm
    };

    int32 Hit(int32 W, int32 H, FVector2D Mouse, const ACavePawn& Pawn);
    void Draw(ACaveHUD& HUD, const ACavePawn& Pawn, UCanvas& Canvas);
}
