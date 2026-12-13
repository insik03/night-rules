import bpy,math,json,pathlib
from mathutils import Vector
root=pathlib.Path('C:/Users/dbdls/Projects/night-rules');out=pathlib.Path(__file__).parent/'repair-inspect-20261209'
def setup(objs,filepath,side=False):
 pts=[o.matrix_world@v.co for o in objs for v in o.data.vertices];lo=Vector([min(p[i] for p in pts) for i in range(3)]);hi=Vector([max(p[i] for p in pts) for i in range(3)]);c=(lo+hi)/2;s=max(hi-lo)
 bpy.ops.object.camera_add(location=c+Vector((3,-4,2.2) if not side else (4,0,0))*s);cam=bpy.context.object;cam.rotation_euler=(c-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=s*1.6;bpy.context.scene.camera=cam
 for loc,power,size in [((2,-3,4),500,4),((-3,-1,2),250,3),((0,3,3),350,3)]:
  bpy.ops.object.light_add(type='AREA',location=c+Vector(loc)*s);l=bpy.context.object;l.data.energy=power*s*s;l.data.shape='DISK';l.data.size=size*s;l.rotation_euler=(c-l.location).to_track_quat('-Z','Y').to_euler()
 sc=bpy.context.scene;sc.world=bpy.data.worlds.new('ReviewWorld');sc.world.use_nodes=True;sc.world.node_tree.nodes['Background'].inputs[0].default_value=(.16,.18,.2,1);sc.world.node_tree.nodes['Background'].inputs[1].default_value=.5
 sc.render.engine='CYCLES';sc.cycles.samples=12;sc.cycles.use_denoising=True;sc.render.resolution_x=640;sc.render.resolution_y=640;sc.render.resolution_percentage=100;sc.render.image_settings.file_format='PNG';sc.render.filepath=str(filepath);sc.view_settings.view_transform='AgX';bpy.ops.render.render(write_still=True)
if __name__=='__main__':
 for id in ['08-storage-box','13-ac-unit','14-meter-box','12-crate','15-vent-cap','20-retaining-wall']:
  for side in [False,True]:
   bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=str(root/'Art/GeneratedProps/batch-20261204'/id/'model.glb'));objs=[o for o in bpy.context.scene.objects if o.type=='MESH'];setup(objs,out/(id+('-side' if side else '-iso')+'.png'),side)
