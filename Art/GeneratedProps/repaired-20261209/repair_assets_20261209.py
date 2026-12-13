"""Non-destructive asset preparation. New output only. Units metres; reports cm."""
import bpy,bmesh,json,math,pathlib,hashlib,sys,numpy as np
from mathutils import Vector,Matrix
sys.path.insert(0,str(pathlib.Path(__file__).parent))
from render_repair_sources import setup as render
ROOT=pathlib.Path('C:/Users/dbdls/Projects/night-rules')
SRC=ROOT/'Art/GeneratedProps/batch-20261204'
OUT=ROOT/'Art/GeneratedProps/repaired-20261209';OUT.mkdir(parents=True,exist_ok=True)
ROWS=json.loads((SRC/'manifest.json').read_text(encoding='utf8'))['assets']
REPORT=[]
def bounds(objs):
 bpy.context.view_layer.update();pts=[o.matrix_world@v.co for o in objs for v in o.data.vertices]
 lo=Vector([min(p[i] for p in pts) for i in range(3)]);hi=Vector([max(p[i] for p in pts) for i in range(3)])
 return lo,hi
def dims(objs):
 lo,hi=bounds(objs);return [round((hi[i]-lo[i])*100,3) for i in range(3)]
def center_floor(o):
 lo,hi=bounds([o]);delta=Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z))
 for v in o.data.vertices:v.co+=delta
 o.data.update()
def scale(o,s):
 for v in o.data.vertices:v.co*=s
 o.data.update()
def import_source(row):
 bpy.ops.wm.read_factory_settings(use_empty=True);bpy.context.scene.unit_settings.system='METRIC';bpy.context.scene.unit_settings.scale_length=1
 bpy.ops.import_scene.gltf(filepath=str(ROOT/row['model_file']));o=next(o for o in bpy.context.scene.objects if o.type=='MESH');o.name='SM_'+row['id'].replace('-','_')
 o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4);center_floor(o)
 for m in o.data.materials:
  if m and m.use_nodes:
   for n in m.node_tree.nodes:
    if n.type=='BSDF_PRINCIPLED':n.inputs['Roughness'].default_value=.72
 return o
def material(name,color,rough=.72):
 m=bpy.data.materials.new(name);m.use_nodes=True;p=m.node_tree.nodes.get('Principled BSDF');p.inputs['Base Color'].default_value=(*color,1);p.inputs['Roughness'].default_value=rough
 # Exportable local noise texture; not a paid AI image or modified reference image.
 rng=np.random.default_rng(49);n=512;noise=rng.normal(0,.04,(n,n));arr=np.empty((n,n,4),dtype=np.float32)
 yy,xx=np.mgrid[0:n,0:n]
 for freq,amp in [(1,.09),(3,.08),(8,.04),(27,.02)]:
  noise+=amp*np.sin(xx/n*freq*6.28+rng.uniform(0,6))*np.cos(yy/n*freq*6.28+rng.uniform(0,6))
 for j in range(160):
  px,py=rng.integers(0,n,2);length=int(rng.integers(3,30));noise[py:min(n,py+1),px:min(n,px+length)]+=.22
 for i,c in enumerate(color):arr[:,:,i]=np.clip(c*(1+noise),0,1)
 arr[:,:,3]=1;im=bpy.data.images.new(name+'_grain',width=n,height=n);im.pixels.foreach_set(arr.ravel());im.pack();node=m.node_tree.nodes.new('ShaderNodeTexImage');node.image=im;m.node_tree.links.new(node.outputs['Color'],p.inputs['Base Color']);return m
def box(name,center,size,mat,bevel=.001):
 bpy.ops.mesh.primitive_cube_add(size=1,location=center);o=bpy.context.object;o.name=name
 # New primitive made to dimensions, not stretching a generated finished asset.
 for v in o.data.vertices:
  for i in range(3):v.co[i]*=size[i]
 o.data.materials.append(mat)
 if bevel:
  mod=o.modifiers.new('Manufactured edge','BEVEL');mod.width=bevel;mod.segments=2;bpy.context.view_layer.objects.active=o;bpy.ops.object.modifier_apply(modifier=mod.name)
 return o
def join(objs,name):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objs:o.select_set(True)
 bpy.context.view_layer.objects.active=objs[0];bpy.ops.object.join();o=bpy.context.object;o.name=name;return o
def cut(o,axis,value,keep_less):
 bm=bmesh.new();bm.from_mesh(o.data);co=[0.,0.,0.];co[axis]=value;no=[0.,0.,0.];no[axis]=1.
 bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),plane_co=co,plane_no=no,clear_outer=keep_less,clear_inner=not keep_less,dist=1e-7)
 bm.to_mesh(o.data);bm.free();o.data.update()
