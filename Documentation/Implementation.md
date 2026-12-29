# Implementation

[Documentation](README.md) · [Verification](Setup.md)

## Runtime

[Fallouch.uproject](../Fallouch.uproject) loads one runtime module and Unreal's
Procedural Mesh Component plugin. Both targets use the same C++ gameplay.
[DefaultEngine.ini](../Config/DefaultEngine.ini) selects the map and native game mode.

| Source | Responsibility |
| --- | --- |
| [CaveGameMode.h](../Source/Fallouch/CaveGameMode.h) | Game mode, pawn and HUD declarations |
| [CaveGameMode.cpp](../Source/Fallouch/CaveGameMode.cpp) | Spawn, input, camera, mesh updates and material parameters |
| [CaveEncounter.h](../Source/Fallouch/CaveEncounter.h) | Actors, round, AP, supplies and status effects |
| [CaveProfile.cpp](../Source/Fallouch/CaveProfile.cpp) | [Character](Character.md) presets, editable ranks, training budget and validation |
| [CaveEncounter.cpp](../Source/Fallouch/CaveEncounter.cpp) | Exploration, routing, line of sight, retreat and baseline combat |
| [CaveTactics.h](../Source/Fallouch/CaveTactics.h) | Order types, costs, weapon range and hex spacing |
| [CaveHexGrid.cpp](../Source/Fallouch/CaveHexGrid.cpp) | Axial coordinates, occupancy, reachability and shortest combat paths |
| [CaveTactics.cpp](../Source/Fallouch/CaveTactics.cpp) | Previews, paid actions, hit rolls, enemy turns and movement playback |
| [CaveChapter.cpp](../Source/Fallouch/CaveChapter.cpp) | Shared prop anchors, chapter facts, prerequisites, objective order and radio replies |
| [CaveCampaign.cpp](../Source/Fallouch/CaveCampaign.cpp) | Game-instance retry point, save schema, validation and slot replacement |
| [CaveShift.cpp](../Source/Fallouch/CaveShift.cpp) | Character drafts, modal input, shift controls, pulse timing, impacts and prop updates |
| [CaveScenery.cpp](../Source/Fallouch/CaveScenery.cpp) | Generated chamber, strata, entrance, props and local color |
| [MineProps.cpp](../Source/Fallouch/MineProps.cpp) | Pipework, hazard line, signal rail, tagged chest, radio, siding and lamps |
| [CaveFigures.cpp](../Source/Fallouch/CaveFigures.cpp) | Miner, equipment, creatures and animation poses |
| [CaveMesh.cpp](../Source/Fallouch/CaveMesh.cpp) | Triangles, faceted solids, lighting and procedural mesh sections |
| [CaveHUD.cpp](../Source/Fallouch/CaveHUD.cpp) | Reticle, hit feedback and original encounter overlay |
| [ChapterHUD.cpp](../Source/Fallouch/ChapterHUD.cpp) | AP bar, route previews, panel drawing and hit tests |
| [Tests](../Source/Fallouch/Tests) | Simulation, persistence and rendered gameplay scenarios |

## Coordinate and simulation rules

- World units are centimeters. Positive X points right. Positive Y points toward the camera.
  Z points up. The camera looks down at 35.264° with an orthographic projection.
- Project the pointer ray onto Z = 0 for movement and Z = 65 for crawler targeting.
  Resolve the HUD first, then the core of an attacking crawler, prop bounds, other targets and ground.
  Shift skips props and targets in combat. A refused action consumes the click.
- Exploration, diversion and baseline pursuit use a visibility graph around both pillars.
  Props have interaction anchors and no physical collision.
- Each simulation step runs in slices of at most 1/30 second. The pawn limits catch-up
  to 0.15 seconds per frame. The camera stays centered on the room.

## Combat

