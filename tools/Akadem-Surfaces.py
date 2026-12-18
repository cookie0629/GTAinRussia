"""Run with -Mode Maps -Akadem -EditorScript tools/Akadem-Surfaces.py."""
import math
import random
import struct
from pathlib import Path

import unreal


root = "/Game/RusLife/Akadem/World"
out = Path(unreal.Paths.project_saved_dir()).resolve() / "AkademSurfaces"
out.mkdir(parents=True, exist_ok=True)
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
if not assets.does_directory_exist(root):
    assets.make_directory(root)
tools = unreal.AssetToolsHelpers.get_asset_tools()
editor = unreal.MaterialEditingLibrary
size = 512
rng = random.Random(69286)


def texture(name, data):
    image = out / ("T_" + name + ".tga")
    with image.open("wb") as stream:
        stream.write(struct.pack("<BBB5xHHHHBB", 0, 0, 2, 0, 0, size, size, 32, 40))
        stream.write(data)
    task = unreal.AssetImportTask()
    for key, value in dict(filename=str(image), destination_path=root, automated=True,
                           replace_existing=True, save=True).items():
        task.set_editor_property(key, value)
    tools.import_asset_tasks([task])
    tex = unreal.load_asset(root + "/" + image.stem)
    if not tex:
        raise RuntimeError("Texture import failed " + name)
    return tex


def finish(name, tex, span=0):
    path = root + "/M_" + name
    mat = unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        "M_" + name, root, unreal.Material, unreal.MaterialFactoryNew())
    editor.delete_all_material_expressions(mat)

    def node(cls, x, y, **props):
        item = editor.create_material_expression(mat, cls, x, y)
        for key, value in props.items():
            item.set_editor_property(key, value)
        return item

    mp = unreal.MaterialProperty
    sample = node(unreal.MaterialExpressionTextureSample, -400, 0, texture=tex)
    if span:
        pos = node(unreal.MaterialExpressionWorldPosition, -1000, 0)
        xy = node(unreal.MaterialExpressionComponentMask, -800, 0, r=True, g=True, b=False, a=False)
        uv = node(unreal.MaterialExpressionMultiply, -620, 0, const_b=1 / span)
        editor.connect_material_expressions(pos, "", xy, "")
        editor.connect_material_expressions(xy, "", uv, "A")
        editor.connect_material_expressions(uv, "", sample, "UVs")
    else:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        mat.set_editor_property("two_sided", True)
        mat.set_editor_property("opacity_mask_clip_value", .38)
        editor.connect_material_property(sample, "A", mp.MP_OPACITY_MASK)
    editor.connect_material_property(sample, "RGB", mp.MP_BASE_COLOR)
    for y, prop, value in [(280, mp.MP_ROUGHNESS, .95), (420, mp.MP_SPECULAR, .065)]:
        editor.connect_material_property(node(unreal.MaterialExpressionConstant, -210, y, r=value), "", prop)
    editor.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    editor.recompile_material(mat)
    if not assets.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Material save failed " + name)


def noise(n):
    table = [rng.uniform(-1, 1) for _ in range(n*n)]

    def sample(x, y):
        a, b = x*n / size, y*n / size
        i, j = int(a), int(b)
        u, v = a - i, b - j
        u, v = u*u*(3 - 2*u), v*v*(3 - 2*v)
        def row(k):
            t = (k % n)*n
            return (1 - u)*table[t+i] + u*table[t+(i+1) % n]
        return row(j)*(1 - v) + row(j+1)*v
    return sample


def surfaces():
    asphalt, meadow = bytearray(), bytearray()
    broad, patch, grit = noise(3), noise(14), noise(74)
    for y in range(size):
        for x in range(size):
            a, b, g = broad(x, y), patch(x, y), grit(x, y)
            c = int(57 + 5*a + 4*b + 6*g + rng.uniform(-20, 20))
            asphalt.extend((c+4, c+2, c, 255))
            v = int(13*a + 12*b + 8*g + rng.uniform(-18, 18))
            straw = int(max(0, a+b+g*.55)*15)
            meadow.extend((max(12, 44+v), 87+v, 75+v+straw, 255))
    finish("AkademRoad", texture("AkademRoad", asphalt), 570)
    finish("AkademGrass", texture("AkademGrass", meadow), 1310)


def pine():
    # Draw tapering boughs and needle clusters into a transparent silhouette.
    pixels = bytearray(size*size*4)

    def line(x, y, x2, y2, width, rgb):
        steps = max(1, int(max(abs(x2-x), abs(y2-y))))
        ink = bytes((*reversed(rgb), 255))
        for i in range(steps + 1):
            u = i / steps
            a, b = round(x+(x2-x)*u), round(y+(y2-y)*u)
            w = round(width*(1-u*.64))
            for by in range(max(0, b-w), min(size, b+w+1)):
                if a+w >= 0 and a-w < size:
                    lo, hi = max(0, a-w), min(size, a+w+1)
                    pixels[4*(by*size+lo):4*(by*size+hi)] = ink*(hi-lo)
    line(256, 510, 256, 10, 5, (65, 48, 34))
    for level in range(31, -1, -1):
        h = 26 + level * 12.5
        for side in (-1, 1):
            length = (35 + 197 * (level/31)**.78) * rng.uniform(.6, .98)
            slope = rng.uniform(.14, .38)
            line(256, h, 256+side*length, h+length*slope, 2, (42, 56, 38))
            for k in range(int(length*.41)):
                d = rng.uniform(0, length)
                x, y = 256 + side*d, h + d*slope
                branch = rng.uniform(8, 37)*(1 - .48*d/length)
                lift = rng.uniform(-.95, 1)
                shade = int(rng.uniform(0, 34) + (31-level)*.39)
                rgb = (20+shade, 47+shade, 33+shade)
                line(x, y, x+side*branch, y+lift*branch, 3, rgb)
                for j in range(6):
                    n = j*branch/6
                    line(x+side*n, y+lift*n, x+side*(n+8), y+lift*n+rng.uniform(-10, 10), 1, rgb)
    finish("AkademPine", texture("AkademPine", pixels))


surfaces()
pine()
unreal.log("AKADEM_SURFACES completed")
