# Generates all Content assets for the eyesore project inside the editor:
#   textures (from Content/Art/Textures PNGs made by Tools/gen_sprites.py)
#   -> PaperSprites (one per frame) -> PaperFlipbooks,
#   -> Enhanced Input assets (IA_Move, IA_Jump, IMC_Default with
#      keyboard + gamepad bindings, left stick dead zone 0.2),
#   -> the L_Eyesore map with a PlayerStart.
#
# Run:
#   Engine/Binaries/Linux/UnrealEditor-Cmd eyesore.uproject \
#     -run=pythonscript -script=<repo>/Tools/gen_assets.py
#          -stdout -unattended -nopause -nosplash
import unreal


def ok(label, fn):
    try:
        result = fn()
        print(f"PYGEN: {label} -> {result}")
    except Exception as ex:
        print(f"PYGEN: {label} -> ERROR {ex}")
        raise


AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary

SHEET_DIR = str(unreal.Paths.project_dir()) + "Content/Art/Textures/"


def import_texture(png_name, dest_name):
    task = unreal.AssetImportTask()
    task.filename = SHEET_DIR + png_name
    task.destination_path = "/Game/Art/Textures"
    task.destination_name = dest_name
    task.automated = True
    task.save = True
    task.replace_existing = True
    AT.import_asset_tasks([task])
    tex = unreal.load_asset(f"/Game/Art/Textures/{dest_name}")
    if not tex:
        raise RuntimeError(f"texture {dest_name} did not import")
    # pixel-art import settings. TC_MASKS forces srgb off in 5.8 (double-dark
    # render), so we keep TC_DEFAULT + srgb: colors stay true, edges stay
    # crisp via nearest filtering.
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("never_stream", True)
    # The UI group forces sRGB rendering for sprite textures - the plain
    # World group lets stale baked-texture flags wash the colors out.
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    if not tex.get_editor_property("srgb"):
        raise RuntimeError(f"texture {dest_name}: srgb did not stick")
    EAL.save_loaded_asset(tex)
    return tex


def make_sprite(name, texture, uv_x, uv_y, dim_w, dim_h, folder="Hero",
               pivot=unreal.SpritePivotMode.BOTTOM_CENTER):
    path = f"/Game/Art/Sprites/{folder}/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_loaded_asset(unreal.load_asset(path))
    spr = AT.create_asset(name, f"/Game/Art/Sprites/{folder}", unreal.PaperSprite,
                          unreal.PaperSpriteFactory())
    spr.set_editor_property("source_texture", texture)
    spr.set_editor_property("source_uv", unreal.Vector2D(uv_x, uv_y))
    spr.set_editor_property("source_dimension", unreal.Vector2D(dim_w, dim_h))
    spr.set_editor_property("pivot_mode", pivot)
    spr.set_editor_property("pixels_per_unreal_unit", 1.0)
    EAL.save_loaded_asset(spr)
    return spr


def make_flipbook(name, sprites, fps):
    path = f"/Game/Animations/Flipbooks/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_loaded_asset(unreal.load_asset(path))
    fb = AT.create_asset(name, "/Game/Animations/Flipbooks", unreal.PaperFlipbook,
                         unreal.PaperFlipbookFactory())
    frames = []
    for s in sprites:
        kf = unreal.PaperFlipbookKeyFrame()
        kf.set_editor_property("sprite", s)
        kf.set_editor_property("frame_run", 1)
        frames.append(kf)
    fb.set_editor_property("key_frames", frames)
    fb.set_editor_property("frames_per_second", fps)
    EAL.save_loaded_asset(fb)
    return fb


def key(name):
    k = unreal.Key()
    k.set_editor_property("key_name", name)
    return k


def mapping(action, key_name, modifiers=()):
    m = unreal.EnhancedActionKeyMapping()
    m.set_editor_property("action", action)
    m.set_editor_property("key", key(key_name))
    if modifiers:
        m.set_editor_property("modifiers", list(modifiers))
    return m


def owned_modifier(cls, **props):
    # Must live inside the IMC asset: a transient modifier is dropped on save.
    m = cls(outer=imc)
    for name, value in props.items():
        m.set_editor_property(name, value)
    return m


# ---- clean up probe leftovers -------------------------------------------
for junk in ("/Game/Input/IA_Probe", "/Game/Input/IA_Probe2", "/Game/Input/IMC_Probe",
             "/Game/Input/IMC_Probe2", "/Game/Art/Sprites/Hero/SPR_Probe",
             "/Game/Animations/Flipbooks/FB_Probe"):
    if EAL.does_asset_exist(junk):
        EAL.delete_loaded_asset(unreal.load_asset(junk))
        print(f"PYGEN: removed probe {junk}")

