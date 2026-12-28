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
