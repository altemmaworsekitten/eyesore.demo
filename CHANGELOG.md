# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added

- Race segment: pseudo-3D road, player car, traffic, steering, collision
  slowdown (`SEyesoreRace`).
- Dance segment: four lanes, random beat map, three looks (`SEyesoreDance`).
- Boss: 300 HP, three phases, health bar (`AEyesoreBoss`, `SEyesoreBossBar`).
- Katana: `IA_Slash` (J / right face button), 100 damage per cut.
- Title menu (Slate): START, QUIT, controls line.
- Two story slides: intro after START, boss on entering the Boss segment.
- Project icon in a Blade Runner style (`Content/Branding`, removed with
  the rest of the generated art).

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
