# EYESORE

A short cyberpunk action demo built in Unreal Engine 5.8.2.

[Download the demo](https://github.com/altemmaworsekitten/eyesore.demo/releases)

**Controls:** A/D — move · Space — jump · J — strike · Shift/K — dash · N — network sync · Esc — menu.

## Питч

**Питч (30 сек):** «EYESORE — киберпанк-экшен в метро на Unreal Engine 5.8 (C++,
Paper2D): три волны врагов, катана и рывок. Уникальность: у врага State-машина
(Idle / Chase / Attack / Dead), снаряды переиспользуются через пул на 32 штуки, а
здоровье и позиция реплицируются на клиентов. Статус: Linux Shipping-билд 0.4.0.»

**Core loop:** «двигайся → бей (J) → уклоняйся рывком (Shift/K) → переживи волну →
дойди до финальной сцены».

**USP:** State-машина врага, Object Pool снарядов и сетевая репликация
(`ReplicatedUsing` + `DOREPLIFETIME`).

## Multiplayer / replication

`AEyesoreGameState` replicates hero health and position (`ReplicatedUsing` + `DOREPLIFETIME`);
the HUD is driven by `OnRep_HeroHealth`. The replicated `AEyesoreHeroAvatar` shows
`bReplicates` + `SetReplicateMovement`, and `N` sends a `Server, Reliable` RPC
(`ServerHeroAction`) that the server validates with `HasAuthority()`.

Run a listen server and two clients:

```bash
UnrealEditor eyesore.uproject /Game/Maps/MetroLevel?listen -game -log -port=7777
UnrealEditor eyesore.uproject -game -log 127.0.0.1:7777
```

The game logic lives in `AMetroDemoController`, which does not tick on a **dedicated**
server (no local player), so the demo is listen-server only. See `STATUS.md`.

## Requirements

- Unreal Engine **5.8.2**, built from source (the engine is not bundled).
- Git LFS: `.uasset`, `.umap` and textures are tracked through LFS
  (`.gitattributes`); after cloning run `git lfs install` and `git lfs pull`.

## Builds

Linux Shipping is built from this machine. **Windows is not available here**: this
engine distribution reports `The Win64 platform is not supported from this engine
distribution`, so a Windows build must be produced on a Windows host
(`Build.sh eyesore Win64 Shipping -Project=...` there).

Code: MIT. Art and audio: [CraftPix license](https://craftpix.net/file-licenses/) — [credits](CREDITS.md).
