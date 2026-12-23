# eyesore — status

Updated 2026-12-18.

The current playable demo consists of two maps: MetroMenu and MetroLevel.
The station, scripted sequences, controls and combat are implemented in
`Source/eyesore/Core/MetroDemo.*`, using the imported CraftPix and generated
sprite sheets in `Content/Metro`.

- Animated metro menu, display and sound settings, music and train arrival.
- Three enemy waves with melee fighters, shooters and skaters.
- Katana strikes, jump, dash, death and automatic restart.
- A guard blocks the staircase during combat and flees after the last wave.
- The final sequence takes Matoko up the stairs and returns to the menu.

See `README.md` for build, launch and asset import commands, and
`CREDITS.md` for the asset licenses.

## 0.4.0 additions (2026-12-23)

- Enemy state machine (`Idle/Chase/Attack/Dead`) with enter/exit and hysteresis.
- 32-slot projectile pool; `POOL n / 32` in the HUD; shot skipped when full.
- Health Observer: HUD subscribes/unsubscribes on `AEyesoreGameState`.
- Replication: `AEyesoreGameState` (health, position, wave) + `AEyesoreHeroAvatar`
  (`SetReplicateMovement`) + `ServerHeroAction` RPC (`N`, `HasAuthority()`).
- Verified: listen server + two clients — clients log `OnRep_HeroPosition`,
  `OnRep_HeroHealth`; the server logs `ServerHeroAction from client pos …`.

## Known limits

- Listen server only (dedicated server has no local `PlayerController` tick).
- Enemies are plain structs and are not replicated.
- Windows target unsupported by this engine distribution.
