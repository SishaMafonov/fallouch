# First playable chapter · The empty shift

[Plan](README.md) · [Story](Story.md) · [Stage gates](Roadmap.md) · [Tests](Verification.md)

**Target for stages 1–2.** One uninterrupted trip through the existing cave.
A first-time player should finish in roughly five minutes and understand what the radio choice changed.
No new level, character creator, tactical turns or campaign clock is needed yet.
See the [visual checks](Atmosphere.md#apply-the-questions-to-shaft-nine) for safe rail access and chest identification.

## Walkthrough for playtesting

1. **Listen.** Start by the rail with both crawlers idle. The six pulses have captions and lamp flashes.
   The objective reads “Find out who's signaling.” Inspect the rail to reveal the distress call.
2. **Look around.** Hovering identifies the rail, supply chest, siding switch, radio and exit.
   Clicking a distant object walks the miner within reach. Canceling a walk cancels its pending action.
   Place the rail, radio and switch on the safe side of the room. Keep every route accessible.
3. **Secure the track.** A shot or an obvious marked danger boundary wakes the crawlers.
   Defeat both, or pull the switch to rattle an empty ore cart and close the siding behind them.
   A surviving crawler can still be diverted after a fight starts. Show its retreat before closing the gate.
4. **Investigate.** The supply chest offers six dated tags as a single piece of evidence.
   Searching it is optional. Leave it available if opened before the signal is decoded.
5. **Call.** When the track is secure and the signal is understood, offer two radio channels.
   “Warn the market” promises evacuation and hands at the dock.
   “Call Nell alone” promises workshop help and warns that the market will remain unaware.
   Allow cancel. Confirming locks the channel for this run and records the reply.
6. **Leave.** If the player tries the exit early, name the missing step and mark it.
   After the call, the lamp at IX changes and the journal points there. Crossing the exit
   writes a checkpoint and displays one of two tally-house replies. End the preview there.

## State that must survive a save

| Field | Values | Invariant |
| --- | --- | --- |
| Signal understood | No, yes | Replaying the signal never awards progress twice. |
| Track | Unsafe, cleared, diverted | Cleared requires zero living crawlers. Diversion removes survivors from pursuit. |
| Evidence | Absent, tags recovered | Reopening an empty chest cannot duplicate evidence. |
| First call | None, public, private | Requires signal and a safe track. Committed once. |
| Handoff | In shaft, tally house | The same exit cannot issue a second reward. |
| Reward ledger | Set of completed objective IDs | Both track resolutions grant the same single credit. |

Compute the next objective from these facts in order of unmet requirements.
Permit early chest discovery, track resolution before inspection, and a late return for the tags.
Keep the original call immutable even if a later conversation warns the market.

## Completion check

Exercise both track resolutions × both channels × with and without tags, for eight completed histories.
Reload once before confirming the call and once after the exit in every history.
The radio reply, disposition, defeated enemies, spent items and future options must agree.
Check the diversion without ever firing. No frame-rate-dependent timer may force a choice.
