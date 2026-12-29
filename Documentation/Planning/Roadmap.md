# C++ implementation order

[Plan](README.md) · [Current runtime](../Implementation.md) · [Test matrix](Verification.md)

**Local 0.7.0.** The opening from stages 0–2 gained character creation and training from stage 3 and
turn-based hex combat from stage 4. Stage numbers reflect the original plan. They let us
track the unfinished economy and campaign separately from the playable chapter.
The checks below are acceptance targets. See the [change log](../Changelog.md) for results.

## 0 · Preserve a known-good room

- The `-FallouchBaseline` scenario preserves real-time movement, automatic fire and the kill-only exit.
  [CaveTests.cpp](../../Source/Fallouch/Tests/CaveTests.cpp) covers movement, combat, restart and the scene.
- **Exit check** — Build both Win64 targets. Run the four original tests and save both viewport captures.

## 1 · Make one decision persist

- [FCaveEncounter](../../Source/Fallouch/CaveEncounter.h) owns the live `FCampaignState`.
  [UCaveCampaign](../../Source/Fallouch/CaveCampaign.cpp) manages the retry point and file slots.
  `UShaftSave` records the miner and two named crawlers, location, story facts and claimed objectives.
- The rail inspection changes the journal and creates a checkpoint when safe.
  Schema 3 adds profiles to the [turn and supply state](Rules.md#saving-a-turn) and accepts versions 1 and 2.
- **Exit check** — Inspect, save, quit, reopen and inspect again. Exactly one journal fact exists.

## 2 · Deliver [the first chapter](FirstChapter.md)

- [CaveChapter.cpp](../../Source/Fallouch/CaveChapter.cpp) defines fixture positions, objectives,
  the two radio choices and the exit. A surviving crawler can follow the cart into the siding.
- [CaveGameMode.cpp](../../Source/Fallouch/CaveGameMode.cpp) resolves UI and world clicks.
  A refused action explains the missing requirement. The chapter ends on the tally-house response.
- **Exit check** — Exercise all eight opening histories, including no kills. Retry after defeat
  and check that the safe checkpoint returns.

## 3 · Character, inventory and economy

- **Implemented.** [Three backgrounds](../Character.md), editable ranks, objective credits and quick reload.
  Each specialty affects Shaft Nine. The pack holds ammunition and dressings. First aid and snare each
  work once per shift. The quest ledger awards the same track credit for clearing or diverting crawlers.
- **Remaining.** Define equipment slots, stacks, item condition and merchant stock.
  Build a two-sided trade with one radio trader and migrate saved quantities from schema 3.
- **Exit check** — Every specialty has a useful action. Empty inventory and failed trade leave a way out.

## 4 · Turn-based combat

- **Implemented.** [CaveTactics.cpp](../../Source/Fallouch/CaveTactics.cpp) prices a proposed order,
  validates it again on commit and plays the paid route. The miner acts first, then surviving crawlers.
  Both use the [same hex movement rules](Rules.md#combat). Free exploration resumes after combat.
  Hovering over a violet destination previews the selected weapon's hit chance for each legal target.
  The [rules table](../Tactics.md#spending-ap) covers movement, attacks, inventory, skills and defense.
- **Remaining.** Test the clarity of cover penalties and combined movement and interaction costs.
  Variable initiative, armor and a separate withdrawal action remain outside this build.
- **Exit check** — Idle time costs nothing. A preview matches the final charge.
  Loading at a decision restores the next roll and all spent resources.

## 5 · Places, people and travel

- **Proposed.** The tally house currently appears as a reply screen.
- Replace the three fixed mesh slots, enemy indexing and `M_Stone` shadow parameters with an ID-based roster
  and per-actor shadows. Test empty rooms before spawning people. Store room changes independently.
- Add the tally house, machine yard and headworks as linked scenes. Use small dialogue nodes with
  prerequisites, effects, fallback text and a safe exit. Use the promised help and add the clamp and tide clock.
- Add maps to [cook settings](../../Config/DefaultGame.ini) and protect dynamically loaded content
  in [Keep.txt](../../Scripts/Hygiene/Keep.txt) when needed. Test a cooked build.
- **Exit check** — Leave and return without respawns or duplicates. Complete direct and detour routes.

## 6 · Resolve the campaign

- **Proposed.** See the [story outline](Story.md) for the four outcomes.
- Derive the three epilogue scenes from saved facts. Expose a final confirmation and exact consequences.
  Test expiry, optional locations, late warnings, reloads and every lever.
- **Exit check** — All four outcomes have a reachable history. No dead ends or duplicated rewards.
  Run the [release checks](Verification.md) and record playtest findings before extending the world.
