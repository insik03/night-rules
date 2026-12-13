import bpy,json,pathlib,hashlib,math
from mathutils import Vector
R=pathlib.Path('C:/Users/dbdls/Projects/night-rules');O=R/'Art/GeneratedProps/repaired-20261209'
rows=json.loads((O/'repair-report.json').read_text(encoding='utf8'));results=[]
def bounds(objs):
 bpy.context.view_layer.update();p=[o.matrix_world@v.co for o in objs for v in o.data.vertices];return [min(v[i] for v in p) for i in range(3)],[max(v[i] for v in p) for i in range(3)]
for x in rows:
 src=R/'Art/GeneratedProps/batch-20261204'/x['id']/'model.glb';assert hashlib.sha256(src.read_bytes()).hexdigest()==x['source_sha256']
 checks={};folder=O/x['id'];bpy.ops.wm.open_mainfile(filepath=str(folder/'asset.blend'))
 for ob in bpy.context.scene.objects:
  if ob.type=='MESH':assert len(ob.data.uv_layers)>0,ob.name
 movers=[o for o in bpy.context.scene.objects if 'hinge_axis' in o]; motion=[]
 for ob in movers:
  axis=ob['hinge_axis'];bpy.context.scene.frame_set(1);start=ob.rotation_euler[axis];p0=ob.matrix_world@ob.data.vertices[0].co
  bpy.context.scene.frame_set(61);end=ob.rotation_euler[axis];p1=ob.matrix_world@ob.data.vertices[0].co
  assert abs(math.degrees(end-start)-ob['open_degrees'])<.05,(ob.name,start,end)
  motion.append({'part':ob.name,'rotation_degrees':round(math.degrees(end-start),2),'sample_vertex_travel_cm':round((p1-p0).length*100,3)})
 checks['motion']=motion
 if x['id']=='08-storage-box':
  body=bpy.data.objects['SM_CartonBody']; inv=body.matrix_world.inverted();hit=body.ray_cast(inv@Vector((0,0,.70)),Vector((0,0,-1)))
  checks['interior_floor_z_cm']=round((body.matrix_world@hit[1]).z*100,3);assert hit[0] and checks['interior_floor_z_cm']<1
 if x['id']=='14-meter-box':
  bpy.context.scene.frame_set(61);door=bpy.data.objects['SM_MeterDoor'];inv=door.matrix_world.inverted();hit=door.ray_cast(inv@Vector((0,-.5,.3)),(inv.to_3x3()@Vector((0,1,0))).normalized());checks['open_door_center_access_clear']=not hit[0];assert not hit[0]
 for fmt in ['glb','fbx']:
  bpy.ops.wm.read_factory_settings(use_empty=True)
  if fmt=='glb':bpy.ops.import_scene.gltf(filepath=str(folder/'asset.glb'))
  else:bpy.ops.import_scene.fbx(filepath=str(folder/'asset.fbx'))
  bpy.context.scene.frame_set(1);obs=[o for o in bpy.context.scene.objects if o.type=='MESH'];lo,hi=bounds(obs);d=[(hi[i]-lo[i])*100 for i in range(3)];error=max(abs(d[i]-x['after_cm'][i]) for i in range(3));assert error<.15,(x['id'],fmt,d,x['after_cm'])
  checks[fmt]={'meshes':len(obs),'dimensions_cm':[round(v,3) for v in d],'max_export_error_cm':round(error,4),'materials':len(bpy.data.materials),'uv_present':all(len(o.data.uv_layers)>0 for o in obs)}
 results.append({'id':x['id'],'source_unchanged':True,'checks':checks});print('PASS',x['id'],flush=True)
(O/'validation.json').write_text(json.dumps(results,ensure_ascii=False,indent=2),encoding='utf8');print('PASS ALL',len(results),flush=True)