def pivot(o,point):
 bpy.context.view_layer.update();world=o.matrix_world.copy();verts=[world@v.co for v in o.data.vertices];o.matrix_world=Matrix.Translation(Vector(point))
 for v,p in zip(o.data.vertices,verts):v.co=p-Vector(point)
 o.data.update()
def motion(o,axis,angle):
 o.rotation_mode='XYZ';o['hinge_axis']=axis;o['open_degrees']=angle;o.rotation_euler[axis]=0;o.keyframe_insert(data_path='rotation_euler',index=axis,frame=1)
 o.rotation_euler[axis]=math.radians(angle);o.keyframe_insert(data_path='rotation_euler',index=axis,frame=61);o.rotation_euler[axis]=0
 if o.animation_data and o.animation_data.action:o.animation_data.action.name='Open_'+o.name
def deform_shell_axis(o,axis,new_size,front_keep,back_keep):
 # Retain feature-bearing front and rear sections rigidly; only plain case span changes.
 vals=[v.co[axis] for v in o.data.vertices];lo=min(vals);hi=max(vals);delta=new_size-(hi-lo);a=lo+front_keep;b=hi-back_keep
 assert b>a and b-a+delta>0
 for v in o.data.vertices:
  x=v.co[axis]
  if x>=b:v.co[axis]+=delta
  elif x>a:v.co[axis]+=delta*(x-a)/(b-a)
 o.data.update();return {'axis':axis,'old_cm':(hi-lo)*100,'new_cm':new_size*100,'preserved_end_bands_cm':[front_keep*100,back_keep*100]}
def make_box():
 mat=material('M_WornCardboard',(.45,.29,.16),.88);parts=[];t=.005;W=.60;D=.40;H=.50
 parts.append(box('SM_CartonBottom',(0,0,t/2),(W,D,t),mat,.0006))
 for s in [-1,1]:
  parts.append(box('SM_CartonWallX'+str(s),(s*(W-t)/2,0,(H-t)/2),(t,D,H-t),mat,.0006))
  parts.append(box('SM_CartonWallY'+str(s),(0,s*(D-t)/2,(H-t)/2),(W-2*t,t,H-t),mat,.0006))
 body=join(parts,'SM_CartonBody');leaves=[]
 for s in [-1,1]:
  leaf=box('SM_CartonFlapY'+str(s),(0,s*(D/4+.001),H-t/2),(W-2*t,D/2-.002,t),mat,.0005);pivot(leaf,(0,s*(D-t)/2,H-t/2));motion(leaf,0,-s*105);leaves.append(leaf)
 for s in [-1,1]:
  leaf=box('SM_CartonFlapX'+str(s),(s*(W/2-.075),0,H-1.5*t),(.145,D-2*t,t),mat,.0005);pivot(leaf,(s*(W-t)/2,0,H-1.5*t));motion(leaf,1,s*105);leaves.append(leaf)
 return [body]+leaves,leaves
def make_crate():
 m=material('M_WornGreenPlastic',(.07,.16,.12),.65);objs=[];W=.55;D=.35;H=.30
 def add(n,c,s):objs.append(box('SM_Crate_'+n,c,s,m,.0015))
 for sign in [-1,1]:
  for z,h in [(.012,.024),(.19,.012),(.278,.044)]:
   add('longrim',(0,sign*(D/2-.0075),z),(W,.015,h));add('shortrim',(sign*(W/2-.0075),0,z),(.015,D-.03,h))
  for x in np.linspace(-W/2+.018,W/2-.018,23):add('longrib',(float(x),sign*(D/2-.0075),.14),(.006,.015,.252))
  for y in np.linspace(-D/2+.02,D/2-.02,14):add('shortrib',(sign*(W/2-.0075),float(y),.14),(.015,.006,.252))
 for x in np.linspace(-W/2+.015,W/2-.015,23):add('bottom',(float(x),0,.006),(.009,D-.03,.012))
 return [join(objs,'SM_CrateBody')]
