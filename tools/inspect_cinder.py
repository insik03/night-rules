import bpy
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'Art/GhostMeshy'
src=root/'Approved'
out=root/'Cinder'
out.mkdir(exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=str(src/'A_CaretakerWalk.blend'))
rig=bpy.data.objects['Armature'];body=bpy.data.objects['SK_SmilingCaretaker'];sc=bpy.context.scene
print(sc.frame_start,sc.frame_end,sc.render.fps,len(body.data.vertices),body.matrix_world,rig.matrix_world)
for p in rig.pose.bones:
 if 'Hand' not in p.name or p.name.endswith('Hand'):print(p.name,tuple(round(x,3) for x in rig.matrix_world@p.head),tuple(round(x,3) for x in rig.matrix_world@p.bone.head_local))
print([(n.name,n.image.name if n.type=='TEX_IMAGE' and n.image else '') for n in body.active_material.node_tree.nodes])
print(body.data.uv_layers.active.name)
