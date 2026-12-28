# Acceptance and playtest plan

[Plan](README.md) · [Roadmap](Roadmap.md) · [Rule proposals](Rules.md)

These are future checks. The planning review covers document consistency and route arithmetic only.

## Automated checks by stage

| Stage | Scenario | Required observation |
| --- | --- | --- |
| 0 | Run the original room | Existing Combat, Movement, Restart and Stage tests still pass at both sizes. |
| 1 | Save and reload a rail inspection | Same signal, position, health and journal. No second reward or hostility change. |
| 1 | Load a corrupt or unsupported slot | Explain the error. Leave the live game and last good slot intact. |
| 2 | Cross both track outcomes, both channels and evidence yes/no | Eight distinct histories reach the exit. Verify reply and tags after reloading each. |
| 2 | Interact early, cancel movement, click through the radio | Show the missing step. No accidental movement, shot or choice. |
| 2 | Divert zero-kill and after one defeat | Survivors leave pursuit. Closed gate and journal agree after returning. |
| 2 | Repeat a signal, switch, chest, call or handoff | No duplicate facts, rewards or transitions. |
| 3 | Load a prior-stage save | New fields get safe defaults. Existing evidence and objectives survive. |
| 3 | Buy, cancel, reject overweight, reload and heal | Item and currency totals balance. Failed actions leave both inventories intact. |
| 3 | Attempt each task with a minimum-rank build | An explicit fallback exists for every required step. |
| 4 | Walk around a pillar, fire through cover, cancel or run out of points | Preview equals actual cost. Invalid attacks spend no ammunition or points. |
| 4 | Save at a turn boundary and replay the same orders at different frame rates | Same initiative, hits and damage. An open menu and held Space cannot advance turns. |
| 5 | Revisit each area in different orders | No new stock, repeated rewards, restored enemies or clock reset unless explicitly scheduled. |
| 5 | Leave the yard unvisited | Both basic levers remain available. No missing scene or reference. |
| 6 | Commit at mark five, wait to mark six, reload after resolution | Exactly one outcome. No second lever or different epilogue after load. |

## Worked routes

Time starts after the briefing. Each row gives the elapsed marks in order of play.

| History | Costs | Expected |
| --- | --- | --- |
| Either call, direct to headworks, lift | Travel 1 + lift 1 | Rescue at 2. Warning determines market losses. |
| Either call, direct to headworks, close | Travel 1 + close 1 | Shutter at 2. Tags determine whether names return. |
| Public, no money, no relevant skills | Yard 1 + salvage 2 + headworks 1 + fit 1 + rig 1 | Combined rescue at 6, bridge lost. |
| Private, no tags, no skills, full purse | Demonstrate 1 + yard 1 + buy 0 + headworks 1 + fit 1 + rig 1 | Combined rescue at 5. |
| Private, no tags, no skills, empty purse | Demonstrate 1 + yard 1 + salvage 2 + headworks 1 | At 5, use a basic lever. Fitting the clamp instead causes expiry at 6. |
| Any call, stay at the tally house | Rest six times | Automatic shutter at 6, even if the headworks were never visited. |

## Planning check · 2026-12-28

Enumerated eight opening histories × seven legal starting rank allocations × four purse balances
(0–3 scrip). Assume the shortest route, no rest, no new training and the fastest available clamp.
Both basic levers remain reachable in all 224 combinations. The combined rescue fits in 220.
This measures available routes, not the probability that a player discovers or chooses one.

The four exceptions combine either track resolution, a private call, no tags, all ranks at one
and zero or one scrip. These runs need seven marks. At five, the player can still pull either
basic lever. The bench must warn that fitting the clamp now would spend the last mark.

The six-mark deadline is generous for informed players. In playtests, check whether losing
the ore bridge makes the combined rescue a difficult choice before shortening the deadline.

## Release checks

1. Build Development Editor and Game. Run [the test script](../../Scripts/TestGame.ps1)
   at 1536 × 864 and 1024 × 768. Preserve separate reports and screenshots.
   Extend the script to check test names as stages land. A count of four cannot prove new coverage.
2. Keep the original three-figure assertion scoped to the baseline. Verify an empty room,
   one speaker and a variable roster before introducing companions.
3. Smoke-test a cooked Windows build from a clean profile. Confirm the new maps, material,
   localized text, definitions and save migration are available without the editor.
4. Ask a new player to finish without killing anything and another to spend the last scrip.
   Record the first unclear interaction, whether they predicted the tide cost, and their explanation
   of the ending. Retest any confusion before adding more content.
5. Update [the index and change log](../README.md#every-iteration), check links and line counts,
   and run the [Git hygiene check](../Hygiene.md). Never automate cleanup confirmation.
