# Combat decisions

[Decision history](Decisions.md) · [Player guide](Tactics.md) · [Implementation](Implementation.md)

## 2026-12-29 · Shaft Nine

### 012 · Make combat turn-based in chapter one

The player needs to trade movement, attacks, inventory and skills against one budget.
Bring these decisions forward from the later [roadmap](Planning/Roadmap.md) milestone.
Keep real-time combat in the [009](Decisions.md#009--keep-both-outcomes-distinct) regression room only.
Use [six AP](Tactics.md) as a starting balance and require an explicit end turn even at zero.
Charge the first attack and every inventory opening. Browsing skills stays free.
Price paths before travel and play the paid route without interruption. This makes the
preview reliable at the cost of mid-walk cancellation. Keep exploration and diversion accessible.
Migrate older fights with full AP because the old cooldown has no equivalent turn state.

### 013 · Price movement by hex

The earlier distance calculation made it hard to predict which destinations left AP for
an attack. In 0.4.0 each adjacent step costs 1 AP. Use one breadth-first search algorithm
to determine the reachable area, the route preview and the actual cost. Count detours.
Spend the entire cost on commit as in decision 012. Keep fixture use separate from movement.
The [training rules](Character.md) reduce the 2 AP switch cost at Rigging 2.

Anchor the board at the miner so entering combat preserves the player's position.
Living crawlers may shift to a nearby free hex. Keeping the current miner center as the
origin lets existing combat saves recreate the same lattice without storing a second map.
Free movement returns once the track is secure.

Show the remaining range with a mint boundary and turn the gold path red beyond that range.
Keep the bottom row above the action bar with one camera framing for exploration and combat.
Allow Shift-click to target the floor where a prop or shell overlaps a tile.
Leave ordinary clicks available for interaction and attacks.

### 014 · Show an available attack from the destination

The player wants to plan a move and a follow-up attack together. Use the actual shortest
path cost and evaluate the selected weapon from the proposed hex. A strike also needs
a nearby target. A shot needs a loaded rivet. Both require a visible living enemy.
Include a risky shot whenever the game would let the player take it.

Use violet and a diamond for these destinations. Keep the mint movement boundary, gold route
and red over-budget steps from decision 013. Hover text confirms the attack and remaining AP.
Recalculate when the player switches weapons. Keep movement and targeting separate so the
player can reconsider on arrival without firing or spending the reserved points.

### 015 · Compare targets before moving

A violet hex may leave several targets available. Show a separate hit percentage above
each eligible crawler and mark it with violet arcs. This lets the player compare positions
without committing the walk. Hold Shift to inspect a floor hex behind a clickable object.

Use the proposed center for reach, sight, range and cover. Deduct the quoted movement cost
from the hypothetical AP budget. Use the same attack calculation as the direct target preview.
Compute detailed chances only for the hovered hex and discard them with the current frame.
This keeps hover independent of the random sequence, the save format and the next order.
