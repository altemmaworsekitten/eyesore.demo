# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [0.4.0] - 2026-12-23

### Added

- Day 8 patterns: enemy state machine `Idle/Chase/Attack/Dead` with symmetric
  `enter/exit` and 0.12 s hysteresis; fixed 32-slot projectile pool with
  `ActiveProjectiles` counter shown in the HUD (`POOL n / 32`) and a skipped
  shot when the pool is full; health Observer — `AMetroDemoHUD` subscribes to
  `AEyesoreGameState::OnHealthChanged` in `BeginPlay` and unsubscribes in `EndPlay`.
- Day 9 replication: `AEyesoreGameState` (`HeroHealth` / `HeroPosition` /
  `Wave` with `DOREPLIFETIME` and `OnRep` handlers), replicated
  `AEyesoreHeroAvatar` (`bReplicates`, `SetReplicateMovement`), and a
  `Server, Reliable` RPC `ServerHeroAction` with `HasAuthority()` check,
  bound to `N`.
- HUD draws the hero from the replicated `HeroPosition` and HP from the
  Observer cache; damage flash on health change.

### Notes

- The demo is listen-server only: `PlayerController` (where the game logic
  lives) does not tick on a dedicated server.
- Windows builds are not possible from this engine distribution.

## [0.2.0] - 2026-12-18

### Added

- Boss: 300 HP, three phases, health bar (`AEyesoreBoss`, `SEyesoreBossBar`).
- Katana: `IA_Slash` (J / right face button), 100 damage per cut.
- Title menu (Slate): START, QUIT, controls line.
- Two story slides: intro after START, boss on entering the Boss segment.
- Project icon in a Blade Runner style (`Content/Branding`, removed with
  the rest of the generated art).

### Removed

- The race and dance segments are out of scope: no assets and no triggers.
  Their code stays in the tree for reference.

### Changed

- The level is authored in the editor: `L_Eyesore` holds the slabs,
  platforms, shards, phantom, triggers and checkpoints; the game mode no
  longer spawns anything.
- Project renamed `matoko` → `eyesore` (folder, module, classes, assets).
- Art dropped from the repository; it is authored by hand from now on.
- Licensing: code MIT, art CC BY 4.0, hub CC0.

## [0.1.3] - 2026-12-16

First playable build: side-scrolling run, phantoms, shards, HUD-less mood
system, segment triggers and checkpoints.

## [0.1.0] - 2026-12-16

Prototype: movement, camera, katana swing, one phantom.

### Changed

- Renamed the project from `matoko` to `eyesore`: folder, `.uproject`,
  module, classes, asset names, log tags. The old content lives in
  `legacy/v0.1.3/`.
- Repositioned the game: Katana Zero-style action. Матоко is a deranged
  android with a katana running out of the simulation; the level is one
  linear run with four segments (katana run, pseudo-3D race, DDR dance
  battle, boss), a title menu and two static cut-scenes.
- Kept from the previous prototype: the C++/Paper2D skeleton (hero, health,
  flipbook animation state, input mapping, typed `Content/` layout).

## [0.1.3 and earlier] - matoko

See `legacy/v0.1.3/CHANGELOG.md`.
