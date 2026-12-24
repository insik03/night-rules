"""Rebuild camera-local grip poses, dimensions in cm. Original rig stays untouched."""
import bpy,bmesh,math
from mathutils import Vector,Matrix
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=root/'Art/Characters/Protagonist-v2'
out=src/'Unreal'
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(src/'rigged.glb'))
rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
body=next(o for o in bpy.context.scene.objects if o.type=='MESH')
body.data.materials[0].name='Jacket'
def select(objects):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 bpy.context.view_layer.objects.active=objects[0]
def material(name,rgb):
 m=bpy.data.materials.new(name);m.diffuse_color=(*rgb,1);m.use_nodes=True
 next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED').inputs[0].default_value=(*rgb,1)
 return m
cuff=material('Cuff',(.031,.032,.038))
skin=material('Skin',(.49,.275,.174))
nail=material('Nail',(.56,.335,.25))
for side,sign in [('Right',1),('Left',-1)]:
 def local(x,y,z):return Vector((x,-y*sign,z))
 def ell(pos,rad,rot=None,mat=skin):
  bpy.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=12,location=pos)
  ob=bpy.context.object;ob.scale=rad
  if rot:ob.rotation_euler=rot.to_euler()
  ob.data.materials.append(mat);pieces.append(ob)
 def stroke(points):
  for (p,r),(q,t) in zip(points,points[1:]):
   d=q-p
   ell((q+p)*.5,((r+t)*.5,(r+t)*.5,d.length*.5+.46*min(r,t)),d.to_track_quat('Z','Y'))
  for p,r in points:ell(p,(r,r,r))
 right=sign==1
 # Isolate the character's jacket below the elbow, retaining the original atlas.
 wrist=rig.matrix_world@rig.data.bones[side+'Hand'].head_local*100
 axis=(rig.matrix_world@rig.data.bones[side+'ForeArm'].head_local*100-wrist).normalized()
 target=local(-7.6,4.7,-3.8) if right else local(-5.3,4,-4.7)
 elbow=Vector((-.71,-.49,-.51) if right else (-.81,-.04,-.59)).normalized()
 sleeve=body.copy();sleeve.data=body.data.copy();bpy.context.collection.objects.link(sleeve)
 sleeve.parent=None;sleeve.modifiers.clear();sleeve.matrix_world=Matrix.Identity(4)
 bm=bmesh.new();bm.from_mesh(sleeve.data)
 for v in bm.verts:v.co=body.matrix_world@v.co*100-wrist
 bmesh.ops.delete(bm,geom=[v for v in bm.verts if v.co.cross(axis).length>10 or not -2<v.co.dot(axis)<24],context='VERTS')
 bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),plane_co=axis*1.9,plane_no=axis,clear_inner=True)
 turn=axis.rotation_difference(elbow)
 for v in bm.verts:v.co=target+turn@v.co
 bm.to_mesh(sleeve.data);bm.free();sleeve.data.update()
 print('SLEEVE',side,len(sleeve.data.polygons))
 assert len(sleeve.data.polygons)>60
 pieces=[]
 stroke([(target+elbow*5,3.06),(target,2.8),(target-elbow*2.8,2.65)])
 cx=-3.3 if right else -1.7
 radius=2.18 if right else 1.92
 ell(local(cx,radius+1.15,-1.05),(4.35,1.68,3.55))
 ell(local(cx-.45,radius+.48,-2.25),(3.88,1.58,2.43))
 # Each finger wraps around the cylindrical grip, with distinct phalanx lengths.
 tips=[]
 for i in range(4):
  x=cx+2.82-1.86*i
  if not right:x-=.24
  r=[.96,.99,.91,.82][i]
  points=[]
  for j,a in enumerate([32,69,105,142,[182,193,181,161][i]]):
   t=math.radians(a);rr=radius+r-.12
   if not right and i>=2: t*=.88;rr+=.25*j
   points.append((local(x-.09*j+(.34*j if not right and i>=2 else 0),rr*math.cos(t),-rr*math.sin(t)),r*(1.07-.055*j)))
  stroke(points)
  tips.append((points[-1][0]+local(0,-.62,0),(.53,.14,.62)))
 thumb=[(local(cx-2.8,3.3,-.6),1.67),(local(cx-1.2,2.76,1.84),1.43),(local(cx+.8,1.32,3.05),1.16),(local(cx+2.76,-.12,radius+.93),1.01)]
 stroke(thumb)
 select(pieces);bpy.ops.object.join();grip=bpy.context.object
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 grip.data.remesh_voxel_size=.124
 bpy.ops.object.voxel_remesh()
 for kind in ['SMOOTH','DECIMATE']:
  m=grip.modifiers.new(kind,kind)
  if kind=='SMOOTH':m.iterations=6;m.factor=.69
  else:m.ratio=min(1,6400/len(grip.data.polygons))
  bpy.ops.object.modifier_apply(modifier=m.name)
 grip.data.materials.clear();grip.data.materials.append(skin)
 pieces=[grip,sleeve]
 ell(thumb[-1][0]+local(.02,-.12,.78),(.72,.63,.13),mat=nail)
 for p,r in tips:ell(p,r,mat=nail)
 # Ribbed cuff covers the cut at the sleeve / wrist seam.
 for i in range(15):
  bpy.ops.mesh.primitive_cylinder_add(vertices=40,radius=3.73+.085*i+.065*(i%2),depth=.48,location=target+elbow*(1.18+.44*i),rotation=elbow.to_track_quat('Z','Y').to_euler())
  band=bpy.context.object;band.data.materials.append(cuff);pieces.append(band)
 select(pieces);bpy.ops.object.join()
 grip.name='SM_Grip'+side
 for v in grip.data.vertices:v.co*=.01
 if grip.data.has_custom_normals:bpy.ops.mesh.customdata_custom_splitnormals_clear()
 for p in grip.data.polygons:p.use_smooth=True
 grip.data.update()
 print('EXPORT',grip.name,[m.name for m in grip.data.materials],len(grip.data.polygons))
 bpy.ops.export_scene.fbx(filepath=str(out/(grip.name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,bake_anim=False,mesh_smooth_type='FACE')

