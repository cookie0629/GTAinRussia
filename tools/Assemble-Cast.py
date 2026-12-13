"""Run inside Unreal Editor 5.9 with MetaHuman Creator and the optional Core Data installed."""
import os
import unreal

# Source characters remain editable in the editor. Only the assembled blueprints go in the game.
roles = {
    "lena": ("Jelena", "S_LowPonytail", (0.43, 0.115, 0.064)),
    "timur": ("Mateo", "S_Messy", (0.53, 0.29, 0.041)),
    "sonya": ("Vivian", "M_BobStraight", (0.19, 0.115, 0.32)),
    "player": ("Dominic", "S_SideSweptFringe", (0.05, 0.11, 0.20)),
}
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
creator = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
base = "/MetaHumanCharacter/Optional"


def select_item(person, slot, path):
    item = unreal.load_asset(path)
    if not item:
        raise RuntimeError("Core data missing at " + path)
    items = person.internal_collection
    key = items.try_add_item_from_wardrobe_item(slot, item)
    selection = unreal.MetaHumanPipelineSlotSelection(slot_name=slot, selected_item=key)
    items.default_instance.try_add_slot_selection(selection)
    return unreal.MetaHumanPaletteItemPath(item_key=key)


def prepare(role, preset, hair, color):
    path = "/Game/CastSource/" + role
    if assets.does_asset_exist(path):
        return unreal.load_asset(path)
    character = assets.duplicate_asset(base + "/Presets/" + preset, path)
    if not character:
        raise RuntimeError("Cannot load preset " + preset)
    if not isinstance(character, unreal.MetaHumanCharacter):
        raise RuntimeError("Expected MetaHumanCharacter, got " + str(type(character)))
    outfit = select_item(character, "Outfits", base + "/Clothing/WI_DefaultGarment")
    select_item(character, "Hair", base + "/Grooms/Bindings/Hair/WI_Hair_" + hair)
    if not creator.try_add_object_to_edit(character):
        raise RuntimeError("Cannot edit " + role)
    try:
        creator.assemble_for_preview(character=character)
        params = character.internal_collection.default_instance.get_instance_parameters(item_path=outfit)
        for param in params:
            if str(param.name) == "PrimaryColorShirt":
                param.set_color(value=unreal.LinearColor(*color, 1.0))
        if not assets.save_loaded_asset(character, only_if_is_dirty=False):
            raise RuntimeError("Cannot save " + role)
        unreal.log("RUS_CAST prepared " + role)
    finally:
        creator.remove_object_to_edit(character)
    return character


def assemble(character, role):
    if assets.does_asset_exist("/Game/MetaHumans/" + role + "/BP_" + role):
        unreal.log("RUS_CAST existing " + role)
        return
    if not creator.try_add_object_to_edit(character):
        raise RuntimeError("Cannot edit " + role)
    try:
        if not creator.can_build_meta_human(character=character):
            rig = unreal.MetaHumanCharacterAutoRiggingRequestParams()
            rig.blocking = True
            rig.report_progress = False
            rig.rig_type = unreal.MetaHumanRigType.JOINTS_ONLY
            creator.request_auto_rigging(character=character, params=rig)
            if not character.has_high_resolution_textures:
                textures = unreal.MetaHumanCharacterTextureRequestParams()
                textures.blocking = True
                textures.report_progress = False
                creator.request_texture_sources(character=character, params=textures)
            assets.save_loaded_asset(character, only_if_is_dirty=False)
        if not creator.can_build_meta_human(character=character):
            raise RuntimeError("Epic rig or textures unavailable for " + role)
        build = unreal.MetaHumanCharacterEditorBuildParameters()
        build.pipeline_type = unreal.MetaHumanDefaultPipelineType.OPTIMIZED
        build.pipeline_quality = unreal.MetaHumanQualityLevel.MEDIUM
        build.absolute_build_path = "/Game/MetaHumans"
        build.common_folder_path = "/Game/MetaHumans/Common"
        build.enable_wardrobe_item_validation = True
        try:
            creator.build_meta_human(character=character, params=build)
        except RuntimeError as error:
            # UE 5.9 reports a Control Rig graph migration diagnostic even after generating the actor.
            if "Face_ControlBoard_CtrlRig : Cannot break link" not in str(error):
                raise
            unreal.log_warning("RUS_CAST Check face controls: " + str(error))
        unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False, True)
        assets.save_directory("/Game/MetaHumans", only_if_is_dirty=True, recursive=True)
        if not assets.does_asset_exist("/Game/MetaHumans/" + role + "/BP_" + role):
            raise RuntimeError("Missing assembled actor for " + role)
        unreal.log("RUS_CAST assembled " + role)
    finally:
        creator.remove_object_to_edit(character)


cast = {role: prepare(role, *spec) for role, spec in roles.items()}
errors = []
for name in os.environ.get("RUS_ASSEMBLE", "").split(","):
    if name:
        try:
            assemble(cast[name], name)
        except RuntimeError as error:
            errors.append(name + " " + str(error))
            unreal.log_warning("RUS_CAST incomplete " + str(error))
if errors:
    raise RuntimeError("; ".join(errors))
unreal.log("RUS_CAST completed")
