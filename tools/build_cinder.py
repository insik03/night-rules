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
def scar():
 # Work in the original rig's centimetres. Preserve the orbital cavities and grin.
 attr=body.data.color_attributes.new(name="FireMask",type='FLOAT_COLOR',domain='POINT')
 normals=[v.normal.copy() for v in body.data.vertices]
 for v,n in zip(body.data.vertices,normals):
  x,y,z=v.co; p=v.co.copy()
  wide=noise.noise(p*.082); grain=noise.fractal(p*.24,.72,2.,4)
  skin=sat((z-165+wide*10)/13)+sat((abs(x)-37)/6)*sat((124-z)/8)
  side=sat(.49+.032*x+wide*.35)
  burnt=sat(.15+.29*sat((z-100)/50)+.1*wide+min(1,skin)*(.48+.37*side))
  attr.data[v.index].color=(burnt,side,sat((z-172)/12),1)
  if z>170:
   eye=exp(-((abs(x)-4.7)/3.5)**2-((z-197)/2.9)**2)*sat(-y/5)
   cheek=exp(-((x-6)/5.5)**2-((z-193)/6.8)**2)*sat(-y/5)
   v.co+=n*sat((z-170)/13)*(.16+.53*side)*(.77*grain+.56*wide)*(1-.9*eye)
   v.co.z-=cheek*(1.75+.4*grain)
   v.co.y+=cheek*.8
 body.data.update()
def material():
 mat=body.active_material;tree=mat.node_tree;nodes=tree.nodes;link=tree.links.new
 def new(t):return nodes.new('ShaderNode'+t)
 shader=nodes.get('Principled BSDF')
 base=shader.inputs['Base Color'].links[0].from_socket
 pos=new('TexCoord');noise1=new('TexNoise');noise1.inputs['Scale'].default_value=.135;noise1.inputs['Detail'].default_value=6;noise1.inputs['Roughness'].default_value=.72;noise1.inputs['Distortion'].default_value=.38
 link(pos.outputs['Object'],noise1.inputs['Vector'])
 attr=new('Attribute');attr.attribute_name='FireMask'
 rgb=new('SeparateXYZ');link(attr.outputs['Color'],rgb.inputs[0])
 def mathop(op,a,b):
  t=new('Math');t.operation=op
  for i,x in enumerate((a,b)):
   if isinstance(x,float):t.inputs[i].default_value=x
   else:link(x,t.inputs[i])
  return t.outputs[0]
 pattern=mathop('ADD',noise1.outputs[0],mathop('MULTIPLY',mathop('SUBTRACT',rgb.outputs[1],.5),.14))
 def ramp(colors):
  r=new('ValToRGB');link(pattern,r.inputs['Fac']);els=r.color_ramp.elements;els.remove(els[1])
  for i,(x,c) in enumerate(colors):
   e=els.new(x) if i else els[0];e.position=x;e.color=(*c,1)
  return r.outputs[0]
 col=ramp([(.21,(.82,.52,.38)),(.38,(.58,.29,.21)),(.445,(.46,.115,.071)),(.488,(.18,.042,.026)),(.512,(.035,.017,.014)),(.536,(.008,.007,.006)),(.61,(.011,.009,.008)),(.76,(.047,.044,.042))])
 mix=new('MixRGB');mix.blend_type='MULTIPLY';link(rgb.outputs[0],mix.inputs[0]);link(base,mix.inputs[1]);link(col,mix.inputs[2])
 rough=ramp([(.32,(.84,)*3),(.464,(.52,)*3),(.49,(.54,)*3),(.52,(.92,)*3),(.67,(.8,)*3)])
 sc.render.engine='CYCLES';sc.cycles.samples=1;sc.render.bake.margin=10
 bpy.ops.object.select_all(action='DESELECT');body.select_set(True);bpy.context.view_layer.objects.active=body
 emit=new('Emission');output=nodes.get('Material Output')
 for key,sock in [('Color',mix.outputs[0]),('Rough',rough)]:
  img=bpy.data.images.new('T_Cinder'+key,2048,2048,alpha=False)
  if key=='Rough':img.colorspace_settings.name='Non-Color'
  target=new('TexImage');target.image=img;nodes.active=target;target.select=True
  link(sock,emit.inputs[0]);link(emit.outputs[0],output.inputs[0])
  bpy.ops.object.bake(type='EMIT')
  img.filepath_raw=str(out/(img.name+'.png'));img.file_format='PNG';img.save()
  link(target.outputs[0],shader.inputs['Base Color' if key=='Color' else 'Roughness'])
 link(shader.outputs[0],output.inputs[0])
