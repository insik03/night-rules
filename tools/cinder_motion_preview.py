from pathlib import Path
from mathutils import Vector
import bpy
root=Path(__file__).resolve().parents[1]
out=root/'Builds'/'CinderMotion'
out.mkdir(exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=str(root/'Art/GhostMeshy/Cinder/CinderLocks.blend'))
sc=bpy.context.scene
sc.cycles.samples=6;sc.render.resolution_percentage=100
sc.world=bpy.data.worlds.new('Dusk');sc.world.color=(.017,.021,.022);sc.view_settings.view_transform='AgX'
bpy.ops.object.camera_add();cam=bpy.context.object;sc.camera=cam;cam.data.type='ORTHO'
for xyz,w,size,col in [((-1.2,-1.9,3.2),122,1.4,(1,.86,.71)),((1,.7,2.9),165,1.2,(.62,.76,1)),((.8,-1,1.5),14,.7,(1,.79,.63))]:
 bpy.ops.object.light_add(type='AREA',location=xyz)
 obj=bpy.context.object;obj.data.energy=w;obj.data.size=size;obj.data.color=col;obj.rotation_euler=(Vector((0,0,1.55))-obj.location).to_track_quat('-Z','Y').to_euler()
sc.cycles.samples=4
sc.cycles.use_denoising=True
sc.render.resolution_x=720;sc.render.resolution_y=820
sc.render.resolution_percentage=100;sc.render.use_persistent_data=True
sc.camera.location=(.76,-4,1.65)
sc.camera.rotation_euler=(Vector((0,0,1.58))-sc.camera.location).to_track_quat('-Z','Y').to_euler()
sc.camera.data.ortho_scale=1.36
for f in range(1,sc.frame_end):
 sc.frame_set(f);sc.render.filepath=str(out/f'{f:03d}.png');bpy.ops.render.render(write_still=True)