def make_meter(o):
 scale(o,.65/(dims([o])[2]/100));center_floor(o);lo,hi=bounds([o]);front=lo.y
 # Retain the image-generated front, meter window, and latch. Remove bulky enclosure.
 cut(o,1,front+.080,True);cut(o,2,.06,False);cut(o,2,.595,True)
 # Close the skin for a usable separately hinged panel.
 bpy.context.view_layer.objects.active=o;sol=o.modifiers.new('Door backing thickness','SOLIDIFY');sol.thickness=.002;sol.offset=-1;bpy.ops.object.modifier_apply(modifier=sol.name)
 lo,hi=bounds([o]);offset=Vector((-(lo.x+hi.x)/2,-.11-lo.y,0))
 for v in o.data.vertices:v.co+=offset
 o.name='SM_MeterDoor';m=material('M_MeterPaint',(.57,.53,.43),.78);inside=material('M_MeterInterior',(.12,.14,.14),.8);parts=[]
 parts.append(box('SM_MeterBack',(0,.106,.325),(.45,.008,.65),m))
 for s in [-1,1]:parts.append(box('SM_MeterSide'+str(s),(s*.221,0,.325),(.008,.212,.65),m))
 for z in [.004,.646]:parts.append(box('SM_MeterTopBottom',(0,0,z),(.434,.212,.008),m))
 # Frame fills the gap around the retained door; no original door stretching.
 lo,hi=bounds([o]);doorw=hi.x-lo.x
 for s in [-1,1]:parts.append(box('SM_MeterFrameX',(s*(.225+doorw/2)/2,-.098,.325),(.225-doorw/2,.012,.634),m))
 for z0,z1 in [(0,lo.z-.001),(hi.z+.001,.65)]:parts.append(box('SM_MeterFrameZ',(0,-.098,(z0+z1)/2),(doorw,.012,z1-z0),m))
 parts.append(box('SM_MeterInnerPanel',(0,.078,.32),(.34,.025,.44),inside))
 parts.append(box('SM_MeterInnerDevice',(0,.038,.40),(.16,.06,.19),m,.004))
 body=join(parts,'SM_MeterEnclosure');pivot(o,(hi.x+.004,-.112,.325));motion(o,2,105)
 return [body,o],[o]
def make_wall(o):
 scale(o,2/(dims([o])[2]/100));center_floor(o);lo,hi=bounds([o]);front=lo.y
 cut(o,1,front+.140,True);cut(o,2,1.92,True)
 lo,hi=bounds([o]);shift=-.15-lo.y
 for v in o.data.vertices:v.co.y+=shift
 o.name='SM_RetainingStoneVeneer';m=material('M_AgedConcrete',(.34,.33,.30),.9)
 parts=[o,box('SM_WallCore',(0,.070,.96),(2,.160,1.92),m,.001)]
 width=hi.x-lo.x;gap=(2-width)/2
 for s in [-1,1]:parts.append(box('SM_WallEdge'+str(s),(s*(1-gap/2),-.13,.96),(gap,.04,1.92),m,.002))
 parts.append(box('SM_WallCap',(0,0,1.96),(2,.30,.08),m,.002))
 return [join(parts,'SM_RetainingWallModule')]
def split_shoes(o):
 # World X separates the two visible shoes. Bisect only through the inter-shoe gap.
 pts=np.array([v.co[:] for v in o.data.vertices]);best=(1e9,0)
 for x in np.linspace(-.12,.12,100):
  crossing=sum(min(o.data.vertices[i].co.x for i in p.vertices)<x<max(o.data.vertices[i].co.x for i in p.vertices) for p in o.data.polygons)
  if crossing<best[0]:best=(crossing,float(x))
 assert best[0]==0,('No clean inter-shoe split',best)
 other=o.copy();other.data=o.data.copy();bpy.context.collection.objects.link(other);cut(o,0,best[1],True);cut(other,0,best[1],False)
 for x in [o,other]:center_floor(x)
 ds=[dims([x]) for x in [o,other]];s=min(.30/max(d[1]/100 for d in ds),.24/sum(d[0]/100 for d in ds),.12/max(d[2]/100 for d in ds))
 for x in [o,other]:scale(x,s)
 w=[dims([x])[0]/100 for x in [o,other]];gap=.25-sum(w)
 o.location.x=-(gap+w[1])/2;other.location.x=(gap+w[0])/2;o.name='SM_ShoeLeft';other.name='SM_ShoeRight'
 return [o,other]