The chapter enters combat at the warning stripe, on a valid attack or by explicit order.
The old cooldown loop runs only in the baseline. Actor zero is the miner. Actor indices
one and two refer to the west and east crawlers. Each living actor starts with a fresh budget.

- `Quote` and `QuoteUse` return the target, price, chance, path or reason for refusal.
  `Order` and `Interact` recalculate at commit time. A preview never advances the random stream.
- The miner's position is an origin for the pointy-top grid. Axial axes run east and southeast.
  Hex centers are 120 cm apart. The miner stays on this lattice through every step.
  On entry or restoration, living crawlers align to distinct open centers. Schema 2 stays valid.
- `FloodHexes` uses breadth-first search. Room edges, pillars, obstructed edges and living actors
  limit travel. `MovementGrid` exposes the step count at each cell for the HUD to compare with AP.
- `HexRoute` reconstructs the chain of parents to the selected cell or nearest usable approach.
  The miner pays once for the full path and any interaction. Crawlers take the affordable prefix.
  `AnimateRoute` follows those same centers. Invalid orders never fall back to another tile.
- `CanAttackAfterMove` tests the selected weapon against the AP left after walking.
  On violet floor hover, `AttacksAfterMove` calls `QuoteAttack` from the proposed center
  for each enemy. The HUD draws the legal results for one frame. Real attacks share the
  same reach, sight, cover and range checks. Only `ResolveAttack` rolls a shot.
- `StepTurn` plays committed moves and enemy orders. It cannot consume held input or regenerate AP.
  `AdvanceActor` skips dead or snared crawlers. A diversion or the final kill ends the turn loop.
- [Combat rules](Tactics.md) describe the budget. The [tests](../Source/Fallouch/Tests/TacticsTests.cpp)
  cover refusal, exact costs, movement timing and explicit turn changes.

## Art pipeline

[ShaftNine.umap](../Content/Cave/ShaftNine.umap) contains a player start.
Play spawns the native pawn and generates the scene with seed 82719.
The original room has four mesh components, one for scenery and three figures.
The chapter adds a fifth for changing mechanisms. A lamp pulse, cart motion or changed fact
updates that mesh. Hiding a diverted crawler also moves its material shadow out of the room.
The static cave uploads once. Each character updates vertex positions and colors
at up to 30 poses per second with additional immediate attack and health feedback.

[M_Stone](../Content/Cave/M_Stone.uasset) is the single two-sided unlit material.
Its custom expression adds world-space grain and contact shadows. Vertex RGB stores
pigment and alpha adds glow. The `Miner`, `BugA` and `BugB` parameters carry XY positions.
`Miner.z` drives the muzzle flash. Stock strikes use a separate two-handed pose and suppress the flash.
Another creature requires changes to material parameters, meshes, the roster and tests.

## Saves and cues

The pawn runs a plain `FCaveEncounter` with `FCampaignState` facts. The game-instance subsystem
owns the retry snapshot. The journal and ending derive their text from the same facts.
`UShaftSave` v3 stores bodies, location, tags, channel, reward IDs, profile, cache and private support.
It preserves the round, AP, open inventory, supplies, used skills, brace, snares and next roll seed.
Only decision points are saved. A v1 fight keeps positions, wounds and choices and starts with
a full kit and player turn. Input, weapon selection and paths are transient.
Combat saves embed the safe retry. V1 and v2 loads get balanced ranks and keep all earned credits.
Check the byte limit and CRC before deserialization, then validate a candidate before replacing live state.
Win64 replaces the slot from a sibling temporary file. The two files are `SixBelow_Manual.sav`
and `SixBelow_Checkpoint.sav`. Render tests use `FallouchTest_` and rule tests use unique fixtures.

The C++ rail pulse counter drives both captions and lamps. Each blow queues a short procedural
steel resonance at 24 kHz. A muted run follows the same schedule. No dialogue recording is required.
See [later stages](Planning/Roadmap.md) for trading, scene transitions and the tide clock.
