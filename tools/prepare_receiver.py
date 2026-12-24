"""Preserve O03's keypad and split the cream telephone into playable parts (cm)."""
import bpy,bmesh,math
from mathutils import Vector
from pathlib import Path
folder=Path(__file__).resolve().parents[1]/'Art/CoreProps/v1/Unreal'
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(folder/'SM_CP_Phone.fbx'))
dial=bpy.context.selected_objects[0]
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
dial.data.materials[0].name='Dial'
bm=bmesh.new();bm.from_mesh(dial.data)
bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),plane_co=(-.023,0,0),plane_no=(1,0,0),clear_inner=True)
bm.to_mesh(dial.data);bm.free()
cream=bpy.data.materials.new('Ivory');dark=bpy.data.materials.new('Rubber')
parts=[dial]
def block(at,d,b=.35,mat=cream,ang=0):
 bpy.ops.mesh.primitive_cube_add(size=1,location=Vector(at)*.01)
 o=bpy.context.object;o.dimensions=Vector(d)*.01
 bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
 o.data.materials.append(mat)
 m=o.modifiers.new('Radius','BEVEL');m.width=b*.01;m.segments=5 if b>=.2 else 1
 bpy.ops.object.modifier_apply(modifier=m.name)
 o.rotation_euler.x=math.radians(ang);parts.append(o)
def write(name):
 bpy.ops.object.select_all(action='DESELECT')
 for a in parts:a.select_set(True)
 bpy.context.view_layer.objects.active=parts[0]
 bpy.ops.object.join();o=bpy.context.object;o.name=name
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 bm=bmesh.new();bm.from_mesh(o.data)
 bmesh.ops.triangulate(bm,faces=list(bm.faces))
 bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.calc_area()<1e-10],context='FACES')
 bm.normal_update();bm.to_mesh(o.data);bm.free();o.data.update()
 # Non-atlas surfaces need non-degenerate tangents even with flat materials.
 uv=o.data.uv_layers.active or o.data.uv_layers.new()
 for face in o.data.polygons:
  if o.data.materials[face.material_index].name=='Dial':
   a,b,c=[uv.data[i].uv.copy() for i in face.loop_indices]
   if abs((b-a).cross(c-a))>1e-10:continue
  n=face.normal;u=n.orthogonal().normalized();v=n.cross(u)
  for loop in face.loop_indices:
   point=o.data.vertices[o.data.loops[loop].vertex_index].co
   uv.data[loop].uv=(point.dot(u)*12+.5,point.dot(v)*12+.5)
 o.data.update()
 bpy.ops.export_scene.fbx(filepath=str(folder/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=False,use_tspace=True,mesh_smooth_type='FACE')
 print(name,o.dimensions,[m.name for m in o.data.materials]);parts.clear()
block((-6.55,3,2.02),(9.9,20,3.6),.55)
block((-2.38,3,5.45),(1.1,20,4.5),.28,cream,18)
for y in [-4.45,10.45]:
 block((-6.9,y,4.23),(8.2,5.1,1.4),.52)
 block((-6.9,y,4.96),(5.7,3.5,.34),.15,dark)
 for x in [-10.65,-3.15]:block((x,y,5.45),(.85,3.4,2.7),.38)
write('SM_O03Cradle')
# Local Y runs from microphone to ear cap. The origin is the grip centre.
verts=[];faces=[]
for j in range(33):
 t=j/16-1
 for i in range(32):
  a=math.tau*i/32
  verts.append((.020*(1+.24*t*t)*math.cos(a),.087*t,.017*math.sin(a)-.022*t*t))
  if j:
   p=(j-1)*32+i;q=(j-1)*32+(i+1)%32
   faces.append((p,p+32,q+32,q))
faces.extend([tuple(range(32)),tuple(reversed(range(1024,1056)))])
mesh=bpy.data.meshes.new('Bow');mesh.from_pydata(verts,[],faces);mesh.materials.append(cream)
o=bpy.data.objects.new('Bow',mesh);bpy.context.collection.objects.link(o);parts.append(o)
for p in mesh.polygons:p.use_smooth=True
for sign in [-1,1]:
 block((0,7.45*sign,-3),(6.4,5.8,5.6),1.86)
 block((0,7.45*sign,-5.56),(5.95,5.48,.24),.1,dark)
 block((0,7.45*sign,-5.89),(5.91,5.4,.64),.3)
 for j in range(13):
  a=j*math.tau/12;rad=1.24 if j else 0
  block((rad*math.cos(a),7.45*sign+rad*math.sin(a),-6.23),(.28,.28,.13),.022,dark)
write('SM_O03Receiver')

