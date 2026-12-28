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
| [CaveEncounter.h](../Source/Fallouch/CaveEncounter.h) | Encounter state, health, cooldowns and positions |
| [CaveEncounter.cpp](../Source/Fallouch/CaveEncounter.cpp) | Routing, pursuit, attacks, line of sight and outcomes |
| [CaveScenery.cpp](../Source/Fallouch/CaveScenery.cpp) | Generated chamber, strata, entrance, props and local color |
| [CaveFigures.cpp](../Source/Fallouch/CaveFigures.cpp) | Miner, equipment, creatures and animation poses |
| [CaveMesh.cpp](../Source/Fallouch/CaveMesh.cpp) | Triangles, faceted solids, lighting and procedural mesh sections |
| [CaveHUD.cpp](../Source/Fallouch/CaveHUD.cpp) | Health, objective, reticle, hit feedback and end state |
| [CaveTests.cpp](../Source/Fallouch/Tests/CaveTests.cpp) | Simulation and runtime automation |

## Coordinate and simulation rules

- World units are centimeters. Positive X points right. Positive Y points toward the camera.
  Z points up. The camera looks down at 35.264° with an orthographic projection.
- Project the pointer ray onto Z = 0 for movement and Z = 65 for crawler targeting.
- Keep the encounter independent of scene geometry. The play area is an octagon with two
  circular pillars. Click routes and pursuit use a visibility graph around each pillar.
  WASD cancels the route. Decorative rocks, crystals, crates and rails have no collision.
- Each simulation step runs in slices of at most 1/30 second. The pawn limits catch-up
  to 0.15 seconds per frame. The camera stays centered on the room.

## Art pipeline

[ShaftNine.umap](../Content/Cave/ShaftNine.umap) contains a player start.
Play spawns the native pawn and generates the scene with seed 82719.
There are four mesh components, one for scenery and three for figures.
The static cave uploads once. Each character updates vertex positions and colors
at up to 30 poses per second with additional immediate attack and health feedback.

[M_Stone](../Content/Cave/M_Stone.uasset) is the single two-sided unlit material.
Its custom expression adds world-space grain and contact shadows. Vertex RGB stores
pigment and alpha adds glow. The `Miner`, `BugA` and `BugB` parameters carry XY positions.
`Miner.z` drives the muzzle flash. Adding another creature requires updating that fixed
parameter set, the pawn's mesh list, the encounter roster and tests.

## Proposed changes

The [C++ roadmap](Planning/Roadmap.md) starts with a baseline scenario and a persistent
inspection. It identifies the code changes needed before extra actors, travel and turns.
See the [acceptance plan](Planning/Verification.md) for future checks.
