# Taking a turn in Shaft Nine

[Controls and story](Gameplay.md) · [C++ implementation](Implementation.md)

Each round starts with **6 AP** for the miner. The bar at the bottom shows whose turn it is
and how many points remain. The first shot counts. A miss still costs a rivet and AP.
Invalid orders leave both untouched. Waiting or holding a key never restores AP.

## Reading the grid

Press **C** to start a fight. The mint outline encloses all hexes reachable this turn.
Faint hexes are beyond your budget. The grid disappears during enemy turns and free exploration.
Every neighboring hex costs **1 AP** in any of the six directions. A route around a pillar or
living crawler can take more steps than the straight path suggests.

**Violet hexes with a diamond** leave an attack available after moving. Press **M** to switch.

- **Rivet gun.** A shot needs 3 AP, a loaded rivet and a clear line to a living crawler.
  Range and grazing cover can reduce the hit chance. A highlighted shot can still miss.
- **Melee.** A strike needs 2 AP and a living crawler in clear reach from the destination.
  The ammunition count does not matter.

Mint hexes without the diamond are reachable but leave no immediate attack with that weapon.
The current hex stays unmarked because you are already there.

### Comparing targets

Hover a violet hex before moving. Violet arcs mark each crawler you could attack from that
destination. The percentage above each health bar is that crawler's chance to be hit.
Solid cover hides a blocked target's percentage. Distance and grazing cover can give
two visible crawlers different odds. A valid melee strike shows **100%**.

Move the pointer to another hex or press **M** to compare. Hold **Shift** to aim at the
floor behind a fixture or creature. Hovering spends nothing and never rolls a shot.
Clicking the floor only moves you. Choose which crawler to attack after you arrive.

Hover to see the gold route and its cost. Steps beyond your AP turn red.
An occupied hex remains blocked. A fixture click includes its use cost, usually 2 AP.
If you cannot afford the whole order, nothing moves.
With 4 AP, a one-step move can leave a shot. A two-step move can leave a strike if you finish
beside a crawler. End your turn with **Enter** when you are ready.

## Spending AP

| Action | AP in combat | Effect |
| --- | ---: | --- |
| Move | 1 per hex | Follow the shortest legal route, including detours |
| Shoot | 3 | Spend one rivet. A hit removes 1 HP |
| Strike | 2 | Guaranteed 1 HP hit within 1.65 m with a clear line. No ammo needed |
| Reload | 2 or 1 | Refill the six-round magazine. Quick reload saves 1 AP |
| Open inventory | 2 | Pay on every opening. Closing is free |
| Apply dressing | 2 | Spend a dressing to restore up to 40 HP |
| First Aid | 3 | Restore up to 25 HP once per shift, or 40 at Fieldcraft 3 |
| Snare | 3 or 2 | The closest visible crawler skips a turn. Rigging 3 saves 1 AP. One use per shift |
| Brace | 2 | Reduce the first bite before your next turn by 10 HP |
| Use a fixture | 2 or 1 | Add movement to the price. Rigging 2 reduces the siding switch to 1 AP |

Switch weapons, check the journal, [train](Character.md) or browse skills for free. Inventory and healing are free
outside combat. Supplies and used skills carry through the shift. You start with six loaded
rivets and twelve spares. A direct reload with **R** avoids the cost of opening inventory.

## A first round to try

Press **C**, then hover over the floor and a crawler to compare options.
Move one hex for 1 AP, shoot for 3 and brace for 2. Or take two shots from where you stand.
Shots start at 85%. Subtract 15 percentage points beyond 4.5 m and 20 for grazing a column.
Solid rock blocks a shot entirely. Check the preview before clicking.

Press **Enter** even at zero AP. Unspent points expire. Each living, unsnared crawler
gets six AP to move or bite. A bite costs three AP and deals 15 damage, so a nearby
crawler can bite twice. The miner starts with 100 HP. Once the last crawler falls
or you divert the survivors, exploration resumes.