for row in ROWS:
 folder=OUT/row['id'];folder.mkdir(exist_ok=True);o=import_source(row);before=dims([o]);target=row['dimensions_cm'];motions=[];detail={};method='uniform_fit';note='원래 형상과 텍스처 유지. 목표 점유 크기 안에 들어오도록 균등 배율 적용; 목표 치수와 완전 동일하다는 뜻은 아님.'
 if row['id']=='08-storage-box':
  bpy.data.objects.remove(o,do_unlink=True);objs,motions=make_box();method='rebuild_hollow_carton';note='60×40×50cm 빈 상자 본체와 네 개 덮개를 별도 제작. 기존 봉인 테이프는 제거한 개봉 상태. 새 골판지 재질 사용.'
 elif row['id']=='12-crate':
  bpy.data.objects.remove(o,do_unlink=True);objs=make_crate();method='rebuild_open_grid';note='55×35×30cm로 림·세로 리브·바닥 슬랫을 다시 제작. 내부와 격자 구멍을 실제로 비움. 새 플라스틱 재질 사용.'
 elif row['id']=='13-ac-unit':
  scale(o,.55/(dims([o])[2]/100));center_floor(o);lo,hi=bounds([o]);detail['x_case_edit']=deform_shell_axis(o,0,.8,(hi.x-lo.x)*.72,.015);detail['y_case_edit']=deform_shell_axis(o,1,.32,.045,.045);center_floor(o);objs=[o];method='local_case_span_edit';note='팬이 있는 전면과 뒤쪽 4.5cm 구간은 형상 유지. 몸통 중간 깊이와 오른쪽 서비스 패널 폭만 조정하여 80×32×55cm. 측면 UV 밀도 변화 검토 필요.'
 elif row['id']=='14-meter-box':
  objs,motions=make_meter(o);method='rebuild_enclosure_retain_front';note='45×22×65cm 외함·내부 패널 재제작. 기존 창·잠금장치가 있는 전면을 별도 문으로 보존하고 우측 힌지 추가. 문 열림 105도.'
 elif row['id']=='15-vent-cap':
  scale(o,.45/(max(dims([o])[:2])/100));center_floor(o);lo,hi=bounds([o]);detail['pipe_edit']=deform_shell_axis(o,2,.60,.08,(hi.z-lo.z)-.18);center_floor(o);objs=[o];method='extend_straight_pipe';note='상부 캡과 받침 크기는 유지하고 직선 덕트 구간만 연장. 높이 60cm, 지름은 45cm 이내.'
 elif row['id']=='20-retaining-wall':
  objs=make_wall(o);method='rebuild_backing_keep_stone';note='기존 돌 표면을 보존하고 뒤쪽 지지체·양끝 마감·상단 캡을 재제작. 모듈 점유 200×30×200cm. 지형 배치 미정.'
 elif row['id']=='11-sneakers':
  objs=split_shoes(o);method='separate_pair_uniform_scale';note='삼각형을 자르지 않고 신발 사이 빈 공간에서 좌우 분리. 각 신발 형태 유지, 한 켤레 폭25cm 안으로 간격 조정.'
 else:
  ds=dims([o]);s=min(target[i]/ds[i] for i in range(3));scale(o,s);center_floor(o);objs=[o]
 bpy.context.scene.frame_set(1);bpy.context.view_layer.update()
 # Convert matrices into mesh coordinates while preserving hinge origins and shape.
 actual=dims(objs);envelope=all(actual[i]<=target[i]+.11 for i in range(3));exact=all(abs(actual[i]-target[i])<=.11 for i in range(3))
 tri=0
 for obj in objs:obj.data.calc_loop_triangles();tri+=len(obj.data.loop_triangles)
 record=dict(id=row['id'],name=row['name'],target_cm=target,source_raw_cm=before,after_cm=actual,method=method,note=note,within_target_envelope=envelope,exact_target_dimensions=exact,parts=[ob.name for ob in objs],triangles=tri,detail=detail,source_sha256=hashlib.sha256((ROOT/row['model_file']).read_bytes()).hexdigest(),runtime_applied=False,credits_spent=0)
 assert envelope,(row['id'],actual,target)
 if motions:
  record['motion_samples']=[]
  for frame in [1,16,31,46,61]:
   bpy.context.scene.frame_set(frame);record['motion_samples'].append({'frame':frame,'assembly_cm':dims(objs),'leaf_origins_m':[list(ob.location) for ob in motions]})
  bpy.context.scene.frame_set(1)
 for im in bpy.data.images:
  if im.type=='IMAGE':
   try:im.pack()
   except RuntimeError:pass
 bpy.ops.object.select_all(action='DESELECT')
 for ob in objs:ob.select_set(True)
 bpy.context.view_layer.objects.active=objs[0]
 bpy.ops.wm.save_as_mainfile(filepath=str(folder/'asset.blend'))
 bpy.ops.export_scene.gltf(filepath=str(folder/'asset.glb'),export_format='GLB',use_selection=True,export_animations=bool(motions),export_force_sampling=True)
 bpy.ops.export_scene.fbx(filepath=str(folder/'asset.fbx'),use_selection=True,object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_ALL',axis_forward='-Y',axis_up='Z',path_mode='COPY',embed_textures=True,bake_anim=False)
 render(objs,folder/'closed.png')
 if motions:
  bpy.context.scene.frame_set(61);render(objs,folder/'open.png');bpy.context.scene.frame_set(1)
 (folder/'audit.json').write_text(json.dumps(record,ensure_ascii=False,indent=2),encoding='utf8');REPORT.append(record)
 (OUT/'repair-report.json').write_text(json.dumps(REPORT,ensure_ascii=False,indent=2),encoding='utf8')
 print('REPAIRED',row['id'],actual,'parts',len(objs),flush=True)
print('DONE',len(REPORT),flush=True)
