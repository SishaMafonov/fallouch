# Design decisions

[Documentation](README.md) · [Change log](Changelog.md)

## 2026-12-28 · Initial setup

### 001 · Native C++ on Unreal 4.27.2

The installed engine and Visual Studio 2019 support a native game and editor target.
Keep rules, input, camera, geometry and HUD in source for review and debugging.
The project contains a map and material as binary Unreal assets. It uses no gameplay Blueprints.

### 002 · Fixed orthographic cave

Use an elevated orthographic camera for a stable view of the entire room.
Orient the room in screen-friendly axes for WASD. A dedicated map avoids geometry
in the engine's Entry level that covered the middle of the first render.
Scene generation on Play keeps the map small and means the editor initially looks empty.

### 003 · First playable encounter

Start with two crawlers and two pillars. Give players time to look around before combat.
Offer both mouse and keyboard play. Reaching the doorway after combat gives movement
a purpose even if the player stands still to shoot. Keep restart instantaneous.
The deterministic layout makes tuning repeatable at the cost of replay variety.

### 004 · Local reference library and solution

`References/` is a private working folder. Git ignores the whole directory.
The solution generator creates it on new checkouts. It also regenerates the local
Visual Studio solution and project files because they depend on the machine and toolchain.
Track the generator, Unreal descriptors, source and configuration.

### 005 · Explicit cleanup

Treat unused references as unreachable Unreal packages under Content.
Leave raw reference files alone. A false positive could hide a dynamically loaded asset.
Keep an explicit allowlist, require review and quarantine suspected packages.
An editor build consumed about 1.3 GiB during setup. Start the generated cache budget
at 4 GiB to leave room for development builds. See [cleanup details](Hygiene.md).

### 006 · Owner approval on main

Use the [GitHub ruleset](https://github.com/SishaMafonov/fallouch/rules/30737485)
for `main` and name the owner for every path in [CODEOWNERS](../.github/CODEOWNERS).
Contributors push a separate branch and open a pull request. Only the repository
owner can bypass the rule. Dismissing stale approvals keeps the owner's review
tied to the changes being merged. The local cleanup hook runs independently.

### 007 · Plan the opening before adding systems

Keep the [reference analysis](Planning/Research.md) separate from the playable build.
Use the manual to understand player-facing rules and the guide to identify edge cases.
The [draft](Planning/README.md) proposes testing one persistent choice in Shaft Nine
before adding settlements. Names, outcomes, tactical turns and costs remain open for review.

### 008 · Compare scene readability before changing the art

Use the [atmosphere study](Planning/Atmosphere.md) to review the original mine from its existing camera.
The proposed chapter needs a safe first clue and a distinct pay chest. The current rail and two
similar chests make these the first questions to test. Compare an early mockup with the baseline
in grayscale and with audio muted. Lighting, props and sounds remain proposals until playtested.

## 2026-12-29 · The Empty Shift

### 009 · Keep both outcomes distinct

The chapter is now the default. Keep [003](#003--first-playable-encounter) under
`-FallouchBaseline`. A cleared track and a diverted one both permit the same next action.
Keep the surviving crawlers alive and hidden past the gate. Derive the journal, prompts and
ending from those facts so alternate event orders and reloads do not depend on counters.

### 010 · Preserve a safe retry and a separate player save

Place the automatic checkpoint after the first safe inspection and replace it at IX.
Defer it if the signal is decoded during pursuit or diversion. Pause on the journal and radio.
Save stable facts and restore without a pending walk or channel selection. Combat saves include
the safe retry from that run. Replacing a manual slot remains a deliberate player action.

### 011 · Communicate with the room

Apply [008](#008--compare-scene-readability-before-changing-the-art) with dimmer crystal beds,
a lit six-tube rail and an attendance rack on the near chest. Keep the existing camera.
Let one counter drive the knocks, lights and caption so silence preserves the clue.
Use a separate mesh for moving parts to avoid rebuilding the walls on each signal.
The [review questions](Planning/Atmosphere.md) still need first-time players.

## Combat decisions

See [012–015 · Turns and hex movement](CombatDecisions.md) for action costs, path previews
and comparing attack chances from a destination.

### 016 · 2026-12-29 · Make the miner's training count before IX

Give each [specialty](Character.md) an effect in the opening room. A starter preset gets one
immediate benefit. Spreading points evenly delays that benefit until the first upgrade.
Use the objective ledger as the training budget so repeated actions cannot earn extra credit.
Record Nell's answer when she hears the call. Later training can find a missed dressing,
but changing the radio response requires returning to an earlier save.
