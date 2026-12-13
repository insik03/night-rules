import bpy
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'Art/GhostMeshy'
src=root/'Approved'
out=root/'Cinder'
out.mkdir(exist_ok=True)
from mathutils import Matrix,Vector,noise
from math import sin,cos,pi,exp,radians
def sat(x):return min(1.,max(0.,x))
def load(clip):
 global rig,body,sc
 bpy.ops.wm.open_mainfile(filepath=str(src/(clip+'.blend')))
 rig=bpy.data.objects['Armature'];body=bpy.data.objects['SK_SmilingCaretaker'];sc=bpy.context.scene
def export(name,anim):
 bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);body.select_set(True);bpy.context.view_layer.objects.active=rig
 bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH','ARMATURE'},add_leaf_bones=False,axis_forward='-Y',axis_up='Z',bake_anim=anim,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0)
import random
from mathutils.bvhtree import BVHTree
src=out
load('Cinder')
from math import sqrt
tree=BVHTree.FromPolygons([v.co for v in body.data.vertices],[tuple(t.vertices) for t in body.data.polygons],all_triangles=False)
def build():
 random.seed(9114)
 skin=rig.pose.bones['Head'].matrix@rig.data.bones['Head'].matrix_local.inverted()
 def scalp(theta,phi):
  centre=Vector((-.5,-2.,201.4))
  axis=Vector((sin(theta)*cos(phi),-cos(theta)*cos(phi),sin(phi)))
  p,normal,*_=tree.ray_cast(centre+axis*25,-axis,22)
  if p is None:p=centre+axis*11
  return (skin@(p+axis*.27))*.01
 for j in range(5):
  hair=bpy.data.curves.new('Heat damaged hair','CURVE');hair.dimensions='3D';hair.bevel_depth=.001 if j<3 else .00044;hair.bevel_resolution=0;hair.resolution_u=2
  obj=bpy.data.objects.new('Scorched strands',hair);sc.collection.objects.link(obj)
  mat=bpy.data.materials.new('Soot strands');mat.use_nodes=True
  bs=mat.node_tree.nodes.get('Principled BSDF');v=[.009,.014,.006,.021,.04][j]
  bs.inputs['Base Color'].default_value=(v,v*.74,v*.57,1);bs.inputs['Roughness'].default_value=.47+j*.074
  hair.materials.append(mat)
  for k in range(70):
   theta=random.uniform(-3.45,-.43) if random.random()<.76 else random.uniform(.35,2.83)
   if k%18==0:theta=random.uniform(-.43,-.20)
   side=1 if theta>0 else -1
   phi=random.uniform(.86,1.56);r=random.random()
   length=random.uniform(.185,.39) if side<0 or theta>1.9 else random.uniform(.026,.12)
   if k%18==0:length=.155+r*.13
   if side==1 and theta<1.1 and r<.6:continue
   curl=random.uniform(-1,1);fall=random.uniform(.18,.56)
   if theta>0 and theta<1.25:fall=.62
   pts=[]
   for n in range(9):
    u=n/8;point=scalp(theta-side*.43*(1-u),phi*(1-u)+fall*u)
    point.z+=.008*sin(u*pi)
    pts.append(point)
   edge=pts[-1].copy()
   for n in range(1,15):
    u=n/14;off=Vector((side*(.045*sin(u*2.7)+curl*u*.026),-.053*cos(theta)*sin(2*u)+.015*sin(4*u)*curl,-length*u))
    pts.append(edge+off)
   for i in range(5):
    curve=hair.splines.new('POLY');curve.points.add(len(pts)-1)
    x=random.gauss(0,.002);y=random.gauss(0,.002)
    for n,(knot,pt) in enumerate(zip(curve.points,pts)):
     u=n/(len(pts)-1)
     knot.co=(*(pt+Vector((x+.004*sin(17*u+curl*7)*u,y+.002*sin(23*u+curl)*u,-.017*u*u*i/5))),1)
     knot.radius=(.85+random.random()*.27)*min(1,(1-u)*3.5+.07)

sc.frame_set(5)
build()
verts=[];faces=[];coords=[];weights=[]
def inv(n):
 b=rig.pose.bones[n];return b.bone.matrix_local@b.matrix.inverted()
