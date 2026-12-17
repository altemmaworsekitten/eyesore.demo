# Changelog

All notable changes to this project will be documented in this file. The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/).

## [0.1.3] - 2026-12-17

### Fixed

- **The scene was 1.78× too small since the first build**: UE interprets `OrthoWidth` as the view *height*, not width. 768 produced a 1365-wide view with a microscopic hero; 432 now yields the intended 768 cm-wide side-scroller frame.
- PlayerStart moved to the middle of screen one — no black void at spawn.

### Added

- Explicit translucent sort priorities (hero 200, blocks 100, backdrop -100) — distance sorting degenerates under an ortho camera.
- The viewport tonemap is now disabled from `MatokoGameMode` via `EngineShowFlags.SetTonemapper(false)`; the palette renders as authored with `-ExecCmds="showflag.Tonemapper 0"` as a manual fallback.

### Known issues

- The night panorama still paints over the play field in settled frames; sorting investigation continues (the friend's copy has the backdrop removed from the level until then).

## [0.1.2] - 2026-12-17

### Fixed

- **Keyboard input is alive.** The real root cause: since UE 5.7 the runtime consumes `InputMappingContext.DefaultKeyMappings`, while the legacy `Mappings` array is deprecated and never migrated on freshly created assets — the hero had 11 mappings on disk and 0 in effect. `gen_assets.py` now writes the new struct (verified by readback).
- `A` walked right: the `Negate` modifier was a transient object that is dropped on uasset save. Modifiers are now instanced inside the IMC (`outer=imc`).
- Space did not jump: the space key FName is `SpaceBar` (no space), not its display name "Space Bar".
- Platforms were unreachable (jump peaked at 143 cm, tops sat at 192/272) and the gap below them wedged the capsule. Jump raised to 900 (236 cm peak); platforms moved to tops 200/312 with 136 cm of walkable clearance beneath.
- The night backdrop rendered in front of the scene: translucent sprites sort by distance to the camera, which sits on -Y — the panorama now lives at +Y, safely behind the play plane.

### Added

- A generated night-city panorama backdrop (`MatokoBackdrop` + `SPR_Background`): gradient sky, lit skyscrapers, a too-big moon, and things that should not be floating there.
- `ART_VERSION` stamp in `gen_sprites.py`: an invisible corner pixel that busts the content-hash DDC cache on every art revision.

### Known issues

- Sprites render over-bright (linear-interpreted) on this engine build; `srgb`/`TC_DEFAULT`/`TEXTUREGROUP_UI` on disk do not govern the render. Cosmetic, hunting continues.

## [0.1.1] - 2026-12-17

### Fixed

- Enhanced Input never attached: a blank hand-rolled project hands the pawn a plain `UInputComponent`, so every `BindAction` was silently skipped and the hero ignored the keyboard. `Config/DefaultInput.ini` now pins `DefaultPlayerInputClass` / `DefaultInputComponentClass` to the Enhanced classes (template projects ship this file; ours is explicit).

### Added

- Full WASD: `W` and `↑` also jump; holding `S` or `↓` mid-air triples the gravity scale (fast fall).
- Animation state machine now logs each state change (`[matoko] state: …`), and gravity switches log their scale.

### Known issues

- Live keyboard control is not confirmed yet: raw keys reach the controller and the context registers (`HasMappingContext = 1`), but `IA_Move` has not been observed triggering in a windowed session. The hunt continues in 0.1.2.

## [0.1.0] - 2026-12-17

### Added

- C++ project skeleton: `matoko.uproject`, `Source/matoko` module (Paper2D + EnhancedInput), Linux editor target.
- `MatokoHero`: `ACharacter` with `UPaperFlipbookComponent`, orthographic side camera (`OrthoWidth = 768`, PPU 1), plane-constrained movement, sprite mirroring, Idle/Run/Jump/Fall/Death animation states picked in `Tick`.
- Enhanced Input: `IA_Move` (Axis2D) and `IA_Jump` (Digital) wired through `IMC_Default`; context added in both `BeginPlay` and `PossessedBy`; bindings through `BindAction` (`Triggered` for move, `Started`/`Completed` for jump). Gamepad: left stick with a 0.2 radial dead zone, face button bottom for jump.
- Coyote time (0.12 s): jump stays legal shortly after leaving a ledge.
- ENA-style mood: `EMatokoMood` (`Euphoric`/`Despair`) tints the hero sprite; fragments restore the mania, damage and death drain it.
- `HealthComponent` with `OnHealthChanged`/`OnDied` delegates (a HUD arrives on day 4).
- `GhostFragment` pickups: bobbing sprite + sphere overlap, `+1` ghost, destroyed on pickup.
- `WallGuard` enemy: X-axis patrol (no AI controller, `bRunPhysicsWithNoController`), contact damage 15 with a 0.8 s cooldown.
- `MatokoBlock`: 64×64 cm collision slab with a sprite, stretched into floors and platforms.
- `MatokoGameMode`: assembles a three-screen level (Shelling / City Phantasm / Rooftop) in `BeginPlay` via `SpawnActor` — 5 slabs, 2 platforms, 3 fragments, 1 patrolling guard.
- Generated assets: pixel-art sheets via `Tools/gen_sprites.py`; textures, `SPR_*` sprites, `FB_*` flipbooks, input assets and the `L_Matoko` map via `Content/Python/gen_assets.py` (editor python).
