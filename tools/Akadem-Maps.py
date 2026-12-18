"""Create or validate the science city level and its single player start."""
import unreal


levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
mode = unreal.load_class(None, "/Script/RusLife.AkademGameMode")
if not mode:
    raise RuntimeError("Compile the Akadem editor target before creating maps")


def ensure_map(name):
    path = "/Game/RusLife/Maps/" + name
    if not assets.does_asset_exist(path):
        if not levels.new_level(path, False):
            raise RuntimeError("Cannot create " + path)
    elif not levels.load_level(path):
        raise RuntimeError("Cannot open " + path)

    settings = editor.get_editor_world().get_world_settings()
    starts = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.PlayerStart)]
    if len(starts) > 1:
        raise RuntimeError("Multiple PlayerStarts in " + path)
    current = settings.get_editor_property("default_game_mode")
    if current and current != mode:
        raise RuntimeError("Map already uses another game mode: " + path)
    if not current:
        settings.set_editor_property("default_game_mode", mode)
    if not starts:
        start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100))
        if not start:
            raise RuntimeError("Cannot place PlayerStart in " + path)
    if (not current or not starts) and not levels.save_current_level():
        raise RuntimeError("Cannot save " + path)


def validate_map(name):
    path = "/Game/RusLife/Maps/" + name
    if not levels.load_level(path):
        raise RuntimeError("Cannot reopen " + path)
    settings = editor.get_editor_world().get_world_settings()
    if settings.get_editor_property("default_game_mode") != mode:
        raise RuntimeError("Game mode was not saved in " + path)
    starts = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.PlayerStart)]
    if len(starts) != 1:
        raise RuntimeError("Expected exactly one PlayerStart in " + path)
    point = starts[0].get_actor_location()
    rotation = starts[0].get_actor_rotation()
    if max(abs(point.x), abs(point.y), abs(point.z - 100),
           abs(rotation.pitch), abs(rotation.roll), abs(rotation.yaw)) > 0.01:
        raise RuntimeError("Check existing PlayerStart transform in " + path)
    unreal.log("AKADEM_MAPS verified " + path)


ensure_map("L_Akadem")
validate_map("L_Akadem")
unreal.log("AKADEM_MAPS completed")
