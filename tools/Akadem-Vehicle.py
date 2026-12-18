"""Generate the five-bone Chaos chassis and shared vehicle finishes in UE 5.9."""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()
editor = unreal.MaterialEditingLibrary
root = "/Game/RusLife/Akadem/Vehicles"
rig = [root + "/" + name + "_AkademChassis" for name in ("SK", "PA", "SKM")]


def save(asset):
    if not assets.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + asset.get_path_name())


if not assets.does_directory_exist(root):
    assets.make_directory(root)
if not any(assets.does_asset_exist(path) for path in rig):
    created = unreal.AkademVehicle.create_chassis_assets()
    if len(created) != 3:
        raise RuntimeError("Unable to build the Akadem five-bone chassis")
    for obj in created:
        save(obj)
for path in rig:
    if not assets.does_asset_exist(path) or not unreal.load_asset(path):
        raise RuntimeError("Incomplete chassis set, check " + path)


def finish(name, glass=False):
    path = root + "/" + name
    mat = unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, root, unreal.Material, unreal.MaterialFactoryNew())
    editor.delete_all_material_expressions(mat)

    def node(kind, x, y, **props):
        expr = editor.create_material_expression(mat, kind, x, y)
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def link(expr, prop):
        if not editor.connect_material_property(expr, "", prop):
            raise RuntimeError(f"{name}: failed to connect {prop}")

    mp = unreal.MaterialProperty
    if glass:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("two_sided", True)
        link(node(unreal.MaterialExpressionConstant, -250, 380, r=0.18), mp.MP_OPACITY)
    colour = node(unreal.MaterialExpressionVertexColor, -650, 0)
    link(colour, mp.MP_BASE_COLOR)
    scalar = unreal.MaterialExpressionScalarParameter
    if not glass:
        link(node(scalar, -250, 130, parameter_name="Metal", default_value=0.0), mp.MP_METALLIC)
        link(node(scalar, -250, 240, parameter_name="Rough", default_value=0.55), mp.MP_ROUGHNESS)
    glow = node(scalar, -650, 330, parameter_name="Glow", default_value=0.0)
    light = node(unreal.MaterialExpressionMultiply, -280, 20)
    editor.connect_material_expressions(colour, "", light, "A")
    editor.connect_material_expressions(glow, "", light, "B")
    link(light, mp.MP_EMISSIVE_COLOR)
    editor.recompile_material(mat)
    save(mat)


finish("M_AkademFinish")
finish("M_AkademGlass", glass=True)
unreal.log("AKADEM_VEHICLE generated chassis, collision and materials in " + root)