def animate(clip):
 frames=range(1,sc.frame_end+1)
 poses=[]
 for f in frames:
  sc.frame_set(f);poses.append({p.name:p.matrix_basis.copy() for p in rig.pose.bones})
 rig.animation_data_clear();rig.animation_data_create();rig.animation_data.action=bpy.data.actions.new(clip)
 for f in frames:
  sc.frame_set(f)
  for p in rig.pose.bones:p.matrix_basis=poses[f-1][p.name]
  bpy.context.view_layer.update()
  t=(f-1)/(sc.frame_end-1);q=2*pi*t
  walk='Walk' in clip
  if 'Kill' in clip:
   tilt=-19+4*sin(q-.84)-6*exp(-((t-.66)/.067)**2)
   turn=7*sin(q-1.32)
  else:
   # One uneven pendulum per gait loop. Let the chin trail the neck.
   phase=q-.82+.31*sin(q-.25)
   sway=sin(phase)
   tilt=(-6 if walk else -5)+(48 if walk else 41)*sway*(1.32-.32*sway*sway)
   turn=(21 if walk else 16)*sin(phase-.78)
  def bend(name,axis,degrees):
   bone=rig.pose.bones[name];m=bone.matrix.copy();a=m.translation
   bone.matrix=Matrix.Translation(a)@Matrix.Rotation(radians(degrees),4,axis)@Matrix.Translation(-a)@m
   bpy.context.view_layer.update()
  bend('neck','Y',tilt*.41);bend('Head','Y',tilt*.59);bend('Head','Z',turn)
  bend('Head','X',10+3*sin(q))
  bend('LeftArm','Y',-9)
  bend('LeftForeArm','X',119+11*cos(q-.3))
  fore=rig.pose.bones['LeftForeArm']; a=fore.head.copy()
  delta=rig.pose.bones['LeftHand'].head-a
  crook=Vector((.53,.78+.19*sin(q),.48+.26*cos(q-.3)))
  fore.matrix=Matrix.Translation(a)@delta.rotation_difference(crook).to_matrix().to_4x4()@Matrix.Translation(-a)@fore.matrix
  bpy.context.view_layer.update()
  bend('LeftHand','Z',-53+12*sin(q));bend('LeftHand','X',-103)
  for p in rig.pose.bones:
   p.rotation_mode='QUATERNION'
   for prop in ('location','rotation_quaternion','scale'):p.keyframe_insert(data_path=prop,frame=f)
 sc.frame_set(1)
def motion_only():
 for suffix in ('Run','ChairRun','Walk'):
  load('A_Caretaker'+suffix)
  animate('A_Cinder'+suffix)
  export('A_Cinder'+suffix,True)
  print('SWAY',suffix,sc.frame_end,sc.render.fps)
 # Copy walk transforms to the hair preview without changing the mesh.
 poses=[]
 for f in range(1,sc.frame_end+1):
  sc.frame_set(f)
  poses.append({p.name:p.matrix_basis.copy() for p in rig.pose.bones})
 bpy.ops.wm.open_mainfile(filepath=str(out/'CinderLocks.blend'))
 arm=bpy.data.objects['Armature']
 assert bpy.context.scene.frame_end==len(poses)
 arm.animation_data_clear()
 for f,pose in enumerate(poses,1):
  for p in arm.pose.bones:
   p.rotation_mode='QUATERNION'
   p.matrix_basis=pose[p.name]
   for prop in ('location','rotation_quaternion','scale'):p.keyframe_insert(data_path=prop,frame=f)
 bpy.context.scene.frame_set(1)
 bpy.ops.wm.save_as_mainfile(filepath=str(out/'CinderLocks.blend'))
import sys
if '--motion-only' in sys.argv:
 motion_only()
else:
 load('A_CaretakerWalk')
 scar();rig.data.pose_position='REST'
 export('SK_Cinder',False)
 material()
 rig.data.pose_position='POSE'
 animate('A_CinderWalk');export('A_CinderWalk',True)
 bpy.ops.wm.save_as_mainfile(filepath=str(out/'Cinder.blend'))
 sc.cycles.samples=6;sc.render.resolution_percentage=100
 sc.world=bpy.data.worlds.new('Dusk');sc.world.color=(.017,.021,.022);sc.view_settings.view_transform='AgX'
 bpy.ops.object.camera_add();cam=bpy.context.object;sc.camera=cam;cam.data.type='ORTHO'
 for xyz,w,size,col in [((-1.2,-1.9,3.2),122,1.4,(1,.86,.71)),((1,.7,2.9),165,1.2,(.62,.76,1)),((.8,-1,1.5),14,.7,(1,.79,.63))]:
  bpy.ops.object.light_add(type='AREA',location=xyz)
  obj=bpy.context.object;obj.data.energy=w;obj.data.size=size;obj.data.color=col;obj.rotation_euler=(Vector((0,0,1.55))-obj.location).to_track_quat('-Z','Y').to_euler()
 for name,f,xy,z,scale in [('front',5,(.01,-4),1.1,2.48),('detail',12,(.6,-4),1.895,.65),('stride',21,(5,-2.7),1.1,2.48)]:
  sc.frame_set(f);cam.location=(*xy,z+.07);cam.rotation_euler=(Vector((0,0,z))-cam.location).to_track_quat('-Z','Y').to_euler()
  cam.data.ortho_scale=scale;sc.render.resolution_x=680;sc.render.resolution_y=680 if name=='detail' else 880
  sc.render.filepath=str(out/(name+'.png'));bpy.ops.render.render(write_still=True)
 for name in ['Run','ChairRun','ChairKill']:
  load('A_Caretaker'+name)
  animate('A_Cinder'+name);export('A_Cinder'+name,True)
 
