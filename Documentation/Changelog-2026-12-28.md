# Initial setup and research · 2026-12-28

[Documentation](README.md) · [Recent changes](Changelog.md)

## 2026-12-28 · Visual and audio research

- Reviewed 28 gallery entries, grouped 18 distinct views into nine comparisons and indexed
  interviews, production slides, period press and sound references in the ignored library.
- Added [atmosphere notes](Planning/Atmosphere.md) and compared the 4:3 Shaft Nine render with
  the proposed first investigation. Rail placement and chest identification need a mockup.
- Verified gallery loading, navigation, document links, file lengths and Git exclusions.
  Reviewed gameplay, implementation and setup. No runtime, art, build or hook changes.

## 2026-12-28 · Campaign planning

- Indexed the two requested references locally and checked the Git exclusion.
- Added [research notes](Planning/Research.md), an [original story draft](Planning/Story.md)
  and a [staged implementation plan](Planning/Roadmap.md) with [acceptance cases](Planning/Verification.md).
- Reviewed the current game, setup and technical notes. No gameplay, build or hook changes.
- Checked links, page lengths and proposed route costs. Runtime tests await implementation.

## 2026-12-28 · Main branch protection

- Added [CODEOWNERS](../.github/CODEOWNERS) for all paths, including the ownership file itself.
- Configured [owner review](Decisions.md#006--owner-approval-on-main) for changes to `main`.
  GitHub accepted the owner's individual account as the sole bypass.
- Reviewed the project scope. Gameplay, design and runtime code are unchanged.

## 0.1.0 · 2026-12-28 · Shaft Nine

### Playable slice

- Added a native Unreal 4.27.2 game with an orthographic cave, animated miner and two crawlers.
- Added click routes, WASD, rivet fire, pursuit, pillar cover, a marked exit, defeat and restart.
- Replaced the initial Entry level with a dedicated map after a render revealed an obstructing brush.

### Development

- Added game and editor targets and a Visual Studio 2019 solution generator.
- Created the ignored local reference directory and indexed project documentation.
- Installed a local pre-commit hook with package reachability checks and a 4 GiB cache budget.
  Cleanup asks for confirmation and quarantines suspected unused packages.

### Verification

- Built Win64 Development Editor and Development Game.
- Checked the generated Visual Studio project for all source files and headers.
- Exercised movement, combat, restart, scene setup, projected clicks and controller input.
  Adjusted the pointer test for Unreal's whole-pixel deprojection.
- Passed eight hygiene tests. An isolated Git repository verified commit rejection,
  cleanup confirmation, staging and successful retry.
- Manual playtesting of difficulty and controls is still open. No standalone package was produced.
