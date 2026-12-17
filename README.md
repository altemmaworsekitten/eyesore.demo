# matoko

A Paper2D dream prototype: the opening of *Ghost in the Shell* retold as an ENA-style bad dream. Built with Unreal Engine 5 + C++ for day 3 of the game dev practice.

**Version: 0.1.0** · Unreal Engine 5.8.2 · C++ · Linux

> The floor you were assembled on. The city that hums. The rooftop before the glass.

## Controls

Full WASD — every key does something:

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Walk left / right | `A` / `D` or `←` / `→` | Left stick (radial dead zone **0.2**) |
| Jump | `W`, `↑` or `Space` | Face button bottom (`A` on Xbox) |
| Fast fall | hold `S` or `↓` mid-air | pull the stick down |

## The dream

One level, three screens, each one OrthoWidth (768 cm) wide, over a generated night-city panorama (lit skyscrapers, a too-big moon, things that should not be floating there):


1. **Shelling** — the floor your body was assembled on. A ghost fragment hums ahead.
2. **City Phantasm** — a magenta wall guard patrols the strip; a platform floats above it with the second fragment.
3. **Rooftop** — the last fragment before the glass.

Mechanics:

- **Mood**: the hero flips between `Euphoric` (warm tint) and `Despair` (cold blue tint). Picking a fragment brings the mania back; contact damage drains it. There is no HUD yet — the tint *is* the readout.
- **Coyote time**: 0.12 s after walking off a ledge you can still jump.
- **Wall guard**: contact damage 15, cooldown 0.8 s, patrol 350 cm.
- **Ghost fragments**: +1 ghost each, they bob in place and dissolve on pickup.

## How it is built

No Blueprints — everything lives in C++ (`Source/matoko/{Core,Actors,Components}`):

- `MatokoHero` — `ACharacter` with a `UPaperFlipbookComponent`, an orthographic side camera (`OrthoWidth = 768`), Enhanced Input (context added in `BeginPlay` *and* `PossessedBy`), coyote time, and the mood tint. Asset defaults (context, actions, flipbooks) are wired through `ConstructorHelpers`, so the class works without a Blueprint child.
- `HealthComponent` — `MaxHealth`, `ApplyDamage`, `OnHealthChanged` / `OnDied` delegates (HUD lands on day 4).
- `GhostFragment` — `USphereComponent` pickup zone + sprite, bobbing via sine in `Tick`.
- `WallGuard` — patrol between spawn and `PatrolDistance`, `bRunPhysicsWithNoController` so movement ticks without an AI controller.
- `MatokoBlock` — 64×64 cm collision slab + sprite; stretched by scale to make floors and platforms.
- `MatokoBackdrop` — a passive panorama sprite parked behind the play plane (+Y); translucent sprites sort by distance to the camera, which sits on -Y.
- `MatokoGameMode` — assembles the whole three-screen level in `BeginPlay` via `SpawnActor` (5 slabs, 3 fragments, 1 guard, 1 backdrop).

Assets are generated, not hand-placed:

- `Tools/gen_sprites.py` — PIL script that draws the pixel-art sheets (hero, guard, ghost, tile; ENA-ish palette).
- `Tools/gen_assets.py` — editor-python script that imports the sheets from `Content/Art/Textures` into `Content/Art/Textures`, cuts them into `SPR_*` sprites under `Content/Art/Sprites/<folder>` (bottom-center pivots), builds `FB_*` flipbooks in `Content/Animations/Flipbooks`, creates `IA_Move` (Axis2D) / `IA_Jump` / `IA_FastFall` (Digital) / `IMC_Default` with keyboard **and gamepad** bindings, and saves the `L_Matoko` map.

### Key numbers

| Setting | Value |
| --- | --- |
| OrthoWidth | 768 cm |
| Pixels per unit (PPU) | 1 |
| Hero sprite frame | 32×48 px, capsule 22×48 |
| Max walk speed / jump | 420 / 700 |
| Coyote time | 0.12 s |
| Gravity scale (base / fast fall) | 1.75 / 3.0 |
| Gamepad stick dead zone | 0.2 |

## Running

Requires an Unreal Engine 5.8 editor build (this project was built against the native Linux editor at `/opt/unreal-engine`).

```sh
# build the editor target
Engine/Build/BatchFiles/Linux/Build.sh matokoEditor Linux Development \
  -project="$PWD/matoko.uproject"

# play
Engine/Binaries/Linux/UnrealEditor "$PWD/matoko.uproject" -game -windowed
```

### Pitfalls worth remembering

Two silent killers in a hand-rolled project; both cost us an evening:

1. A blank project hands the pawn a plain `UInputComponent`, so every Enhanced Input `BindAction` never attaches. Two lines in `Config/DefaultInput.ini` pin the Enhanced classes:

   ```ini
   DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput
   DefaultInputComponentClass=/Script/EnhancedInput.EnhancedInputComponent
   ```

2. Since UE 5.7 the runtime reads `IMC_Default.DefaultKeyMappings`, not the deprecated `Mappings` array. Editor-python must write the new struct, and every modifier must be instanced inside the IMC asset — a transient modifier is silently dropped on save. Key FNames are not display names either: the space key is `SpaceBar`.

### Known issues

Sprites render over-bright on this engine build (a texture color-space quirk); everything else — controls, level, layering, pickups — works.

### Deviations from the practice guide

The day-3 guide assumes Windows 10/11 + Visual Studio 2022. This machine is Arch Linux:

- **Compiler**: clang 20.1.8 (UE AutoSDK Linux toolchain) instead of MSVC/VS 2022.
- **Texture compression**: `TC_DEFAULT` + `TEXTUREGROUP_UI` + nearest filtering, with `srgb` forced in `gen_assets.py` — `UserInterface2D` is not exposed to editor-python in 5.8.

## Versions

Format: `MAJOR.MINOR.PATCH` ([SemVer](https://semver.org/)), `0.x.y` while the project is in development.

- **Source of truth** is `ProjectVersion` in `Config/DefaultGame.ini`.
- Every release is tagged `vX.Y.Z` in git and recorded in `CHANGELOG.md`.
- `MINOR` +1: a new mechanic or feature.
- `PATCH` +1: fixes and small changes.
- `MAJOR` +1: a finished, playable build of the game.
