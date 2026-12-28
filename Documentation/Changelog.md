# Change log

[Documentation](README.md) · [Decision history](Decisions.md)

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
