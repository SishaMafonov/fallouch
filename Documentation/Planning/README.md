# Fallouch mechanics plan

[Documentation](../README.md) · [Playable build](../Gameplay.md) · [Current C++](../Implementation.md)

**Local build · 0.7.0 · 2026-12-29.** The Empty Shift ends with the tally-house reply.
Choose a [background](../Character.md) and train after two distinct objectives.
Explore freely until combat starts. On the [combat grid](Rules.md#combat), moving one hex
costs one of the miner's six action points. Hover over a violet hex to compare the
chance of hitting each available target from there.

## First playtest

Can someone discover the diversion without a hint, explain the six knocks and recognize
who heard the call after loading? In a second run, can they predict how far they can move
while keeping enough points for a shot?

| Read | Question it answers |
| --- | --- |
| [Research notes](Research.md) | Which mechanics and failure cases informed this plan? |
| [Visual atmosphere](Atmosphere.md) | Which cues could guide the player through the mine? |
| [Six Below](Story.md) | What happens, who wants what, and what can the player change? |
| [First playable chapter](FirstChapter.md) | What exactly happens in Shaft Nine? |
| [Implementation order](Roadmap.md) | Where do the changes go in C++, and what blocks the next stage? |
| [Rules and tuning](Rules.md) | Which costs apply now and which belong to later chapters? |
| [Test plan](Verification.md) | Which combinations must work before each milestone closes? |

## Scope

- Keep Unreal 4.27.2, Visual Studio 2019, single-player C++, orthographic projection and the existing art.
- Launch the original real-time room with `-FallouchBaseline` for regression checks.
- The default chapter includes character creation, training and the starter kit from stage 3,
  plus the turn system from stage 4. Barter, travel and later acts remain proposals.
- Use the existing mine as the story's starting point. Add areas only when a choice needs them.
- Budget one chapter, then one short campaign. Defer a free-roaming world, party combat,
  crafting trees, procedural campaigns, multiplayer and voice production.
- Use original characters, locations, dialogue, art, numbers and quest logic.
  Keep the downloaded reference documents outside the runtime and version control.

## Decision points

After the first chapter, compare whether first-time players discover both routes.
Check whether the turn display makes the cost of moving, inspecting and using inventory clear.
After the first full tide cycle, tune the cost of saving both the crew and the market.
Record the playtest evidence in [Decisions](../Decisions.md) before treating these defaults as final.
