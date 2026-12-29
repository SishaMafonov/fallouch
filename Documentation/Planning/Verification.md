# Acceptance and playtest plan

[Plan](README.md) · [Roadmap](Roadmap.md) · [Rules and tuning](Rules.md)

The [verification script](../Setup.md#verification) exercises the real-time baseline and the chapter.
These are expected observations for local 0.7.0. See the [change log](../Changelog.md) for results.

## Chapter checks

| Stage | Scenario | Required observation |
| --- | --- | --- |
| 0 | Run the original room at both sizes | Check Combat, Movement, Restart and Stage in the real-time baseline. |
| 1 | Save and reload a rail inspection | Same signal, position, health and journal. No second reward or hostility change. |
| 1 | Load a corrupt or unsupported slot | Explain the error. Leave the live game and last good slot intact. |
| 2 | Cross both track outcomes, both channels and evidence yes/no | Eight distinct histories reach the exit. Verify reply and tags after reloading each. |
| 2 | Interact early, cancel a free walk, click through the radio | Show the missing step. No accidental movement, shot or choice. |
| 2 | Divert zero-kill and after one defeat | Survivors leave pursuit. Closed gate and journal agree after returning. |
| 2 | Repeat a signal, switch, chest, call or handoff | No duplicate facts, rewards or transitions. |
| 3 | Migrate a schema 1 fight and tally-house checkpoint | Keep wounds, evidence, defeated enemies and call. Begin an old fight on a full miner turn. |
| 3 | Load a schema 2 save | Start balanced. Keep ammunition, AP, call and unspent objective credits. |
| 3 | Edit each preset | Spend exactly three points. No rank above two. No rail or combat input while the card is open. |
| 3 | Compare two upgrades, cancel, then confirm one | Only confirmation spends two credits. Loading preserves the benefit. |
| 3 | Train after the chest or radio | A return visit can yield one dressing. The call stays unchanged. |
| 3 | Call Nell with testimony or tags | Promise quiet help without evacuation. Persuasion 3 also gives a confession. |
| 3 | Open inventory, save and apply a dressing | Opening costs 2 AP. Reloading the save keeps it open. Treatment costs 2 more and removes one dressing. |
| 3 | Spend first aid, snare and ammunition | Each skill stays spent through a save. Reload only available rivets and keep melee available at zero. |
| 4 | Start combat in different places and end it | Center the grid on the miner at each engagement. Restore free movement when combat ends. |
| 4 | Load a fight saved before hex movement | Anchor the grid at the miner. Place living crawlers on distinct legal hexes. |
| 4 | Route around pillars, room edges and living combatants | Both sides follow the shortest legal path. Each adjacent step costs 1 AP. Solid cover blocks shots. |
| 4 | Hover over a reachable hex, then click | The gold path ends on the chosen hex in the mint range. The AP charge matches the step count. |
| 4 | Hover over a violet hex, then toggle M | Highlight only valid targets for the selected weapon. Show each target’s own hit chance from that hex. |
| 4 | Compare two destinations, then move to one | Hover preserves AP, ammunition and the next roll. After moving, each attack chance matches its preview. No automatic attack. |
| 4 | Hold Shift over a hex obscured by a fixture or crawler, then click | Preview and target the floor without interacting or attacking. Occupied cells remain blocked. |
| 4 | Use a fixture after a three-step approach | Charge 5 AP once. At 4 AP only a discounted switch pull succeeds. |
| 4 | Wait at zero AP and hold Space | No extra shot or automatic turn change. End the turn explicitly and compare enemy actions at different frame rates. |
| 4 | Save during a paid walk, enemy action or diversion | Keep the prior slot intact. Accept a save on the next player decision. |
| 4 | Reload a decision with an active guard or snare | Retain remaining AP, round, effects and safe retry. Repeating the same shot gives the same roll. |

[Turn tests](../../Source/Fallouch/Tests/TacticsTests.cpp) cover actions, supplies and routing.
[Save tests](../../Source/Fallouch/Tests/ChapterSaveTests.cpp) cover migration, invalid data,
the next decision and eight complete opening histories.

## Future campaign checks

| Stage | Scenario | Required observation |
| --- | --- | --- |
| 3 | Buy, cancel or reject an overweight load | Item and currency totals balance. Failed actions leave both inventories intact. |
| 3 | Attempt each task with a minimum-rank build | An explicit fallback exists for every required step. |
| 5 | Revisit each area in different orders | No new stock, repeated rewards, restored enemies or clock reset unless explicitly scheduled. |
| 5 | Leave the yard unvisited | Both basic levers remain available. No missing scene or reference. |
| 6 | Commit at mark five, wait to mark six, reload after resolution | Exactly one outcome. No second lever or different epilogue after load. |

## Worked routes

These are calculations for the proposed [tide clock](Rules.md#tide-clock).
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
4. Ask one player to finish peacefully and another to explain a turn with only two AP left.
   Record the first unclear interaction. Once barter and the tide clock exist, test the last scrip
   and ask players to predict the time cost before committing.
5. Update [the index and change log](../README.md#every-iteration), check links and line counts,
   and run the [Git hygiene check](../Hygiene.md). Never automate cleanup confirmation.