H,N=inv('Head'),inv('neck')
for k,obj in enumerate([o for o in sc.objects if o.type=='CURVE']):
 for j,spline in enumerate(obj.data.splines):
  if j%5!=0:continue
  points=list(spline.points)[::2]
  start=len(verts);tangent=Vector((1,0,0))
  for i,knot in enumerate(points):
   u=i/(len(points)-1)
   p=Vector(knot.co[:3])*100
   axis=(Vector(points[min(i+1,len(points)-1)].co[:3])-Vector(points[max(0,i-1)].co[:3])).normalized()
   tangent=(tangent-axis*tangent.dot(axis)).normalized()
   cross=axis.cross(tangent)
   radius=(.42 if k<3 else .17)*knot.radius
   w=.23*u*u
   mat=H.inverted()*(1-w)+N.inverted()*w
   for m in range(4):
    ang=pi*.5*m
    q=p+radius*(tangent*cos(ang)+cross*sin(ang)*.73)
    verts.append(tuple(mat.inverted()@q));weights.append(w);coords.append((m*.25,u))
    if i:
     a=start+(i-1)*4+m;b=start+(i-1)*4+(m+1)%4
     faces.append((a,b,b+4,a+4))
 bpy.data.objects.remove(obj,do_unlink=True)
data=bpy.data.meshes.new('AsymmetricLocks');data.from_pydata(verts,[],faces);data.update()
hair=bpy.data.objects.new('AsymmetricLocks',data);sc.collection.objects.link(hair);hair.matrix_world=body.matrix_world.copy()
uv=data.uv_layers.new(name='UVMap')
for loop in data.loops:uv.data[loop.index].uv=coords[loop.vertex_index]
for poly in data.polygons:poly.use_smooth=True
mat=bpy.data.materials.new('M_CinderLocks');mat.use_nodes=True;bs=mat.node_tree.nodes.get('Principled BSDF')
bs.inputs['Base Color'].default_value=(.012,.008,.006,1);bs.inputs['Roughness'].default_value=.58;hair.data.materials.append(mat)
for name in ('Head','neck'):
 g=hair.vertex_groups.new(name=name)
 for i,w in enumerate(weights):
  g.add([i],1-w if name=='Head' else w,'REPLACE')
bpy.ops.object.select_all(action='DESELECT');body.select_set(True);hair.select_set(True);bpy.context.view_layer.objects.active=body
bpy.ops.object.join()
rig.data.pose_position='REST';bpy.context.view_layer.update();export('SK_CinderLocks',False)
rig.data.pose_position='POSE';sc.frame_set(5)
print('LOCKS',len(verts),len(faces)*2,[m.name for m in body.data.materials])
bpy.ops.wm.save_as_mainfile(filepath=str(out/'CinderLocks.blend'))
sc.cycles.samples=6;sc.render.resolution_percentage=100
sc.world=bpy.data.worlds.new('Dusk');sc.world.color=(.017,.021,.022);sc.view_settings.view_transform='AgX'
bpy.ops.object.camera_add();cam=bpy.context.object;sc.camera=cam;cam.data.type='ORTHO'
for xyz,w,size,col in [((-1.2,-1.9,3.2),122,1.4,(1,.86,.71)),((1,.7,2.9),165,1.2,(.62,.76,1)),((.8,-1,1.5),14,.7,(1,.79,.63))]:
 bpy.ops.object.light_add(type='AREA',location=xyz)
 obj=bpy.context.object;obj.data.energy=w;obj.data.size=size;obj.data.color=col;obj.rotation_euler=(Vector((0,0,1.55))-obj.location).to_track_quat('-Z','Y').to_euler()
for name,f,xy,z,scale in [('rig-front',5,(.01,-4),1.1,2.48),('rig-detail',12,(.6,-4),1.895,.65),('rig-stride',21,(5,-2.7),1.1,2.48)]:
 sc.frame_set(f);cam.location=(*xy,z+.07);cam.rotation_euler=(Vector((0,0,z))-cam.location).to_track_quat('-Z','Y').to_euler()
 cam.data.ortho_scale=scale;sc.render.resolution_x=680;sc.render.resolution_y=680 if name=='rig-detail' else 880
 sc.render.filepath=str(out/(name+'.png'));bpy.ops.render.render(write_still=True)

