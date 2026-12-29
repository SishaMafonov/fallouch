# Rules and tuning

[Plan](README.md) · [Roadmap](Roadmap.md) · [Story](Story.md)

## Combat

The local chapter starts with 100 HP, six loaded rivets, 12 spares and one dressing.
Exploration, inventory access, healing and reloading cost no action points outside combat.
Supplies and skill uses still count. Check [controls](../Gameplay.md) for keys and panel actions.

Cross the warning stripe, start combat explicitly or make a valid attack to take the first turn.
An opening attack spends its normal cost. Each actor has six action points (AP) per turn.
The miner ends the turn explicitly, even at zero AP. Unspent points expire.
Each surviving crawler then acts in sequence before the miner gets six fresh AP.

Combat brings up a pointy-top hex grid centered on the miner's position at engagement.
Each living crawler takes the nearest free hex. Exploration uses continuous movement.
Adjacent centers are 120 cm apart. The miner and crawlers spend 1 AP per adjacent step.
The shortest legal route stays inside the room and avoids columns and living combatants.

The mint boundary encloses reachable hexes. Hover for a gold route. Excess steps turn red.
Violet diamonds mark moves that leave a legal attack with the selected weapon.
Hover over a violet hex to highlight each crawler you could attack from that destination.
Each highlighted crawler shows its own hit percentage after accounting for the move.
Hold **Shift** to preview the floor behind a fixture or crawler. Occupied hexes stay blocked.
Hovering spends no AP or ammunition and rolls no dice. Clicking the floor only moves the miner.

Add 2 AP to use a fixture. A three-step approach and a switch pull cost 5 AP together,
or 4 AP with Rigging 2. See the [action costs](../Tactics.md#spending-ap).
A crawler needs a clear line to the miner within 136 cm to bite.
A bite costs 3 AP and deals 15 damage, or 5 against a braced miner.

Ranged accuracy starts at 85%. Subtract 15 percentage points beyond 450 cm and 20 for grazing cover.
Solid cover blocks attacks. Check each target against the destination's range and line of sight.
Opening the journal or skills panel costs nothing. A committed walk plays to its endpoint.
Defeat both crawlers or divert the survivors to restore free exploration.

See [costs](../../Source/Fallouch/CaveTactics.h), [orders](../../Source/Fallouch/CaveTactics.cpp)
and [combat tests](../../Source/Fallouch/Tests/TacticsTests.cpp).

## Saving a turn

Schema 3 stores the current round, AP, positions, health, ammunition, supplies, open pack,
spent skills, active guard, snared target, random seed and chapter facts.
Save between actions on the miner's turn or during exploration. Wait for paid movement,
enemy turns and the siding sequence to finish. A manual combat save carries its safe retry point.
Schema 3 also keeps the profile, chest cache and private support. Older saves start balanced.
When loading a fight from before the grid, living crawlers move to the nearest free hex.
Loading a schema 1 fight keeps positions, wounds and story progress. Old cooldowns expire.
The miner starts round one with full AP, a fresh kit and unused skills.

## Character and checks · Stage 3

The [crew register](../Character.md) offers editable presets for Rigging, Fieldcraft and Persuasion.
Allocate three points, up to two per skill. Each distinct objective earns one credit.
Two credits buy one rank up to three, or quick reload. Previewing a purchase costs nothing.
Rigging discounts the switch, Fieldcraft locates a dressing and Persuasion can bring dockhands.
The journal distinguishes Nell's trust and private help from a public warning.

## Later campaign proposals

- Extend the skills to brake fitting and salvage. No skill is mandatory to use the main levers.
- Keep checks deterministic. Show the requirement, current rank, evidence or tool bonus and fallback.
- Let later warnings coexist with trust. Explain price and volunteer changes in the journal.

### Items and barter · Stage 3

- Add a tool slot and stack identical supplies by definition and condition.
  Treat a loaded magazine as part of its weapon.
- Store weight in integer units. Preview the resulting load of both parties before transferring anything.
  Reject over-capacity offers, insufficient payment or stale stock together. Cancel restores the offer.
- Keep evidence and fitted parts as quest facts. Mark an unfitted clamp as a protected item.
  Provide an unarmed action and access to the diversion switch even with no ammunition.
- Give the player three scrip. A clamp costs three, or two with Nell's trust.
  A dressing costs one. Spending the last scrip opens a slower salvage route.

## Tide clock

The stage 5 proposal starts the tide at **0 of 6** after the first tally-house briefing.
The warning and trust established by the radio carry forward. Preview the new time before confirmation.

| Action | Marks | Result |
| --- | --- | --- |
| Travel one road | 1 | Each pair of the tally house, yard and headworks is connected. |
| Recruit at the tally house | 0 or 1 | Keep help already promised by either channel. Otherwise tags or Persuasion 2 recruit instantly. Demonstrating the signal takes one. New recruitment warns the market. |
| Obtain a clamp at the yard | 0, 1 or 2 | Buy instantly, find one with Fieldcraft 2 in one, otherwise salvage in two. |
| Fit the clamp at the headworks | 0 or 1 | Rigging 2 fits it immediately. Anyone can use the bench in one. |
| Rest | 1 | Restore health at a safe site. Show a deadline warning first. |
| Commit a final lever | 1 | Resolve the chosen outcome before evaluating expiry. |

At mark six without a committed outcome, the automatic shutter drops.
A lever started at five succeeds. Any other action reaching six triggers expiry after its effects.
Reading, local movement, combat animations, saving and reloading cost no tide time.
Revisiting a location never resets the deadline. The HUD shows a countdown and warns before losing a route.
