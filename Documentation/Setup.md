# Windows setup and tests

[Documentation](README.md) · [Controls](Gameplay.md) · [Hook behavior](Hygiene.md)

## Open the project

This checkout targets Unreal Engine **4.27.2**, Visual Studio **2019** with MSVC v142,
the C++ game development workload, Windows 10 SDK and Git for Windows.
The scripts look under `C:\Program Files\Epic Games\UE_4.27`.
Set `UE4_ROOT` to the engine installation directory if yours is elsewhere.

On a new checkout run these commands from the repository root in PowerShell.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\GenerateSolution.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\Hygiene\Install.ps1
```

1. Open `Fallouch.sln` at the repository root. Select **Development Editor** and **Win64**.
2. Expand **Games → Fallouch → Source → Fallouch** to inspect the C++.
   Build the **Fallouch** project. Close any running instance of this project before rebuilding.
3. Double-click [Fallouch.uproject](../Fallouch.uproject) and press **Play**.
   The ShaftNine level starts with a player start. C++ creates the cave and characters at runtime.

Regenerate the solution after adding, moving or removing source files.
The generator also creates `References/` for local reference material. The folder,
solution and build outputs are ignored by Git. Git does not restore ignored files.

## Verification

Run the following after building **Development Editor / Win64**.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\TestGame.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\Hygiene\Test.ps1
git hook run pre-commit
```

- The [game test script](../Scripts/TestGame.ps1) runs Unreal in game mode.
  The first launch may take time to compile shaders. It writes the report and log under
  `Saved/Verification/` and refreshes `Saved/Screenshots/Windows/ShaftNine.png`.
  Use `-Width 1024 -Height 768` to inspect a 4:3 viewport.
- The [C++ tests](../Source/Fallouch/Tests/CaveTests.cpp) cover movement, cover,
  damage, outcomes, restart, the camera, pointer projection and keyboard input.
- The hook tests use disposable fixtures. The final hook command checks this checkout.
  Follow [Git hygiene](Hygiene.md) if it blocks.

## Manual play check

Click behind a column and verify that the miner walks around it.
Hover a crawler from behind cover, move until the shot clears, and fire.
Try both victory and defeat, then restart. Review the controls and difficulty.
