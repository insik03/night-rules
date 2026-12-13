"""Split the generated ledger into a clean open book and a loose pen (the pen was fused onto the right page).

The pen-free half is mirrored across the spine, so both pages are clean and keep the original texture.
Run: blender -b --python tools/split_ledger_pen.py
"""
import json
from pathlib import Path
import bpy, bmesh
from mathutils import Vector

GAME = Path(__file__).resolve().parents[1] / 'Art/GeneratedProps/ui-props-20261214/game'

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(GAME / 'ledger.fbx'))
book = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
bpy.context.view_layer.objects.active = book
book.select_set(True)

verts = [v.co.copy() for v in book.data.vertices]
lo = Vector(min(v[i] for v in verts) for i in range(3))
hi = Vector(max(v[i] for v in verts) for i in range(3))
size = hi - lo
centre = (lo + hi) / 2
wide = max(range(3), key=lambda i: size[i])   # across both pages
thin = min(range(3), key=lambda i: size[i])   # book thickness

def reach(side, up):
    return max(up * (v[thin] - centre[thin]) for v in verts if side * (v[wide] - centre[wide]) > .1 * size[wide])

# The pen is the only thing that makes one half taller than the other.
side, up = max(((s, u) for s in (1, -1) for u in (1, -1)), key=lambda p: reach(p[0], p[1]) - reach(-p[0], p[1]))
level = reach(-side, up)
if reach(side, up) - level < .02 * size[wide]:
    raise RuntimeError('pen not found')

# Pen: faces on the pen half that rise above anything on the clean half.
bpy.ops.object.duplicate()
pen = bpy.context.active_object
bm = bmesh.new(); bm.from_mesh(pen.data)
drop = [f for f in bm.faces if not all(side * (v.co[wide] - centre[wide]) > 0 and up * (v.co[thin] - centre[thin]) > level for v in f.verts)]
bmesh.ops.delete(bm, geom=drop, context='FACES')
bm.to_mesh(pen.data); bm.free()
pen_size = max(max(v.co[i] for v in pen.data.vertices) - min(v.co[i] for v in pen.data.vertices) for i in range(3))

# Book: keep the clean half, mirror it across the spine.
bm = bmesh.new(); bm.from_mesh(book.data)
normal = Vector((0, 0, 0)); normal[wide] = side
bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=centre, plane_no=normal, clear_outer=True)
bm.to_mesh(book.data); bm.free()
# The modifier mirrors around the object origin, so move the origin onto the spine first.
pivot = Vector((0, 0, 0)); pivot[wide] = centre[wide]
book.data.transform(__import__('mathutils').Matrix.Translation(-pivot))
book.matrix_world = book.matrix_world @ __import__('mathutils').Matrix.Translation(pivot)
mirror = book.modifiers.new('Mirror', 'MIRROR')
mirror.use_axis = [i == wide for i in range(3)]
mirror.use_clip = True; mirror.merge_threshold = 1e-4 * size[wide]
bpy.context.view_layer.objects.active = book
bpy.ops.object.modifier_apply(modifier='Mirror')

def export(obj, name):
    bpy.ops.object.select_all(action='DESELECT'); obj.select_set(True); bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(GAME / name), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False)

export(book, 'ledger-clean.fbx')
export(pen, 'pen.fbx')
report = {'wide_axis': wide, 'thin_axis': thin, 'pen_side': side, 'up': up,
          'book_longest': size[wide], 'pen_longest': pen_size, 'pen_over_book': pen_size / size[wide],
          'book_tris': sum(len(p.vertices) - 2 for p in book.data.polygons), 'pen_tris': sum(len(p.vertices) - 2 for p in pen.data.polygons)}
(GAME / 'ledger-split.json').write_text(json.dumps(report, indent=2), 'utf-8')
print('LEDGER_SPLIT_COMPLETE', report)
