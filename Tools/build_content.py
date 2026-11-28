# -*- coding: utf-8 -*-
"""
Divestan - content pipeline.

Run inside the Unreal Editor (Output Log -> py "<project>/Tools/build_content.py")
or headless:

  UnrealEditor-Cmd.exe "<project>/Divestan.uproject" -run=pythonscript
      -script="<project>/Tools/build_content.py" -unattended -nosplash

The script is idempotent: it re-imports assets, rebuilds materials and recreates
the empty village map (the village itself is generated at runtime by C++).
"""

import os
import unreal

PROJECT_DIR = unreal.Paths.project_dir()
ART = os.path.join(PROJECT_DIR, "ArtSource")

ROOT = "/Game/Divestan"
DIRS = {
    "chars_player": ROOT + "/Characters/Player",
    "chars_creatures": ROOT + "/Characters/Creatures",
    "environments": ROOT + "/Environments",
    "materials": ROOT + "/Materials",
    "textures": ROOT + "/Textures",
    "meshes": ROOT + "/Meshes",
    "animations": ROOT + "/Animations",
    "audio": ROOT + "/Audio",
    "vfx": ROOT + "/VFX",
    "ui": ROOT + "/UI",
    "fonts": ROOT + "/UI/Fonts",
    "maps": ROOT + "/Maps",
    "blueprints": ROOT + "/Blueprints",
    "cinematics": ROOT + "/Cinematics",
}

ASSET_TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary


def log(msg):
    unreal.log("[Divestan] " + str(msg))


def warn(msg):
    unreal.log_warning("[Divestan] " + str(msg))


def ensure_dirs():
    for key, path in DIRS.items():
        if not EAL.does_directory_exist(path):
            EAL.make_directory(path)
    log("Content folders ready.")


def import_file(src, dest, name=None):
    if not os.path.exists(src):
        warn("Missing source file: " + src)
        return None
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", src)
    task.set_editor_property("destination_path", dest)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    if name:
        task.set_editor_property("destination_name", name)
    try:
        ASSET_TOOLS.import_asset_tasks([task])
    except Exception as exc:
        warn("Import failed for %s: %s" % (src, exc))
        return None
    paths = task.get_editor_property("imported_object_paths")
    if paths:
        return EAL.load_asset(paths[0])
    return None


def import_assets():
    log("Importing fonts, textures and audio...")

    for font in ("Vazirmatn-Regular.ttf", "Vazirmatn-Bold.ttf"):
        asset = import_file(os.path.join(ART, "Fonts", font), DIRS["fonts"], os.path.splitext(font)[0])
        if asset:
            try:
                asset.set_editor_property("loading_policy", unreal.FontLoadingPolicy.INLINE)
            except Exception:
                pass
            EAL.save_asset(asset.get_path_name())

    for tex in ("T_MudBrick.png", "T_Stone.png", "T_Wood.png", "T_Carpet.png"):
        asset = import_file(os.path.join(ART, "Textures", tex), DIRS["textures"], os.path.splitext(tex)[0])
        if asset:
            EAL.save_asset(asset.get_path_name())

    audio_loop = {"SW_Wind_Loop", "SW_Heartbeat_Loop", "SW_Creature_Breath_Loop", "SW_Torch_Loop"}
    audio_dir = os.path.join(ART, "Audio")
    if os.path.isdir(audio_dir):
        for wav in sorted(os.listdir(audio_dir)):
            if not wav.lower().endswith(".wav"):
                continue
            stem = os.path.splitext(wav)[0]
            asset = import_file(os.path.join(audio_dir, wav), DIRS["audio"], stem)
            if asset:
                if stem in audio_loop:
                    try:
                        asset.set_editor_property("looping", True)
                    except Exception:
                        pass
                EAL.save_asset(asset.get_path_name())


def build_master_material():
    """Color * texture master with scalar params, safe to fail soft."""
    path = DIRS["materials"]
    name = "M_DivestanMaster"
    full = path + "/" + name
    if EAL.does_asset_exist(full):
        EAL.delete_asset(full)

    try:
        mat = ASSET_TOOLS.create_asset(name, path, unreal.Material, unreal.MaterialFactoryNew())
        if not mat:
            warn("Could not create master material.")
            return None

        tex = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, -120)
        tex.set_editor_property("parameter_name", "BaseTex")
        default_tex = EAL.load_asset(DIRS["textures"] + "/T_MudBrick.T_MudBrick")
        if default_tex:
            tex.set_editor_property("texture", default_tex)

        color = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -700, 220)
        color.set_editor_property("parameter_name", "Color")
        color.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))

        mul = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -380, 40)
        MEL.connect_material_expressions(tex, "RGB", mul, "A")
        MEL.connect_material_expressions(color, "", mul, "B")
        MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)

        rough = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 460)
        rough.set_editor_property("parameter_name", "Roughness")
        rough.set_editor_property("default_value", 0.9)
        MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

        metal = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 560)
        metal.set_editor_property("parameter_name", "Metallic")
        metal.set_editor_property("default_value", 0.0)
        MEL.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)

        emissive = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -700, 660)
        emissive.set_editor_property("parameter_name", "Emissive")
        emissive.set_editor_property("default_value", unreal.LinearColor(0.0, 0.0, 0.0, 1.0))
        MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

        MEL.recompile_material(mat)
        EAL.save_asset(full)
        log("Master material created.")
        return mat
    except Exception as exc:
        warn("Master material generation failed: %s" % exc)
        return None


