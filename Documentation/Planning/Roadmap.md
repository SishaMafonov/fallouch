# C++ implementation order

[Plan](README.md) · [Current runtime](../Implementation.md) · [Test matrix](Verification.md)

Work in order. Each stage ends with a playable check and a documentation update.
The proposed types below are names for future work. The current module remains unchanged.

## 0 · Preserve a known-good room

- Capture the real-time baseline from [CaveTests.cpp](../../Source/Fallouch/Tests/CaveTests.cpp).
  Start the existing room explicitly as a test scenario when campaign play becomes the default.
- Keep the existing movement, auto-fire, win, loss and restart assertions on that scenario.
- **Exit check** — Build both Win64 targets. Run the four original tests and save both viewport captures.

## 1 · Make one decision persist

- Own an `FCampaignState` in a `UGameInstanceSubsystem`. Keep rules in plain C++.
  Use stable IDs for the room, actor, prop, objective and item. Never persist array offsets or actor pointers.
- Save version, location, position, health, hostility, creature state, facts and claimed rewards via `USaveGame`.
  Preserve remaining cooldowns. Rebuild movement paths and visuals on load. Reject unsupported saves safely.
- Add an inspect action for the rail and a journal entry. Route keyboard and pointer actions through
  one validate/apply operation. Return the cost, refusal reason and effects for HUD feedback.
- **Exit check** — Inspect, save, quit, reopen and inspect again. Exactly one journal fact exists.

## 2 · Deliver [the first chapter](FirstChapter.md)

- In [CaveEncounter.cpp](../../Source/Fallouch/CaveEncounter.cpp), separate creature alert state from quest success.
  Replace movement-triggered combat and the kill-only exit in the campaign. Keep both in the baseline.
- Share interaction anchors between [CaveScenery.cpp](../../Source/Fallouch/CaveScenery.cpp) and
  [CaveGameMode.cpp](../../Source/Fallouch/CaveGameMode.cpp). The current static mesh has no collision.
  Resolve UI first, then actor or prop, then ground. Never convert a refused action to a walk.
- Add diversion, evidence, two radio choices and the exit checkpoint. Replace the kill-only campaign HUD
  with journal objectives and reason text. Disable movement and auto-fire while the radio has focus.
- **Exit check** — All eight opening histories work, including no kills. Restart restores the chapter checkpoint.

## 3 · Character, inventory and economy

- Define small C++ tables for specialties, checks, equipment, stacks and merchant stock.
  Store instance quantities and condition in saves. Add a schema migration from the opening chapter.
- Implement two-sided trade, ammunition, healing and equivalent advancement for alternative routes.
  Add a practice loadout and one trader on the radio before modeling an entire town.
- **Exit check** — Every specialty has a useful action. Empty inventory and failed trade leave a way out.

## 4 · Tactical combat trial

- Extract route and sight queries from `FCaveEncounter`. Preview a command using the same rules as execution.
  Add initiative, action points, movement, fire, reload, interact, defend, withdrawal and enemy turns.
- Gate real-time `Step`, cooldowns and held Space while turns are active. Animate committed outcomes separately.
  Extend the save version with turn order, remaining points, conditions and random stream state.
- **Exit check** — No idle time is charged. Preview and actual cost agree. Compare player comprehension
  against the baseline. Decide whether to retain turns before producing more encounters.

## 5 · Places, people and travel

- Replace the three fixed mesh slots, enemy indexing and `M_Stone` shadow parameters with an ID-based roster
  and per-actor shadows. Test empty rooms before spawning people. Store room changes independently.
- Add the tally house, machine yard and headworks as linked scenes. Use small dialogue nodes with
  prerequisites, effects, fallback text and a safe exit. Add the ledger, volunteers, clamp and tide clock.
- Add maps to [cook settings](../../Config/DefaultGame.ini) and protect dynamically loaded content
  in [Keep.txt](../../Scripts/Hygiene/Keep.txt) when needed. Test a cooked build.
- **Exit check** — Leave and return without respawns or duplicates. Complete direct and detour routes.

## 6 · Resolve the campaign

- Derive the three epilogue scenes from saved facts. Expose a final confirmation and exact consequences.
  Test expiry, optional locations, late warnings, reloads and every lever.
- **Exit check** — All four outcomes have a reachable history. No dead ends or duplicated rewards.
  Run the [release checks](Verification.md) and record playtest findings before extending the world.
