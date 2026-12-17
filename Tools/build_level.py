"""Author the L_Eyesore level from code, once.

The level is data, not runtime spawning: slabs, phantoms, shards, segment
triggers and checkpoints are placed here and can then be moved by hand in
the editor. Run:

  Engine/Binaries/Linux/UnrealEditor-Cmd eyesore.uproject \
    -run=pythonscript -script=<repo>/Tools/build_level.py \
    -stdout -unattended -nopause -nosplash
"""

import unreal

EAL = unreal.EditorAssetLibrary
LL = unreal.EditorLevelLibrary
V = unreal.Vector

MAP_PATH = "/Game/Maps/L_Eyesore"


def uclass(name):
    return unreal.load_class(None, f"/Script/eyesore.{name}")


def clear_level():
    for actor in LL.get_all_level_actors():
        actor.destroy_actor()


def spawn(cls_name, location, rotation=unreal.Rotator(0, 0, 0)):
    cls = uclass(cls_name)
    if cls is None:
        raise RuntimeError(f"class {cls_name} not found")
    return LL.spawn_actor_from_class(cls, location, rotation)


def build():
    if EAL.does_asset_exist(MAP_PATH):
        LL.load_level(MAP_PATH)
    else:
        LL.new_level(MAP_PATH)

    clear_level()

    screen = 768.0
    block = 64.0

    # Ground: one slab per screen, top at Z = 0.
    for i in range(3):
        b = spawn("EyesoreBlock", V(screen * i + screen / 2.0, 0, -block / 2.0))
        b.set_actor_scale3d(V(screen / block, 1, 1))

    # Two floating platforms (tops at 200 and 312 cm).
    for x, z, w in ((1152.0, 168.0, 5.0), (1920.0, 280.0, 3.0)):
        b = spawn("EyesoreBlock", V(x, 0, z))
        b.set_actor_scale3d(V(w, 1, 1))

    # Shards.
    for x, z in ((500.0, 80.0), (1152.0, 260.0), (2100.0, 80.0)):
        spawn("GhostFragment", V(x, 0, z))

    # One patrolling phantom.
    guard = spawn("WallGuard", V(850.0, 0, 100.0))
    guard.set_patrol_distance(350.0)

    # Night panorama behind the play plane.
    spawn("EyesoreBackdrop", V(3.0 * screen / 2.0, 150.0, 48.0))

    # Segment triggers: where the rules change.
    segments = (
        ("EyesoreSegmentTrigger", 100.0, unreal.EyesoreSegment.RUN),
        ("EyesoreSegmentTrigger", 800.0, unreal.EyesoreSegment.RACE),
        ("EyesoreSegmentTrigger", 1600.0, unreal.EyesoreSegment.DANCE),
        ("EyesoreSegmentTrigger", 2200.0, unreal.EyesoreSegment.BOSS),
    )
    for cls_name, x, seg in segments:
        t = spawn(cls_name, V(x, 0, 150.0))
        t.set_editor_property("segment", seg)
        t.set_editor_property("width", 96.0)
        t.set_editor_property("height", 300.0)

    # The thing at the end, past the boss trigger.
    spawn("EyesoreBoss", V(2350.0, 0, 100.0))

    # One checkpoint mid-run.
    cp = spawn("EyesoreCheckpoint", V(800.0, 0, 150.0))
    cp.set_editor_property("width", 96.0)
    cp.set_editor_property("height", 300.0)

    # Spawn point: left edge of the first screen.
    LL.spawn_actor_from_class(unreal.PlayerStart, V(120.0, 0, 120.0), unreal.Rotator(0, 0, 0))

    LL.save_current_level()
    print(f"PYGEN: level built, {len(LL.get_all_level_actors())} actors")


build()
print("PYGEN: DONE")
