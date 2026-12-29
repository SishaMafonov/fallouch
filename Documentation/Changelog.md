# Change log

[Documentation](README.md) · [Decision history](Decisions.md)

## 0.7.0 · 2026-12-29 · Crew register and training

- Added the [crew register](Character.md) with three editable backgrounds and two ranks of
  benefits per skill. Spend two objective credits on a rank or Quick reload.
- Added a hidden dressing, discounted switch and snare, stronger First Aid and private radio help.
  The journal records who agreed to help and why. Both channels remain open to every build.
- Save schema 3 keeps character choices and purchases. Versions 1 and 2 load with balanced ranks
  and all earned credits available. Updated the roadmap, controls, test plan and C++ notes.
- Regenerated the Visual Studio solution and built Win64 Development Editor and Game.
  All 20 Unreal tests passed at 1536 × 864 and 1024 × 768.
  Reviewed the crew card and training previews at both sizes. Loaded manual and checkpoint
  fixtures from both earlier schemas. All eight hygiene tests and the read-only hook passed.
- Check the value of the three backgrounds with first-time players. Barter remains a future step.

## 0.6.0 · 2026-12-29 · Hit chances before moving

- Hovering a violet hex now marks each attackable crawler and shows its individual
  [hit chance](Tactics.md#comparing-targets) from the proposed destination.
- Shared attack pricing, sight, reach, range and cover calculations with real orders.
  Added a comparison against attacks after movement and two rendered hover captures.
- Built both Win64 Development Editor and Game. All 17 tests passed at 1536 × 864 and 1024 × 768.
  Checked the two ranged percentages and
  the single melee percentage in both views. All eight hygiene tests and the read-only hook passed.
  Check label spacing in crowded fights during playtesting.

## 0.5.0 · 2026-12-29 · Planning the next attack

- Added violet diamonds for [moves that leave an attack](Tactics.md#reading-the-grid).
  The grid, legend and hover text follow the selected weapon. The miner only moves on click.
- Shared the target, reach, ammunition and cover checks with combat orders. Added an
  attack preview test and a second capture of the same board with melee selected.
- Split the older change log into a linked archive to keep each page under 100 lines.
- Built Win64 Development Editor and Game. All 16 tests passed at 1536 × 864 and 1024 × 768.
  Reviewed both weapon overlays and the reduced AP case. Check color clarity with players next.

## 0.4.0 · 2026-12-29 · Hex movement

- Added a [combat grid](Tactics.md#reading-the-grid) with one AP per adjacent step for both sides.
  The miner's range updates with AP and occupancy. The path turns red beyond the affordable steps.
- Added six-direction keyboard movement, Shift-click for floor selection and a shared shortest
  path search for movement, interactions and pursuit. Existing saves retain the miner's position.
- Adjusted the chapter camera after the first widescreen capture showed the HUD covering the
  bottom row. Added an automated check for unobstructed hex centers.
- Built Win64 Editor and Game. All 15 tests passed at 1024 × 768 and 1536 × 864.
  Reviewed both ranges. Eight hygiene tests and the hook passed. Playtest grid readability next.

## 0.3.0 · 2026-12-29 · Taking turns

- Moved [turn-based combat](Tactics.md) into the default chapter. Exploration stays free.
  The miner and surviving crawlers take separate turns. A shot, including the first one,
  costs ammunition and AP. The miner can strike with the gun stock, reload or brace.
- Added path, cost and hit previews, a six-point action bar, explicit End Turn,
  a paid inventory, dressings, First Aid and Snare. The siding switch remains usable in a fight.
- [Save schema 2](Planning/Rules.md#saving-a-turn) preserves remaining AP, supplies, used skills,
  inventory access, the next roll and safe retry. Verified migration with separate copies of the
  0.2.0 test manual save and checkpoint. The player profile was left alone.
- Regenerated the Visual Studio solution and built Win64 Development Editor and Game.
  The mouse test now separates screen pixel rounding from actual route error.
  All four baseline and ten chapter tests passed at 1024 × 768 and 1536 × 864.
  Verified that preview and destination agree at both sizes. Reviewed the combat bar,
  inventory and skills captures.
- All eight hygiene tests and the read-only pre-commit hook passed. No cleanup was run.
- Costs, enemy damage and skill limits need human playtesting. Character creation, trading
  and a larger inventory remain [later work](Planning/Roadmap.md).

## 0.2.0 · 2026-12-29 · The Empty Shift

- Made the [first chapter](Gameplay.md) the default. Inspect a six-knock signal, collect optional
  evidence, clear or divert the crawlers and choose who hears the call before leaving through IX.
- Added a journal, radio confirmation, separate manual and checkpoint files, safe retries
  and two tally-house responses. The [runtime notes](Implementation.md) describe the save format.
- Reworked the chamber with darker slate, worn pump lines, a tally rack, a hazard stripe,
  six signal lights and a working cart and gate. Corrected a clipped sign and cart position
  after visual review. Rail knocks use C++ sound, lamps and captions.
- Regenerated the Visual Studio solution. Built Win64 Development Editor and Game.
  All four original tests and six chapter tests passed at 1536 × 864 and 1024 × 768.
  Checked both sets of reports, the eight histories and before/after save cases.
  Loaded an inspected rail in a new Unreal process and checked for duplicate credit.
- All eight hygiene tests and the read-only pre-commit hook passed. No cleanup was run.
- Still open for review are human play time, cue clarity and an audio listening pass.
  No standalone package or ambient backing track is included.

## Earlier changes

[Initial setup, repository protection, campaign planning and research](Changelog-2026-12-28.md)
