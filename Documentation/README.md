# Fallouch documentation

Play **The Empty Shift**, chapter one of Six Below, in Shaft Nine 0.7.0.
See [controls and saves](Gameplay.md), [setup](Setup.md) and the [campaign plan](Planning/README.md).

| Page | Use it to |
| --- | --- |
| [Game design](Design.md) | Understand the premise, goals and scope |
| [Mechanics plan](Planning/README.md) | Review the original plot, first chapter, C++ milestones and tests |
| [Reference analysis](Planning/Research.md) | Trace design proposals to the manual and walkthrough |
| [Visual atmosphere](Planning/Atmosphere.md) | Compare lighting, scenery, dialogue and sound with the proposed opening |
| [Gameplay](Gameplay.md) | Learn the controls and encounter rules |
| [Character creation and training](Character.md) | Choose a background, compare rank effects and spend objective credits |
| [Turn-based combat](Tactics.md) | Compare hit chances from a violet hex and plan the rest of the turn |
| [Decisions](Decisions.md) | See why technical and design choices were made |
| [Combat decisions](CombatDecisions.md) | Review the turn budget, hex grid and camera framing |
| [Implementation](Implementation.md) | Locate the code, map and material |
| [Setup and tests](Setup.md) | Open the solution, build, launch and verify |
| [Git hygiene](Hygiene.md) | Install the hook, review findings and confirm cleanup |
| [Change log](Changelog.md) | Trace each iteration, including the [initial setup and research](Changelog-2026-12-28.md) |

## Every iteration

1. Review the design and gameplay pages against what the player can do.
2. Update the implementation notes and any setup or cleanup steps that changed.
3. Record new decisions, their rationale and trade-offs. Link superseded decisions.
4. Add a dated change log entry with changes, verification and outstanding checks.
   Record a review with no change when a page still describes the current behavior.
5. Check the index, relative links and line counts. Keep each Markdown file at
   **100 lines or fewer**. Split a growing page by feature or period and link it here.

Do not put private reference files or machine-specific build outputs in these pages.
