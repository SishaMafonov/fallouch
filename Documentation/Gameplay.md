# Playing The Empty Shift

[Documentation](README.md) · [How to launch](Setup.md) · [Turn rules and costs](Tactics.md)

Choose a [background](Character.md) with **1–3** and press **Enter** to begin.
Six knocks come up a rail beside your boots. The board above the pay chest reads **ALL OUT**.
Press **E** to inspect the six signal lights without taking a step. Open **J** to review your findings.

## Exploring and fighting

Stay south of the warning stripe to explore freely. Crossing it, making an attack or pressing **C**
starts combat. **You go first.** Spend up to six action points (AP), then press **Enter**.
Each surviving crawler takes its own turn. You can take as long as you like to decide.

| Input | Action |
| --- | --- |
| Hover | Preview a path, action cost or chance to hit |
| Left-click the floor | In combat, move to the center of the selected hex for 1 AP per step |
| Shift + left-click | In combat, select the floor under a fixture or crawler |
| Left-click a fixture | Walk into reach and use it. Locked fixtures explain what is missing |
| E | Use the highlighted fixture or one within reach |
| WASD | Walk freely in exploration |
| Q / W, A / D, Z / X | In combat, step upper left / right, left / right, lower left / right. S also steps lower left |
| C / Enter | Start combat / end your turn |
| M | Switch between the rivet gun and a melee strike |
| Left-click a crawler / tap Space | Attack a specific target / the closest visible crawler |
| I, then 1 or 2 | Open inventory, then use a dressing or reload |
| K, then 1 or 2 | Browse skills, then use First Aid or Snare |
| R / B | Reload directly / brace against a bite |
| Right-click or Backspace | Close a panel or stop a free walk. Paid moves are committed |
| J | Open or close the journal |
| P | Check your ranks or spend two credits on a [training upgrade](Character.md#training) |
| 1 or 2, then Enter at the radio | Select and confirm a channel |
| F5 / F9 / F8 | Save / load the manual slot / load the automatic checkpoint |
| R after defeat | Retry at the safe point for this run |
| N | New shift from the ending, or from the journal outside combat and diversion |

The mint outline shows movement range. **Violet hexes with a diamond** let you move and
still attack a living crawler with your selected weapon. Switch with **M** to compare.
Hover a violet hex for the gold route, AP cost and **hit chance above each attackable crawler**.
Hold Shift while hovering if a fixture or crawler covers the floor. Click to move, then
choose your target separately.
The [grid guide](Tactics.md#reading-the-grid) explains obstacles and how to leave AP for an attack.

Click inside the game for keyboard focus. Escape stops Play in Editor.
The action bar and panels also accept mouse clicks. If the editor takes a function key,
use the three buttons inside the journal.

## Crossing the track

You can secure the track before inspecting the rail.

- **Divert.** Pull the lever on the right. Wait for the empty cart to roll away,
  the living crawlers to follow and the barrier to drop. This also works mid-fight.
- **Fight.** Each crawler takes three hits. Use the columns for cover and watch the ammo count.
  [Plan your turn](Tactics.md) before walking up to a crawler.

The pay chest on the lower left holds six dated tags. Fieldcraft 2 also reveals a dressing.
If you opened the chest earlier, return after training to collect the dressing.
Once you understand the signal and the track is secure, use the radio by the rail.
Channel one warns the market and brings dockhands. Channel two reaches Nell privately for workshop help.
Show the tags or reach Persuasion 2 before that private call and she sends dockhands quietly.
Cancel to reconsider. Confirming fixes the first call for this run.
Follow the changed lamps at **IX**. The tally-house reply closes the chapter.

## Saving and returning

Play opens the crew register. Use F8 or F9 here to continue an earlier shift.
Confirm the starting ranks before saving. Close the training card to save during play.
The journal buttons and function keys share the same two files in `Saved/SaveGames/`.
Wait for a paid move, enemy turn or diversion to finish. Finish or cancel a transmission first.

- **Manual** stores the current situation, including remaining AP, supplies and an open inventory.
  Loading cancels pending exploration walks. A 0.2.0 fight resumes at the start of your first turn.
- **Checkpoint** records the first safe moment after inspection, then the tally-house response at IX.
- **Retry** after defeat returns to the last safe point for this run, or the start if none exists.
  A manual combat save carries this point with it. Starting over leaves the manual file intact.

## Original room

The optional `-FallouchBaseline` regression scenario preserves the real-time 0.1.0 encounter.
Defeat both crawlers and walk through IX. R restarts immediately.