# ---- textures ------------------------------------------------------------
textures = {
    "Idle": import_texture("T_Eyesore_Idle.png", "T_Eyesore_Idle"),
    "Run": import_texture("T_Eyesore_Run.png", "T_Eyesore_Run"),
    "Jump": import_texture("T_Eyesore_Jump.png", "T_Eyesore_Jump"),
    "Fall": import_texture("T_Eyesore_Fall.png", "T_Eyesore_Fall"),
    "Slash": import_texture("T_Eyesore_Slash.png", "T_Eyesore_Slash"),
    "Death": import_texture("T_Eyesore_Death.png", "T_Eyesore_Death"),
    "Phantom": import_texture("T_Phantom_Walk.png", "T_Phantom_Walk"),
    "Shard": import_texture("T_Shard.png", "T_Shard"),
    "Tile": import_texture("T_Tile.png", "T_Tile"),
    "Backdrop": import_texture("T_Backdrop.png", "T_Backdrop"),
}
ok("textures", lambda: f"{len(textures)} imported")

# ---- sprites -------------------------------------------------------------
FW, FH = 64, 96  # hero/hunter frame size


def sheet_sprites(texture, count, name_fmt, folder="Hero"):
    return [make_sprite(name_fmt % i, texture, i * FW, 0, FW, FH, folder=folder)
            for i in range(count)]


idle = sheet_sprites(textures["Idle"], 2, "SPR_Eyesore_Idle_%d")
run = sheet_sprites(textures["Run"], 6, "SPR_Eyesore_Run_%d")
jump = [make_sprite("SPR_Eyesore_Jump_0", textures["Jump"], 0, 0, FW, FH)]
fall = [make_sprite("SPR_Eyesore_Fall_0", textures["Fall"], 0, 0, FW, FH)]
death = [make_sprite("SPR_Eyesore_Death_0", textures["Death"], 0, 0, FW, FH)]
slash = sheet_sprites(textures["Slash"], 3, "SPR_Eyesore_Slash_%d")
phantom = sheet_sprites(textures["Phantom"], 4, "SPR_Phantom_Walk_%d", folder="Guard")
shard = [make_sprite("SPR_Shard", textures["Shard"], 0, 0, 32, 32, folder="Pickups")]
tile = [make_sprite("SPR_Tile", textures["Tile"], 0, 0, 64, 64, folder="Environment")]
backdrop = make_sprite("SPR_Backdrop", textures["Backdrop"], 0, 0, 3200, 432,
                       folder="Environment",
                       pivot=unreal.SpritePivotMode.CENTER_CENTER)
ok("sprites", lambda: f"idle={len(idle)} run={len(run)} jump={len(jump)} fall={len(fall)} "
                       f"slash={len(slash)} death={len(death)} phantom={len(phantom)} "
                       f"shard={len(shard)} tile={len(tile)} backdrop={1 if backdrop else 0}")

# ---- flipbooks -----------------------------------------------------------
make_flipbook("FB_Eyesore_Idle", idle, fps=4)
make_flipbook("FB_Eyesore_Run", run, fps=10)
make_flipbook("FB_Eyesore_Jump", jump, fps=1)
make_flipbook("FB_Eyesore_Fall", fall, fps=1)
make_flipbook("FB_Eyesore_Death", death, fps=1)
make_flipbook("FB_Eyesore_Slash", slash, fps=12)
make_flipbook("FB_Phantom_Walk", phantom, fps=8)
ok("flipbooks", lambda: "7 created")

# ---- input ---------------------------------------------------------------
def create_or_load(name, cls):
    # create_asset returns None when the asset already exists (unattended),
    # so regenerate runs must load instead of create.
    if EAL.does_asset_exist(f"/Game/Input/{name}"):
        return unreal.load_asset(f"/Game/Input/{name}")
    return AT.create_asset(name, "/Game/Input", cls, None)