def build_material_instances(master):
    if not master:
        return
    mapping = {
        "MI_Mud": ("T_MudBrick", unreal.LinearColor(0.86, 0.82, 0.74, 1.0)),
        "MI_Stone": ("T_Stone", unreal.LinearColor(0.78, 0.80, 0.84, 1.0)),
        "MI_Wood": ("T_Wood", unreal.LinearColor(0.86, 0.76, 0.62, 1.0)),
        "MI_Carpet": ("T_Carpet", unreal.LinearColor(1.0, 1.0, 1.0, 1.0)),
    }
    for mi_name, (tex_name, color) in mapping.items():
        full = DIRS["materials"] + "/" + mi_name
        if EAL.does_asset_exist(full):
            EAL.delete_asset(full)
        try:
            mi = ASSET_TOOLS.create_asset(mi_name, DIRS["materials"], unreal.MaterialInstanceConstant,
                                          unreal.MaterialInstanceConstantFactoryNew())
            MEL.set_material_instance_parent(mi, master)
            tex = EAL.load_asset(DIRS["textures"] + "/" + tex_name + "." + tex_name)
            if tex:
                MEL.set_material_instance_texture_parameter_value(mi, "BaseTex", tex)
            MEL.set_material_instance_vector_parameter_value(mi, "Color", color)
            MEL.set_material_instance_scalar_parameter_value(mi, "Roughness", 0.92)
            EAL.save_asset(full)
        except Exception as exc:
            warn("Material instance %s failed: %s" % (mi_name, exc))
    log("Material instances ready.")


def build_map():
    map_package = DIRS["maps"] + "/L_Village"
    full = map_package + ".L_Village"

    created = False
    try:
        les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        les.new_level(map_package)
        created = True
    except Exception as exc:
        warn("LevelEditorSubsystem.new_level failed (%s); trying legacy API." % exc)

    if not created:
        try:
            unreal.EditorLevelLibrary.new_level(map_package)
            created = True
        except Exception as exc:
            warn("Could not create level: %s" % exc)
            return

    # PlayerStart: village road, looking down the lane (+X)
    start_location = unreal.Vector(-3350.0, 0.0, 130.0)
    rot = unreal.Rotator(0.0, 0.0, 0.0)
    try:
        eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        eas.spawn_actor_from_class(unreal.PlayerStart, start_location, rot)
    except Exception:
        try:
            unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PlayerStart, start_location, rot)
        except Exception as exc:
            warn("PlayerStart spawn failed: %s" % exc)

    try:
        eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        nav = eas.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector(0.0, 0.0, 200.0), rot)
        if nav:
            nav.set_actor_scale3d(unreal.Vector(90.0, 90.0, 8.0))
    except Exception as exc:
        warn("NavMeshBoundsVolume spawn failed: %s" % exc)

    try:
        les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        les.save_current_level()
    except Exception:
        try:
            unreal.EditorLevelLibrary.save_current_level()
        except Exception as exc:
            warn("Saving level failed: %s" % exc)

    log("Map created: " + map_package)


def set_project_maps():
    try:
        settings = unreal.get_default_object(unreal.GameMapsSettings)
        settings.set_editor_property("game_default_map", unreal.SoftObjectPath(DIRS["maps"] + "/L_Village"))
        settings.set_editor_property("editor_startup_map", unreal.SoftObjectPath(DIRS["maps"] + "/L_Village"))
        log("Default maps set to L_Village.")
    except Exception as exc:
        warn("Could not set default maps via Python (%s). DefaultEngine.ini already points to the map." % exc)


def build_blueprints():
    """Thin BP subclasses so designers can attach level events without touching C++."""
    parents = {
        "BP_DivestanGameMode": getattr(unreal, "DivestanGameMode", None),
        "BP_DivestanPlayerController": getattr(unreal, "DivestanPlayerController", None),
        "BP_DivestanCharacter": getattr(unreal, "DivestanCharacter", None),
        "BP_Creature_Al": getattr(unreal, "DivestanCreatureBase", None),
    }
    for name, parent in parents.items():
        if parent is None:
            warn("C++ class for %s not available (compile the module first)." % name)
            continue
        full = DIRS["blueprints"] + "/" + name
        if EAL.does_asset_exist(full):
            continue
        try:
            factory = unreal.BlueprintFactory()
            factory.set_editor_property("parent_class", parent)
            bp = ASSET_TOOLS.create_asset(name, DIRS["blueprints"], unreal.Blueprint, factory)
            if bp:
                EAL.save_asset(full)
                log("Blueprint created: " + name)
        except Exception as exc:
            warn("Blueprint %s failed: %s" % (name, exc))


def main():
    log("Starting content pipeline in " + PROJECT_DIR)
    ensure_dirs()
    import_assets()
    master = build_master_material()
    build_material_instances(master)
    build_map()
    set_project_maps()
    build_blueprints()
    log("Content pipeline finished. Open L_Village and press Play.")


main()
