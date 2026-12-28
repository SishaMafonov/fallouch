# Fallouch mechanics plan

[Documentation](../README.md) · [Playable build](../Gameplay.md) · [Current C++](../Implementation.md)

**Planning draft · 2026-12-28.** The current build is still Shaft Nine 0.1.0.
The opening, rules, costs and names below are proposals. No campaign code has shipped.

## What to build first

Make one room support two ways past the crawlers. Let the miner hear six people
signaling from below, decide who hears their distress call, and leave through the lit tunnel.
On reload, the same people should remember that decision. Test this before building a second area.

| Read | Question it answers |
| --- | --- |
| [Research notes](Research.md) | Which mechanics and failure cases informed this plan? |
| [Visual atmosphere](Atmosphere.md) | Which cues could guide the player through the mine? |
| [Six Below](Story.md) | What happens, who wants what, and what can the player change? |
| [First playable chapter](FirstChapter.md) | What exactly happens in Shaft Nine? |
| [Implementation order](Roadmap.md) | Where do the changes go in C++, and what blocks the next stage? |
| [Rule proposals](Rules.md) | How do builds, actions, combat, trade and time interact? |
| [Test plan](Verification.md) | Which combinations must work before each milestone closes? |

## Scope

- Keep Unreal 4.27.2, Visual Studio 2019, single-player C++, orthographic projection and the existing art.
- Preserve the real-time room as a regression scenario. Trial turn-based combat in the campaign separately.
- Use the existing mine as the story's starting point. Add areas only when a choice needs them.
- Budget one chapter, then one short campaign. Defer a free-roaming world, party combat,
  crafting trees, procedural campaigns, multiplayer and voice production.
- Use original characters, locations, dialogue, art, numbers and quest logic.
  Keep the downloaded reference documents outside the runtime and version control.

## Decision points

After the first chapter, compare whether first-time players discover both routes.
After the tactical prototype, decide whether to retain turns or extend real-time play.
After the first full tide cycle, tune the cost of saving both the crew and the market.
Record the playtest evidence in [Decisions](../Decisions.md) before treating these defaults as final.
