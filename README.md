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

One level, three screens, each one OrthoWidth (768 cm) wide:

1. **Shelling** — the floor your body was assembled on. A ghost fragment hums ahead.
2. **City Phantasm** — a magenta wall guard patrols the strip; a platform floats above it with the second fragment.
3. **Rooftop** — the last fragment before the glass.

Mechanics:

- **Mood**: the hero flips between `Euphoric` (warm tint) and `Despair` (cold blue tint). Picking a fragment brings the mania back; contact damage drains it. There is no HUD yet — the tint *is* the readout.
- **Coyote time**: 0.12 s after walking off a ledge you can still jump.
- **Wall guard**: contact damage 15, cooldown 0.8 s, patrol 350 cm.
- **Ghost fragments**: +1 ghost each, they bob in place and dissolve on pickup.

## How it is built

No Blueprints — everything lives in C++ (`Source/matoko/`):

- `MatokoHero` — `ACharacter` with a `UPaperFlipbookComponent`, an orthographic side camera (`OrthoWidth = 768`), Enhanced Input (context added in `BeginPlay` *and* `PossessedBy`), coyote time, and the mood tint. Asset defaults (context, actions, flipbooks) are wired through `ConstructorHelpers`, so the class works without a Blueprint child.
- `HealthComponent` — `MaxHealth`, `ApplyDamage`, `OnHealthChanged` / `OnDied` delegates (HUD lands on day 4).
- `GhostFragment` — `USphereComponent` pickup zone + sprite, bobbing via sine in `Tick`.
- `WallGuard` — patrol between spawn and `PatrolDistance`, `bRunPhysicsWithNoController` so movement ticks without an AI controller.
- `MatokoBlock` — 64×64 cm collision slab + sprite; stretched by scale to make floors and platforms.
- `MatokoGameMode` — assembles the whole three-screen level in `BeginPlay` via `SpawnActor` (5 slabs, 3 fragments, 1 guard).

Assets are generated, not hand-placed:

- `Tools/gen_sprites.py` — PIL script that draws the pixel-art sheets (hero, guard, ghost, tile; ENA-ish palette).
- `Content/Python/gen_assets.py` — editor-python script that imports the sheets as pixel-perfect textures (`TC_MASKS`, nearest filter, no mips), cuts them into `SPR_*` sprites (bottom-center pivots, `PixelsPerUnrealUnit = 1`), builds `FB_*` flipbooks, creates `IA_Move` (Axis2D) / `IA_Jump` (Digital) / `IMC_Default` with keyboard **and gamepad** bindings, and saves the `L_Matoko` map.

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

### One pitfall worth remembering

A blank hand-rolled project gets a plain `UInputComponent` for the pawn, so every Enhanced Input `BindAction` silently never attaches and the hero ignores the keyboard. The fix is two lines in `Config/DefaultInput.ini`:

```ini
DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput
DefaultInputComponentClass=/Script/EnhancedInput.EnhancedInputComponent
```

Template projects ship with this file; ours is explicit so the bug cannot come back.

### Known issues

Keyboard control is being debugged (0.1.2): keys reach the controller and the mapping context registers, but `IA_Move` has not been seen triggering live. The animation state log (`[matoko] state: …`) is the readout while hunting.

### Deviations from the practice guide

The day-3 guide assumes Windows 10/11 + Visual Studio 2022. This machine is Arch Linux:

- **Compiler**: clang 20.1.8 (UE AutoSDK Linux toolchain) instead of MSVC/VS 2022.
- **Texture compression**: `TC_MASKS` (lossless) instead of `UserInterface2D`, which is not exposed to editor-python in 5.8 — same pixel-crisp result with nearest filtering and no mipmaps.

## Versions

Format: `MAJOR.MINOR.PATCH` ([SemVer](https://semver.org/)), `0.x.y` while the project is in development.

- **Source of truth** is `ProjectVersion` in `Config/DefaultGame.ini`.
- Every release is tagged `vX.Y.Z` in git and recorded in `CHANGELOG.md`.
- `MINOR` +1: a new mechanic or feature.
- `PATCH` +1: fixes and small changes.
- `MAJOR` +1: a finished, playable build of the game.
