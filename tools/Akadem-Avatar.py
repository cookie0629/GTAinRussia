"""Create the generic runtime skin material. No personal textures are imported."""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
editor = unreal.MaterialEditingLibrary
folder = "/Game/RusLife/Akadem"
name = "M_AvatarSurface"
path = folder + "/" + name
mat = unreal.load_asset(path) if assets.does_asset_exist(path) else (
    unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.Material, unreal.MaterialFactoryNew()))
editor.delete_all_material_expressions(mat)
mat.set_editor_property("two_sided", True)
color = editor.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -420, 0)
color.set_editor_property("parameter_name", "Albedo")
color.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
editor.connect_material_property(color, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
# Red stores bend weight, zero everywhere except the ends of the hair locks.
weights = editor.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -720, 640)
bend = editor.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -720, 860)
bend.set_editor_property("parameter_name", "FringeOffset")
bend.set_editor_property("default_value", unreal.LinearColor(0, 0, 0, 0))
shift = editor.create_material_expression(mat, unreal.MaterialExpressionMultiply, -320, 680)
if not (editor.connect_material_expressions(weights, "R", shift, "A")
        and editor.connect_material_expressions(bend, "", shift, "B")
        and editor.connect_material_property(shift, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)):
    raise RuntimeError("Cannot bind hair displacement")
for y, prop, value in [(260, unreal.MaterialProperty.MP_ROUGHNESS, .72),
                       (380, unreal.MaterialProperty.MP_SPECULAR, .21)]:
    item = editor.create_material_expression(mat, unreal.MaterialExpressionConstant, -230, y)
    item.set_editor_property("r", value)
    editor.connect_material_property(item, "", prop)
editor.recompile_material(mat)
if not assets.save_loaded_asset(mat, only_if_is_dirty=False):
    raise RuntimeError("Could not save avatar material")
unreal.log("AKADEM_AVATAR completed")
