# First playable chapter · The empty shift

[Plan](README.md) · [Story](Story.md) · [Stage gates](Roadmap.md) · [Tests](Verification.md)

**Local build · 0.7.0.** One trip through the cave with free exploration and turn-based fights.
The original five-minute target needs timing on both routes. Ask whom the player warned and why.
Review [controls and checkpoints](../Gameplay.md), [combat costs](Rules.md#combat)
and [visual checks](Atmosphere.md#apply-the-questions-to-shaft-nine) for the rail and chest.

## Walkthrough for playtesting

Choose a [background](../Character.md), edit the starting ranks and press Enter to begin.

1. **Listen.** Start by the rail with both crawlers idle. The six pulses have captions and lamp flashes.
   The objective reads “Find out who's signaling.” Inspect the rail to reveal the distress call.
2. **Look around.** Hover over the rail, pay chest, siding switch, radio and exit.
   In exploration, clicking a usable fixture walks the miner into reach. Cancel to drop the pending action.
   Trying the locked exit explains the missing step from safety.
3. **Secure the track.** Pull the siding switch before crossing the stripe for a peaceful route.
   The cart rattles away. The crawlers follow and the gate shuts behind them.
   Alternatively, cross the stripe, start combat explicitly or attack. The miner takes the first turn.
   Hover over a violet hex to compare the miner's chance of hitting each highlighted crawler from there.
   Defeat both crawlers or divert the survivors. Count the hex steps needed to get within reach
   of the switch and reserve 2 AP to pull it, or 1 AP with Rigging 2.
4. **Investigate.** The optional pay chest holds six dated tags as one piece of evidence.
   Try taking them before inspecting the rail and, on another run, after the call.
   Train Fieldcraft to rank 2 and return for an extra dressing. Check the credit total.
5. **Call.** With the track secure and the signal understood, choose between two radio channels.
   “Warn the market” promises evacuation and hands at the dock.
   “Call Nell alone” promises workshop help and warns that the market will remain unaware.
   Compare private help with tags, with Persuasion 2, and without either.
   Try canceling once. Confirming locks the channel for this run and records the reply.
6. **Leave.** After the call, the lamp at IX changes and the journal points there.
   Crossing the exit writes a checkpoint and ends the chapter with the confirmed reply.

## State that must survive a save

| Field | Values | Invariant |
| --- | --- | --- |
| Signal understood | No, yes | Replaying the signal never awards progress twice. |
| Track | Unsafe, cleared, diverted | Cleared requires zero living crawlers. Diversion removes survivors from pursuit. |
| Evidence | Absent, tags recovered | Reopening an empty chest cannot duplicate evidence. |
| First call | None, public, private | Requires signal and a safe track. Committed once. |
| Private help | None, tags, testimony, confession | Later evidence or training cannot change the call. |
| Profile | Background, initial ranks, increases, quick reload | Three starting points. Two earned credits per upgrade. |
| Cache | Hidden, claimed | Fieldcraft 2 grants at most one extra dressing. |
| Handoff | In shaft, tally house | The same exit cannot issue a second reward. |
| Reward ledger | Set of completed objective IDs | Both track resolutions grant the same single credit. |
| Combat | Round, AP, guard, snared crawler, next roll | Resume at the miner's decision with the same options and costs. |
| Kit | Magazine, spare rivets, dressing, open inventory, spent skills | Loading cannot refund a paid action or replenish a supply. |

Compute the next objective from these facts in order of unmet requirements.
Permit early chest discovery, track resolution before inspection, and a late return for the tags.
Keep the original call immutable even if a later conversation warns the market.

## Completion check

Exercise both track resolutions × both channels × with and without tags, for eight completed histories.
Save before opening the radio. Reload that slot, confirm the call and leave.
Load the exit checkpoint in every history.
The radio reply, track resolution, defeated enemies, remaining supplies and future options must agree.
Try the diversion without firing and again with one crawler down. Keep the same reward in both cases.
For the combat route, spend three points on a shot, save, reload and verify that three remain.
At zero AP the player still chooses when to end the turn.
