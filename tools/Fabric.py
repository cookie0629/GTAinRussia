"""Material for the skinned shirt and the matching articulated sleeves."""
import unreal

assets=unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
editor=unreal.MaterialEditingLibrary
name="/Game/RusLife/Street/M_Fabric"
mat=unreal.load_asset(name) if assets.does_asset_exist(name) else assets.duplicate_asset("/Engine/BasicShapes/BasicShapeMaterial",name)
editor.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
editor.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_CLOTHING)
rough=editor.create_material_expression(mat,unreal.MaterialExpressionConstant,-280,300)
rough.set_editor_property("r",.86)
editor.connect_material_property(rough,"",unreal.MaterialProperty.MP_ROUGHNESS)
editor.recompile_material(mat)
if not assets.save_loaded_asset(mat,only_if_is_dirty=False):
    raise RuntimeError("Failed to save fabric shader")
unreal.log("RUS_STREET saved fabric")
