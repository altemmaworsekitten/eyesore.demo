# legacy/v0.1.3

Frozen snapshot of the project's content and generators at **v0.1.3**, kept for
reference before the folder restructure and the 64×96 art pass.

Nothing here is loaded by the engine: Unreal only scans `Content/` at the project
root, so these `.uasset` files are inert. Git history has the same bytes; this
folder exists so the old look stays browsable next to the new one.

| Path | What |
| --- | --- |
| `Art/` | Source PNG sheets (hero, guard, ghost, tile, background) |
| `Content/Sprites/` | `SPR_*` sprite assets and `T_*` textures |
| `Content/Flipbooks/` | `FB_*` flipbooks |
| `Content/Input/` | `IA_Move`, `IA_Jump`, `IA_FastFall`, `IMC_Default` |
| `Content/Maps/` | `L_Matoko` as it was |
| `Scripts/` | `gen_sprites.py`, `gen_assets.py` as they were |

To look at the old art: open the PNGs in `Art/`. To run the old build: check out
tag `v0.1.3` — the snapshot is not wired into any project.
