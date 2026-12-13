"""Prepare paid models for UE, retaining sources and uniform proportions."""
import bpy,json,sys,math
from pathlib import Path
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1]
BASE=ROOT/'Art/GeneratedProps/recent-assets-v1'
OUT=BASE/'Unreal';OUT.mkdir(parents=True,exist_ok=True)
scope={'bpy':bpy,'Vector':Vector,'__file__':str(ROOT/'tools/prepare_core_props.py'),'OUT':OUT,'entries':[]}
src=(ROOT/'tools/prepare_core_props.py').read_text('utf-8')
exec(src[src.index('def activate('):src.index('for source in sorted(')],scope)
bounds=scope['bounds'];render=scope['render'];export=scope['export']
jobs=[('toilet','Toilet',[42,70,75],18000),('washbasin','Washbasin',[55,60,85],18000),('rice-cooker','RiceCooker',[38,32,32],12000),('washer','Washer',[65,70,95],16000),('cabinet','Cabinet',[80,40,120],14000),('trashcan','Trashcan',[28,28,40],6000),('laundry-basket','LaundryBasket',[45,35,55],10000),('bucket','Bucket',[32,32,32],6000)]
selected=set(sys.argv[sys.argv.index('--')+1:]) if '--' in sys.argv else set()
entries=[];reports=[]
for slug,label,target,budget in jobs:
 if selected and slug not in selected:continue
 folder=BASE/'models'/slug;source=folder/'source.glb'
 if not source.exists() and slug in ('toilet','washbasin','rice-cooker'):
  source=ROOT/'Art/GeneratedProps/tripo-studio-batch-2026-11-09/models'/slug/'preview.glb'
 if not source.exists():continue
 folder.mkdir(parents=True,exist_ok=True)
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.gltf(filepath=str(source))
 bodies=[o for o in bpy.context.scene.objects if o.type=='MESH' and o.data.materials]
 obj=scope['join'](bodies,'SM_RA_'+label)
 mw=obj.matrix_world.copy();obj.parent=None;obj.matrix_world=mw
 for o in list(bpy.context.scene.objects):
  if o!=obj:bpy.data.objects.remove(o,do_unlink=True)
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 original=sum(len(p.vertices)-2 for p in obj.data.polygons)
 if original>budget:
  d=obj.modifiers.new('GameBudget','DECIMATE');d.ratio=budget/original;bpy.ops.object.modifier_apply(modifier=d.name)
 lo,hi=bounds(obj);size=hi-lo
 # A conservative envelope fit never stretches a body along one axis.
 factor=min(target[i]/100/size[i] for i in range(3))
 obj.scale=(factor,)*3;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
 lo,hi=bounds(obj);obj.location-=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
 bpy.ops.object.transform_apply(location=True,rotation=False,scale=False)
 for mat in obj.data.materials:
  mat.name='M_RA_'+label+'_'+str(list(obj.data.materials).index(mat))
  if mat.use_nodes:
   for n in mat.node_tree.nodes:
    if n.type=='TEX_IMAGE' and n.image:
     im=n.image
     if max(im.size)>2048:im.scale(round(im.size[0]*2048/max(im.size)),round(im.size[1]*2048/max(im.size)))
 scope['entries']=[]
 export(obj,obj.name,slug.replace('-','_'))
 entry=scope['entries'][0];entry['slug']=slug;entries.append(entry)
 lo,hi=bounds(obj)
 reports.append({'slug':slug,'source':str(source.relative_to(ROOT)).replace('\\','/'),'target_envelope_cm':target,'actual_cm':[round(v*100,3) for v in hi-lo],'scale_policy':'uniform fit within target envelope; shape preserved','triangles':sum(len(p.vertices)-2 for p in obj.data.polygons)})
 bpy.context.preferences.filepaths.save_version=0
 bpy.ops.wm.save_as_mainfile(filepath=str(folder/'prepared.blend'))
 render([obj],folder/'render.png')
 print('PREPARED '+json.dumps(reports[-1]),flush=True)
old_entries=json.loads((OUT/'import.json').read_text()) if (OUT/'import.json').exists() else []
old_reports=json.loads((BASE/'dimensions.json').read_text()) if (BASE/'dimensions.json').exists() else []
done={e['slug'] for e in entries}
(OUT/'import.json').write_text(json.dumps([e for e in old_entries if e['slug'] not in done]+entries,indent=2),'utf-8')
(BASE/'dimensions.json').write_text(json.dumps([e for e in old_reports if e['slug'] not in done]+reports,indent=2),'utf-8')
