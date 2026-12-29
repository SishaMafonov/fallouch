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
   The [crew register](Character.md) opens. Press Enter to take the Rigger preset or edit it first.
   Press E beside the signal rail or click the six lights.
   Press C for [turn-based combat](Tactics.md). See [controls](Gameplay.md) for radio and save shortcuts.

Regenerate the solution after adding, moving or removing source files.
The generator also creates `References/` for local reference material. The folder,
solution and build outputs are ignored by Git. Git does not restore ignored files.

## Verification

Run the following after building **Development Editor / Win64**.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\TestGame.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\TestGame.ps1 -Width 1024 -Height 768
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\Hygiene\Test.ps1
git hook run pre-commit
```

- The [game test script](../Scripts/TestGame.ps1) runs Unreal twice per resolution.
  The first launch may need to compile shaders. Each invocation verifies test names,
  report dates and screenshot dimensions. Under `Saved/Verification/<width>x<height>/`,
  find separate `Baseline/` and `Chapter/` logs, reports and captures.
- [Original tests](../Source/Fallouch/Tests/CaveTests.cpp) run with `-FallouchBaseline`.
  [Chapter rules](../Source/Fallouch/Tests/ChapterRulesTests.cpp) cover both routes.
  [Turn tests](../Source/Fallouch/Tests/TacticsTests.cpp) check AP charges, path previews,
  attack chances, limited supplies, skills, blocked orders and enemy turns.
  [Save tests](../Source/Fallouch/Tests/ChapterSaveTests.cpp) use disposable files to check
  combat saves, stable rolls, cooldown migration, bad data and campaign history.
  [Chapter stage](../Source/Fallouch/Tests/ChapterStageTests.cpp) exercises projection, input,
  panel choices, held keys, movement, attack orders and checkpoints using the separate
  `-FallouchPreview` profile. Each resolution runs four baseline tests and sixteen chapter tests.
  [Profile tests](../Source/Fallouch/Tests/ProfileTests.cpp) cover creation, purchases, healing,
  costs and radio results. `ProfileSave` checks migration and rejection of invalid profiles.
  Compare `CrewCard.png` before starting with `Training.png` during a pending rank increase.
  Compare `HexRange.png` (gun), `StrikeRange.png` (melee) and `Combat.png` after a shot.
  `AttackRange` compares the highlighted options with actual attacks after moving in a copy.
  `TargetPreview` compares individual hit chances. Check `ShotPreview.png` and `StrikePreview.png`
  for readable odds over the eligible crawlers. The test pointer leaves the desktop cursor alone.
  The first process saves a rail inspection under a unique name. The second loads the save,
  checks the same inspection cannot earn credit twice and removes only that fixture.
- Automation runs muted. Listen for six spaced steel impacts in a normal play session.
- The hook tests use disposable fixtures. The final hook command checks this checkout.
  Follow [Git hygiene](Hygiene.md) if it blocks.

## Manual play check

Edit a preset, confirm and inspect the rail and chest. Press P, preview a rank and cancel.
Compare the unspent credits, then train and verify the effect after saving and loading.
Try reaching IX without shooting, then divert just one survivor in a second run.
Check the lamps with sound off and count the six replies with sound on.
Cancel a channel and pick another. Read the journal and confirm the reply after loading.
Save at the rail, stop Play, start again and use the journal to load your manual save.
Test a defeat, a retry, an early exit attempt and a click behind a pillar.
Start combat with C. Toggle M without moving and compare the violet diamonds. Check a distant
shot, a close strike and an empty magazine. Hover a violet hex, then move and compare each
target's percentage. Hover a mint hex to check that the target markers disappear.
Try an unaffordable route.
Shift-click the ground under a fixture. Check a pillar detour, then end the turn with Enter.
Check the difference between a stock strike and a shot. Save with inventory open,
then load and confirm you keep the same AP and inventory access.
