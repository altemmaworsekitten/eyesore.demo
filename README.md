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
| Dance arrows | `←` `↓` `↑` `→` | D-pad |

## Licensing

- Code: MIT (`LICENSE`), copyright 2026 altemmaworsekitten
- Art and assets: CC BY 4.0 (`LICENSE-ART.md`)
- Music: none shipped yet — free-licensed tracks only, see `CREDITS.md`
- Engine: Unreal Engine, governed by the Epic Games EULA

## Layout

```
Config/            DefaultEngine / DefaultGame / DefaultInput
Content/
  Art/             sprites and textures - authored by hand, empty for now
  Animations/      PaperFlipbooks - authored by hand
  Input/           IA_*, IMC_Default
  Maps/            L_Eyesore
Source/eyesore/
  Core/            module, game mode, player controller
  Actors/          hero, phantoms, shards, blocks, backdrop, boss, triggers
  Components/      HealthComponent
  UI/              Slate menu, cut-scenes, race, dance, boss bar
Tools/             asset generators, kept as code
legacy/v0.1.3/     frozen pre-rename content, for reference only
```

Levels are authored in the editor from actor bricks (platform, enemy, pickup,
segment trigger, checkpoint); nothing spawns them at runtime.

## Build

```sh
/opt/unreal-engine/Engine/Build/BatchFiles/Linux/Build.sh eyesoreEditor \
  Linux Development -project="$PWD/eyesore.uproject"
```

## Asset generators

`Tools/gen_sprites.py`, `Tools/gen_assets.py` and `Tools/build_level.py`
generated the first art pass. The art is now authored by hand, so **do not
run them**: they recreate the old sprites and overwrite the level. They are
kept as reference for the layout and the asset naming.
