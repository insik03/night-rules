import bpy,json,re
from pathlib import Path
from mathutils import Vector, Matrix
R=Path(__file__).resolve().parents[1]
B=R/'Art/GeneratedProps/repaired-20261209'; OUT=B/'Unreal';OUT.mkdir(exist_ok=True)
scope={'bpy':bpy,'Vector':Vector,'OUT':OUT,'entries':[]}
src=(R/'tools/prepare_core_props.py').read_text('utf-8')
exec(src[src.index('def activate('):src.index('for source in sorted(')],scope)
assemblies=[]
for a in json.loads((B/'repair-report.json').read_text('utf-8')):
 bpy.ops.wm.open_mainfile(filepath=str(B/a['id']/'asset.blend'));bpy.context.scene.frame_set(1)
 objects=[bpy.data.objects[n] for n in a['parts']]
 points=[o.matrix_world@Vector(v) for o in objects for v in o.bound_box]
 lo=Vector([min(v[i] for v in points) for i in range(3)]);hi=Vector([max(v[i] for v in points) for i in range(3)])
 anchor=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z));parts=[]
 for idx,o in enumerate(objects):
  moving='hinge_axis' in o
  world=o.matrix_world.copy();pivot=world.translation.copy() if moving else anchor.copy()
  axis=int(o.get('hinge_axis',-1));angle=float(o.get('open_degrees',0))
  o.animation_data_clear();o.parent=None
  o.data.transform(Matrix.Translation(-pivot)@world);o.matrix_world=Matrix.Identity(4)
  o.location=pivot-anchor
  name='SM_RP_'+re.sub('[^A-Za-z0-9_]','_',a['id'])+'_'+str(idx)
  o.name=name
  for n,m in enumerate(o.data.materials):
   if m:m.name='M_RP_'+re.sub('[^A-Za-z0-9_]','_',a['id'])+'_'+str(idx)+'_'+str(n)
  bpy.context.view_layer.update()
  scope['export'](o,name,name)
  entry=scope['entries'][-1];entry['preserve_authored_pivot']=True
  entry['id']=a['id']
  parts.append({'mesh':name,'at_cm':[round(o.location.x*100,4),round(-o.location.y*100,4),round(o.location.z*100,4)],'axis':axis,'angle':angle})
 assemblies.append({'id':a['id'],'label':a['name'],'dimensions_cm':[round(x*100,3) for x in hi-lo],'parts':parts})
(OUT/'import.json').write_text(json.dumps(scope['entries'],ensure_ascii=False,indent=2),'utf-8')
(OUT/'assemblies.json').write_text(json.dumps(assemblies,ensure_ascii=False,indent=2),'utf-8')
print('REPAIRED_EXPORT_COMPLETE assemblies=',len(assemblies),'parts=',len(scope['entries']))
