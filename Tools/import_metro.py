import os
import unreal

base = os.path.join(unreal.Paths.project_content_dir(), "Art")
metro = "MetroLevel/"
objects = metro + "Objects/"
assets = {
    "Wall": metro + "Tiles/Tile_08.png",
    "Floor": metro + "Tiles/Tile_03.png",
    "TrainFront": objects + "1 Trains & Modules/4.png",
    "TrainMiddle": objects + "1 Trains & Modules/2.png",
    "TrainRear": objects + "1 Trains & Modules/1.png",
    "Door": metro + "AnimatedObjects/Door2.png",
    "AdFrame": "ads/Billboard/128x64.png",
    "AdTallFrame": "ads/Billboard/22x40.png",
    "Ad1": "ads/Ad/128x64/10.png",
    "Ad2": "ads/Ad/128x64/15.png",
    "Ad3": "ads/Ad/128x64/12.png",
    "Ad4": "ads/Ad/128x64/11.png",
    "AdTall1": "ads/Ad/22x40/2.png",
    "AdTall2": "ads/Ad/22x40/13.png",
    "Logo": "ui/Logo/Logo1.png",
    "FontAtlas": "ui/Font/MetroGlyphAtlas.png",
    "ButtonSkin": "ui/Buttons/ButtonMap6.png",
    "Blood": "effects/Blood/5.png",
    "Sparks": "effects/Sparks/1.png",
    "Smoke": "effects/Smoke/1.png",
    "Track": objects + "5 Tracks & Infrastructure/3.png",
    "Bench": objects + "4 Furniture & Props/7.png",
    "Terminal": objects + "3 Turnstiles & Terminals/5.png",
    "Sign": objects + "2 Station Interface & Font/6.png",
    "Graffiti": objects + "6 Graffiti/1.png",
    "HeroIdle": "Matoko/Idle2.png",
    "HeroWalk": "Matoko/Walk.png",
    "HeroAttack": "Matoko/MetroStrike.png",
    "HeroFall": "Matoko/Fall.png",
    "HeroDash": "Matoko/Dash.png",
    "HeroDeath": "Matoko/MetroDeath.png",
}
for i in range(1, 4):
    for action in ("Walk", "Idle", "Attack", "Death"):
        assets[f"Enemy{i}{action}"] = f"Enemies/{i}/{action}.png"
assets["Enemy2Hurt"] = "Enemies/2/Hurt.png"
tools = unreal.AssetToolsHelpers.get_asset_tools()
tasks = []
for name, path in assets.items():
    task = unreal.AssetImportTask()
    task.filename = os.path.abspath(os.path.join(base, path))
    task.destination_path = "/Game/Metro"
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
tools.import_asset_tasks(tasks)
for name in assets:
    texture = unreal.EditorAssetLibrary.load_asset("/Game/Metro/" + name)
    if not texture:
        raise RuntimeError("Missing " + name)
    texture.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    unreal.EditorAssetLibrary.save_loaded_asset(texture)
subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
for name in ("MetroMenu", "MetroLevel"):
    path = "/Game/Maps/" + name
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        if not subsystem.new_level(path):
            raise RuntimeError("Could not create " + path)
        subsystem.save_current_level()
unreal.log("[eyesore] metro import done: %d textures and two maps" % len(assets))
