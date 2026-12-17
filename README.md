# eyesore

A Katana Zero-style 2D action prototype in Unreal Engine 5.8 + C++ (Paper2D).
**Матоко** — a deranged android with a katana — is running out of the simulation.
Keep moving, keep the rhythm.

Unreal Engine 5.8.2 · C++ · Linux

## What is in the game

One linear level, four segments, each with its own rules:

| Segment | What it is |
| --- | --- |
| **Run** | Side-scrolling katana action: enemies die to one cut, the level is never still |
| **Race** | Pseudo-3D arcade race seen from behind (Paper2D sprites scaled by depth) |
| **Dance** | DDR-style battle: arrows scroll to a target, hit them on the beat; three dance looks |
| **Boss** | The thing at the end of the simulation |

Plus a title menu, two static cut-scenes (frame + text) and a Blade Runner-ish
project icon.

## Controls

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Move | `A` / `D`, `←` / `→` | Left stick (dead zone 0.2) |
| Jump | `W`, `↑`, `Space` | Face button bottom (`A` on Xbox) |
| Katana | `J` | Face button right (`B` on Xbox) |
| Fast fall | hold `S` / `↓` in the air | stick down |

## Licensing

- Code: MIT (`LICENSE`), copyright 2026 altemmaworsekitten
- Art and assets: CC BY 4.0 (`LICENSE-ART.md`)
- Music: none shipped yet — free-licensed tracks only, see `CREDITS.md`
- Engine: Unreal Engine, governed by the Epic Games EULA

## Layout

```
Config/            DefaultEngine / DefaultGame / DefaultInput
Content/
  Art/Textures/    source PNG sheets (generated)
  Art/Sprites/     PaperSprites, grouped by Hero/Guard/Pickups/Environment
  Animations/      PaperFlipbooks
  Input/           IA_*, IMC_Default
  Maps/            L_Eyesore
Source/eyesore/
  Core/            module, game mode, player controller
  Actors/          hero, enemies, pickups, blocks, backdrop
  Components/      HealthComponent
Tools/             gen_sprites.py, gen_assets.py, build_level.py
legacy/v0.1.3/     frozen pre-rename content, for reference only
```

Levels are authored in the editor from actor bricks (platform, enemy, pickup,
segment trigger, checkpoint); nothing spawns them at runtime.

## Build

```sh
/opt/unreal-engine/Engine/Build/BatchFiles/Linux/Build.sh eyesoreEditor \
  Linux Development -project="$PWD/eyesore.uproject"
```

## Regenerate the assets

```sh
python3 Tools/gen_sprites.py          # draws Content/Art/Textures/*.png
/opt/unreal-engine/Engine/Binaries/Linux/UnrealEditor-Cmd "$PWD/eyesore.uproject" \
  -run=pythonscript -script="$PWD/Tools/gen_assets.py" \
  -stdout -unattended -nopause -nosplash
```
