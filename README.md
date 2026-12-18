# eyesore

Short cyberpunk action demo in Unreal Engine 5.8 and native C++.

- `MetroMenu` — animated station and train, Play, Settings and Exit.
- `MetroLevel` — arrival, animated door, Matoko enters the platform, three enemy waves, and an exit up the stairs.
- Defeat the nine enemies to finish. Falling in combat restarts the level.

## Controls

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Move | A/D, arrows | Left stick |
| Jump | Space, W | Bottom face button |
| Strike | J | Right face button |
| Dash | Shift / K | Left shoulder |
| Menu | Escape | — |

The settings control display mode, entrance fade, music and master volume.

## Build and run

```sh
/opt/unreal-engine/Engine/Build/BatchFiles/Linux/Build.sh eyesoreEditor \
  Linux Development -project="$PWD/eyesore.uproject"

/opt/unreal-engine/Engine/Binaries/Linux/UnrealEditor "$PWD/eyesore.uproject" -game
```

The metro scenes use the shared native controller and HUD in
`Source/eyesore/Core/MetroDemo.*`. Their textures are imported under
`Content/Metro`. To regenerate the font atlas and reimport the downloaded
assets:

```sh
python3 Tools/prepare_metro_ui.py
python3 Tools/prepare_metro_animations.py
/opt/unreal-engine/Engine/Binaries/Linux/UnrealEditor-Cmd "$PWD/eyesore.uproject" \
  -run=pythonscript -script="$PWD/Tools/import_metro.py" -stdout -nullrhi -unattended -nopause -nosplash
```

CraftPix assets are covered by the [CraftPix file licenses](https://craftpix.net/file-licenses/).
See [CREDITS.md](CREDITS.md) for attribution and tracks.
