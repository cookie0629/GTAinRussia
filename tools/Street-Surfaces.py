"""Rebuild the two foliage materials used along the Akadem roads."""
import math
import random
import struct
from pathlib import Path
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
editor = unreal.MaterialEditingLibrary
root = "/Game/RusLife/Street"
size = 512
temp = Path(unreal.Paths.project_saved_dir()).resolve() / "Street"
temp.mkdir(parents=True, exist_ok=True)
rng = random.Random(31415)


def texture(name, pixels):
    path = temp / (name + ".tga")
    with path.open("wb") as handle:
        handle.write(struct.pack("<BBB5xHHHHBB", 0,0,2,0,0,size,size,32,40))
        handle.write(pixels)
    job=unreal.AssetImportTask()
    job.set_editor_property("filename",str(path))
    job.set_editor_property("destination_path",root)
    job.set_editor_property("automated",True)
    job.set_editor_property("replace_existing",True)
    job.set_editor_property("save",True)
    tools.import_asset_tasks([job])
    tex=unreal.load_asset(root+"/"+name)
    if not tex:
        raise RuntimeError("Could not import "+name)
    return tex


# A sprig is painted from the stem out, with enough space between the leaves for
# both the sky and other layers of foliage to show through.
def tree_card(name, palette):
    pixels = bytearray(size * size * 4)

    def leaf(cx, cy, angle, length, width, rgb):
        ca, sa = math.cos(angle), math.sin(angle)
        radius = int(length) + 1
        for y in range(max(0,int(cy)-radius), min(size,int(cy)+radius+1)):
            for x in range(max(0,int(cx)-radius), min(size,int(cx)+radius+1)):
                u, v = (x-cx)*ca+(y-cy)*sa, (y-cy)*ca-(x-cx)*sa
                if (u/length)**2 + abs(v/width)**1.4 < 1:
                    i=4*(x+y*size)
                    light = 1.09 if v>0 else .9
                    pixels[i:i+4]=bytes([min(255, int(c*light)) for c in reversed(rgb)]+[255])

    def branch(x,y,angle,span,depth):
        endx,endy=x+span*math.cos(angle), y+span*math.sin(angle)
        for i in range(int(span)):
            u=i/span
            leaf(x+(endx-x)*u,y+(endy-y)*u,angle,2+depth,1+depth*.6,(78,56,32))
        if depth:
            for n in range(5):
                t=.37+.15*n
                a=angle+(-1 if n%2 else 1)*rng.uniform(.25,.96)
                branch(x+(endx-x)*t,y+(endy-y)*t,a,span*rng.uniform(.53,.77),depth-1)
        else:
            for n in range(21):
                color=rng.choice(palette)
                leaf(endx+rng.gauss(0,17),endy+rng.gauss(0,15),angle+rng.uniform(-2,2),
                     rng.uniform(6,13),rng.uniform(3,6),color)

    for angle in [-2.23,-1.52,-.94]:
        branch(254,486,angle,186,3)
    tex=texture("T_"+name,pixels)
    matname="M_"+name
    path=root+"/"+matname
    mat=unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(matname,root,unreal.Material,unreal.MaterialFactoryNew())
    editor.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode",unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("two_sided",True)
    mat.set_editor_property("opacity_mask_clip_value",.31)
    sample=editor.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-300,0)
    sample.set_editor_property("texture",tex)
    editor.connect_material_property(sample,"RGB",unreal.MaterialProperty.MP_BASE_COLOR)
    editor.connect_material_property(sample,"A",unreal.MaterialProperty.MP_OPACITY_MASK)
    editor.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    editor.recompile_material(mat)
    assets.save_loaded_asset(mat,only_if_is_dirty=False)
    unreal.log("RUS_STREET "+path)


tree_card("Linden", [(77,86,35),(105,109,36),(139,136,43),(100,103,29),(173,151,43)])
tree_card("Ochre", [(171,101,22),(198,122,30),(131,80,30),(182,137,36),(217,161,49)])