ia_move = create_or_load("IA_Move", unreal.InputAction)
ia_move.set_editor_property("value_type", unreal.InputActionValueType.AXIS2D)
ia_jump = create_or_load("IA_Jump", unreal.InputAction)
ia_jump.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia_fastfall = create_or_load("IA_FastFall", unreal.InputAction)
ia_fastfall.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia_slash = create_or_load("IA_Slash", unreal.InputAction)
ia_slash.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia_dance_left = create_or_load("IA_DanceLeft", unreal.InputAction)
ia_dance_left.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia_dance_down = create_or_load("IA_DanceDown", unreal.InputAction)
ia_dance_down.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia_dance_up = create_or_load("IA_DanceUp", unreal.InputAction)
ia_dance_up.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia_dance_right = create_or_load("IA_DanceRight", unreal.InputAction)
ia_dance_right.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)

imc = create_or_load("IMC_Default", unreal.InputMappingContext)
mappings = [
    mapping(ia_move, "D"),
    mapping(ia_move, "A", [owned_modifier(unreal.InputModifierNegate)]),
    mapping(ia_move, "Right"),
    mapping(ia_move, "Left", [owned_modifier(unreal.InputModifierNegate)]),
    # homework: gamepad left stick with 0.2 radial dead zone
    mapping(ia_move, "Gamepad_Left2D", [owned_modifier(
        unreal.InputModifierDeadZone, lower_threshold=0.2, upper_threshold=1.0,
        type=unreal.DeadZoneType.RADIAL)]),
    # homework: gamepad A button jumps; the space key FName is "SpaceBar"
    mapping(ia_jump, "SpaceBar"),
    mapping(ia_jump, "Gamepad_FaceButton_Bottom"),
    # full WASD: W also jumps, S pulls the shell down mid-air
    mapping(ia_jump, "W"),
    mapping(ia_jump, "Up"),
    mapping(ia_fastfall, "S"),
    mapping(ia_fastfall, "Down"),
    # katana: J or the right face button
    mapping(ia_slash, "J"),
    mapping(ia_slash, "Gamepad_FaceButton_Right"),
    # dance battle: arrows and the d-pad
    mapping(ia_dance_left, "Left"),
    mapping(ia_dance_left, "Gamepad_DPad_Left"),
    mapping(ia_dance_down, "Down"),
    mapping(ia_dance_down, "Gamepad_DPad_Down"),
    mapping(ia_dance_up, "Up"),
    mapping(ia_dance_up, "Gamepad_DPad_Up"),
    mapping(ia_dance_right, "Right"),
    mapping(ia_dance_right, "Gamepad_DPad_Right"),
]
# UE 5.7+: the runtime consumes DefaultKeyMappings; the legacy "mappings"
# array is deprecated and PostLoad never migrates it on fresh assets.
# Write BOTH so nothing reads stale data.
imc.set_editor_property("mappings", mappings)
mapping_data = imc.get_editor_property("default_key_mappings")
mapping_data.set_editor_property("mappings", mappings)
imc.set_editor_property("default_key_mappings", mapping_data)

EAL.save_loaded_asset(ia_move)
EAL.save_loaded_asset(ia_jump)
EAL.save_loaded_asset(ia_fastfall)
EAL.save_loaded_asset(ia_slash)
for ia in (ia_dance_left, ia_dance_down, ia_dance_up, ia_dance_right):
    EAL.save_loaded_asset(ia)
EAL.save_loaded_asset(imc)
back = imc.get_editor_property("default_key_mappings").get_editor_property("mappings")
ok("input", lambda: f"mappings={len(back)} move={unreal.InputActionValueType.AXIS2D == ia_move.get_editor_property('value_type')}")

# ---- map -----------------------------------------------------------------
map_path = "/Game/Maps/L_Eyesore"
if EAL.does_asset_exist(map_path):
    unreal.EditorLevelLibrary.load_level(map_path)
else:
    unreal.EditorLevelLibrary.new_level(map_path)

actors = unreal.EditorLevelLibrary.get_all_level_actors()
player_starts = [a for a in actors if a.get_class().get_name() == "PlayerStart"]
if player_starts:
    # Spawn in the middle of screen one: the camera then fills the
    # whole view with level instead of a black void to the left.
    player_starts[0].set_actor_location(unreal.Vector(384, 0, 120), False, False)
else:
    unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(384, 0, 120), unreal.Rotator(0, 0, 0))

unreal.EditorLevelLibrary.save_current_level()
ok("map", lambda: f"level={unreal.EditorLevelLibrary.get_editor_world().get_path_name()}")

if EAL.does_asset_exist("/Game/Maps/L_Probe"):
    EAL.delete_loaded_asset(unreal.load_asset("/Game/Maps/L_Probe"))
    print("PYGEN: removed probe map L_Probe")

print("PYGEN: DONE")
