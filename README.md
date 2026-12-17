# eyesore

A Katana Zero-style 2D action prototype in Unreal Engine 5.8 + C++ (Paper2D).
**Матоко** — a deranged android with a katana — is running out of the simulation.
Keep moving, keep the rhythm.

Unreal Engine 5.8.2 · C++ · Linux

## What is in the game

One linear level with two segments:

| Segment | What it is |
| --- | --- |
| **Run** | Side-scrolling katana action: enemies die to one cut, the level is never still |
| **Boss** | The thing at the end of the simulation |

Plus a title menu, two static cut-scenes (frame + text) and a Blade Runner-ish
project icon. The race and dance segments exist in code but are out of scope:
no assets, no triggers on the level.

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
  Art/             sprites and textures, sliced from the model sheets
  Animations/      PaperFlipbooks over those sprites
  Input/           IA_*, IMC_Default
  Maps/            L_Eyesore
Source/eyesore/
  Core/            module, game mode, player controller
  Actors/          hero, phantoms, shards, blocks, backdrop, boss, triggers
  Components/      HealthComponent
  UI/              Slate menu, cut-scenes, race, dance, boss bar
Tools/             prep_art.py, import_art.py, build_level.py
legacy/v0.1.3/     frozen pre-rename content, for reference only
```

Levels are authored in the editor from actor bricks (platform, enemy, pickup,
segment trigger, checkpoint); nothing spawns them at runtime. `Tools/build_level.py`
lays the current `L_Eyesore` out from code and saves it; after that the level is
plain data and can be edited by hand.

## Build

```sh
/opt/unreal-engine/Engine/Build/BatchFiles/Linux/Build.sh eyesoreEditor \
  Linux Development -project="$PWD/eyesore.uproject"
```

## Art pipeline

The art comes from image-model sheets, not from code:

```sh
python3 Tools/prep_art.py     # slice the sheets in /tmp into /tmp/art
```

Then import the slices into the project (textures, PaperSprites, flipbooks):

```sh
/opt/unreal-engine/Engine/Binaries/Linux/UnrealEditor-Cmd "$PWD/eyesore.uproject" \
  -run=pythonscript -script="$PWD/Tools/import_art.py" \
  -stdout -unattended -nopause -nosplash
```

`Tools/gen_sprites.py`, `Tools/gen_assets.py` and `Tools/build_level.py`
generated the first art pass. The art is now authored by hand, so **do not
run them**: they recreate the old sprites and overwrite the level. They are
kept as reference for the layout and the asset naming.
