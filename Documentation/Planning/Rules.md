# Proposed rules and tuning

[Plan](README.md) · [Roadmap](Roadmap.md) · [Story](Story.md)

These starting values are experiments for the campaign. The current build retains its existing values.

## Character and checks · Stage 3

- Offer three backgrounds with editable training in **Rigging**, **Fieldcraft** and **Persuasion**.
  Start each rank at zero. Allocate three points, with at most two per discipline at creation.
  A preset places two in its specialty and one in a supporting skill. Explain effects before confirming.
- Rigging speeds fitting a brake clamp. Fieldcraft locates a salvage cache.
  Persuasion can recruit dockhands by testimony alone. No skill is mandatory to use the main levers.
- Use visible, deterministic thresholds for story actions. Show required rank, current rank,
  evidence or tool bonus and a fallback. A canceled or ineligible option changes nothing.
- Award one training credit per distinct resolved objective. After two credits, choose a rank increase
  up to three or a technique such as faster reload. No credit for repeatedly checking a prop.
- Track the keeper's trust separately from public warning. Journal entries explain changes in price,
  volunteer availability and access to testimony. No hidden global morality meter.

## Items and barter · Stage 3

- Start with one tool slot, one weapon, a six-rivet magazine, reserve ammunition and a dressing.
  Stack identical supplies by definition and condition. Treat a loaded magazine as part of its weapon.
- Store weight in integer units. Preview the resulting load of both parties before transferring anything.
  Reject over-capacity offers, insufficient payment or stale stock together. Cancel restores the offer.
- Keep evidence and fitted parts as quest facts. Mark an unfitted clamp as a protected item.
  Provide an unarmed action and access to the diversion switch even with no ammunition.
- Give the player three scrip. A clamp costs three, or two with Nell's trust.
  A dressing costs one. Spending the last scrip opens a slower salvage route.

## Tactical trial · Stage 4

- Explore in real time. On hostility, finish the triggering action once and freeze free movement.
  A player-initiated attack is the first paid action of the turn. No free opening shot.
- Use six action points per actor per turn. Move for one per 120 cm of actual path, rounded up.
  A 250 cm detour costs three. Reject an unaffordable route or offer an explicit shorter endpoint.
- Fire for three, reload for two, strike for two, operate a switch or use a dressing for two.
  Inspecting, opening a panel and canceling are free. End turn explicitly. Unspent points expire.
- Use a single sight check for preview, enemies and execution. Stone blocks shots and melee.
  Start at 85% ranged accuracy, subtract 15 points past 450 cm and 20 for partial cover.
  Full blockage forbids the shot. Display the modifiers, roll once, then apply armor and damage.
- Defend costs two and mitigates the next hit until the actor's next turn. Keep balance values in one table.
  Defeat, diversion or safe withdrawal ends combat. Retreat alone cannot complete the track objective.
- Enemies choose a reachable target, approach around cover, attack within range or end their turn.
  Cap blocked retries. Revalidate each order, spend once and restore turn order and random state on load.

## Tide clock

Stage 5 starts the tide at **0 of 6** after the first tally-house briefing.
The warning and trust established by the radio carry forward. Preview the new time before confirmation.

| Action | Marks | Result |
| --- | --- | --- |
| Travel one road | 1 | Each pair of the tally house, yard and headworks is connected. |
| Recruit at the tally house | 0 or 1 | Public warning already recruited help. Tags or Persuasion 2 recruit instantly. Demonstrating the signal takes one. Recruiting warns the market. |
| Obtain a clamp at the yard | 0, 1 or 2 | Buy instantly, find one with Fieldcraft 2 in one, otherwise salvage in two. |
| Fit the clamp at the headworks | 0 or 1 | Rigging 2 fits it immediately. Anyone can use the bench in one. |
| Rest | 1 | Restore health at a safe site. Show a deadline warning first. |
| Commit a final lever | 1 | Resolve the chosen outcome before evaluating expiry. |

At mark six without a committed outcome, the automatic shutter drops.
A lever started at five succeeds. Any other action reaching six triggers expiry after its effects.
Reading, local movement, combat animations, saving and reloading cost no tide time.
Revisiting a location never resets the deadline. The HUD shows a countdown and warns before losing a route.
