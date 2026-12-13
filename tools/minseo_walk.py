import bpy,math,json
from mathutils import Vector,Matrix,Quaternion
from pathlib import Path
root=Path(__file__).resolve().parents[1]
folder=root/'Art/Characters/Residents-Tripo-v1/models/minseo'
bpy.ops.wm.open_mainfile(filepath=str(folder/'prepared.blend'))
rig=bpy.data.objects['Armature']
body=bpy.data.objects['SK_Minseo']
sc=bpy.context.scene
sc.frame_set(0)
W=rig.matrix_world.copy()
pose={p.name.split(':')[-1]:p for p in rig.pose.bones}
idle={n:W@p.matrix for n,p in pose.items()}

from math import sin,cos,pi,sqrt,atan2
def spin(axis,angle,pivot):
 return Matrix.Translation(pivot)@Matrix.Rotation(angle,4,axis)@Matrix.Translation(-pivot)
def toward(m,old,new):
 a=m.translation
 return Matrix.Translation(a)@(old-a).rotation_difference(new-a).to_matrix().to_4x4()@Matrix.Translation(-a)@m
def loc(n):return idle[n].translation.copy()
def make(t,steps):
 phase=2*pi*t
 ankles={}
 offset=Vector((.018*sin(phase),-.005,0))
 # Contact points advance exactly 50 cm per step. The stance foot is fixed in world space.
 height=.878-.022*cos(phase*2)
 for side,sign in [('Left',1),('Right',-1)]:
  u=(t+(0 if sign==1 else .5))%1
  swing=max(0,(u-.5)*2)
  w=swing**2*(3-2*swing)
  lift=sin(pi*swing)**2
  a=Vector((.082*sign,u-.25-w,.116+(.082 if steps else .062)*lift))
  if steps:a.z+=.4*u-.10-.40*w
  ankles[side]=(a,swing)
  thigh=loc(side+'UpLeg');k=loc(side+'Leg');foot=loc(side+'Foot')
  L=(thigh-k).length+(k-foot).length-.006
  delta=thigh+offset-a
  height=min(height,a.z+sqrt(L*L-delta.x**2-delta.y**2)+loc('Hips').z-thigh.z)
 offset.z=height-loc('Hips').z
 hips=Matrix.Translation(offset)@spin('Z',-.09*cos(phase),loc('Hips'))
 target={'Hips':hips@idle['Hips']}
 torso=Matrix.Translation(offset)@spin('X',.105 if not steps else .16,loc('Hips'))@spin('Z',.095*cos(phase),loc('Spine'))
 for n in ('Spine','Spine1','Spine2','Neck','Head','HeadTop_End'):target[n]=torso@idle[n]
 for side,sign in [('Left',1),('Right',-1)]:
  arm=torso@spin('X',sign*.26*cos(phase-.25),loc(side+'Arm'))
  forearm=arm@spin('X',-.11-.08*(1-sign*cos(phase)),loc(side+'ForeArm'))
  for n in pose:
   if n.startswith(side) and ('Hand' in n or 'ForeArm' in n):target[n]=forearm@idle[n]
  target[side+'Arm']=arm@idle[side+'Arm'];target[side+'Shoulder']=torso@idle[side+'Shoulder']
  thigh,knee,foot,toe=[side+n for n in ('UpLeg','Leg','Foot','ToeBase')]
  a,v=ankles[side]
  h=hips@loc(thigh);d=(a-h).length;axis=(a-h).normalized()
  pole=Vector((.04*sign,-1,0));pole=(pole-axis*pole.dot(axis)).normalized()
  l1=(loc(thigh)-loc(knee)).length;l2=(loc(knee)-loc(foot)).length
  along=(l1*l1-l2*l2+d*d)/(2*d)
  k=h+axis*along+pole*sqrt(max(0,l1*l1-along*along))
  target[thigh]=toward(hips@idle[thigh],hips@loc(knee),k)
  target[knee]=toward(Matrix.Translation(k-loc(knee))@idle[knee],k+loc(foot)-loc(knee),a)
  f=loc(toe)-loc(foot)
  roll=.59-atan2(-f.z,-f.y)+.25*sin(2*pi*v)*sin(pi*v)
  ankle=Matrix.Translation(a-loc(foot))@spin('X',roll,loc(foot))
  for n in (foot,toe,side+'Toe_End'):target[n]=ankle@idle[n]
 return {n:W.inverted()@m for n,m in target.items()}
rig.animation_data_clear()
sc.render.fps=30
report={}
for stairs,name,frames in [(False,'A_Minseo_Walk',26),(True,'A_Minseo_Descend',34)]:
 rig.animation_data_create();rig.animation_data.action=bpy.data.actions.new(name)
 sc.frame_start=1;sc.frame_end=frames+1
 prev={};floors=[]
 for i in range(frames+1):
  sc.frame_set(i+1)
  mats=make(i/frames,stairs)
  for n,p in pose.items():
   if n not in mats:raise RuntimeError(n)
   kw=dict(parent_matrix=mats[p.parent.name.split(':')[-1]],parent_matrix_local=p.parent.bone.matrix_local) if p.parent else {}
   p.rotation_mode='QUATERNION'
   p.matrix_basis=p.bone.convert_local_to_pose(mats[n],p.bone.matrix_local,invert=True,**kw)
   q=p.rotation_quaternion
   if n in prev and q.dot(prev[n])<0:q.negate()
   prev[n]=q.copy()
   for key in ('location','rotation_quaternion','scale'):p.keyframe_insert(data_path=key,frame=i+1)
  bpy.context.view_layer.update()
  if i%2==0:
   ev=body.evaluated_get(bpy.context.evaluated_depsgraph_get());mesh=ev.to_mesh()
   floors.append(round(min((ev.matrix_world@v.co).z for v in mesh.vertices)*100,2));ev.to_mesh_clear()
 print(name,'floor cm',floors)
 bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);body.select_set(True);bpy.context.view_layer.objects.active=rig
 bpy.ops.export_scene.fbx(filepath=str(folder/'Unreal'/(name+'.fbx')),use_selection=True,object_types={'MESH','ARMATURE'},add_leaf_bones=False,axis_forward='-Y',axis_up='Z',bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,path_mode='AUTO')
 report[name]=dict(seconds=frames/30,cycle_cm=100,drop_cm=40 if stairs else 0,min_z_cm=floors)
(folder/'locomotion.json').write_text(json.dumps(report,indent=2))

