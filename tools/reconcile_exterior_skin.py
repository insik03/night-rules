"""Reuse a plain Tripo facade patch on exact runtime apertures; never overlay AI windows."""
import bpy,bmesh,json,math
from pathlib import Path
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1];BASE=ROOT/'Art/GeneratedProps/recent-assets-v1';OUT=BASE/'Unreal'
scope={'bpy':bpy,'bmesh':bmesh,'Vector':Vector,'OUT':OUT,'entries':[]}
src=(ROOT/'tools/prepare_core_props.py').read_text('utf-8')
exec(src[src.index('def activate('):src.index('for source in sorted(')],scope)
bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Art/GeneratedProps/approved-v2/models/exterior/prepared.blend'))
source=bpy.data.objects['SM_AP_Exterior']
patch=scope['clip'](source,'WallPatch',[(0,.1,True),(0,.5,False),(2,1.,True),(2,1.5,False),(1,-5.65,False)])
assert len(patch.data.polygons)>0,'No plain-wall surface available'
for v in patch.data.vertices:v.co=Vector((v.co.x-.1,0,v.co.z-1))
patch.data.update();bpy.context.view_layer.update()
lo,hi=scope['bounds'](patch)
assert abs((hi.x-lo.x)-.4)<.01 and abs((hi.z-lo.z)-.5)<.01,(lo,hi)
for mat in patch.data.materials:mat.name='M_RA_Exterior_'+mat.name
parts=[];apertures=[]
def rect(a,b,z0,z1,plane,side):
 for u in range(math.floor(a),math.ceil(b),40):
  for z in range(math.floor(z0),math.ceil(z1),50):
   w=min(40,b-u)/100;h=min(50,z1-z)/100
   if w<=0 or h<=0:continue
   o=scope['clip'](patch,'FacadeTile',[(0,w,False),(2,h,False)])
   for v in o.data.vertices:
    x=u+v.co.x*100;zz=z+v.co.z*100
    if side=='north':v.co=Vector((x,-plane,zz))/100
    elif side=='south':v.co=Vector((a+b-x,-plane,zz))/100
    elif side=='east':v.co=Vector((plane,x,zz))/100
    else:v.co=Vector((plane,-x,zz))/100
   o.data.update();parts.append(o)
def face(a,b,z0,z1,plane,side,holes):
 # Partition at every opening edge; no triangles cross any glass or door aperture.
 xs=sorted(set([a,b]+[x for q in holes for x in q[:2]]));zs=sorted(set([z0,z1]+[z for q in holes for z in q[2:]]))
 for l,r in zip(xs,xs[1:]):
  for low,high in zip(zs,zs[1:]):
   if l<a or r>b or low<z0 or high>z1:continue
   if any(q[0] <= (l+r)/2 <= q[1] and q[2] <= (low+high)/2 <= q[3] for q in holes):continue
   rect(l,r,low,high,plane,side)
for f in range(3):
 z=f*320
 holes=[]
 for i in range(12):
  wx=350+230*(i+1)-51;holes.append([wx-31,wx+31,z+119,z+201])
 holes.append([-96,96,0,227] if f==0 else [-42,20,z+119,z+201])
 face(-500,3900,z,z+320,239,'north',holes);apertures+=holes
 face(-500,3900,z,z+320,-909,'south',[])
 face(-900,230,z,z+320,-509,'west',[[-179.5,-90.5,z,z+206.5]])
 face(-230,900,z,z+320,3909,'east',[])
for o in [source,patch]:bpy.data.objects.remove(o,do_unlink=True)
o=scope['join'](parts,'SM_RA_ExteriorSkin');scope['activate'](o);bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
# Keep exterior material separate from the source so clean 3F can be tinted in UE.
scope['export'](o,o.name,'exterior_skin')
entry=scope['entries'][0];entry['slug']='exterior-skin'
# UV map and source atlas are retained; geometry is now tied to the approved cm footprint.
items=json.loads((OUT/'import.json').read_text('utf-8'))
items=[v for v in items if v.get('slug')!='exterior-skin']+[entry]
(OUT/'import.json').write_text(json.dumps(items,indent=2),'utf-8')
(BASE/'exterior-reconciliation.json').write_text(json.dumps({'source':'Art/GeneratedProps/approved-v2/models/exterior/prepared.blend','method':'plain wall patch retained with source UVs, retiled to existing facade; original AI windows, roof and stairs excluded','unit':'cm','north_apertures':apertures,'footprint_cm':[-509,3909,-909,239],'triangles':entry['triangles'],'collision':'none; existing architectural collision retained'},indent=2),'utf-8')
bpy.context.preferences.filepaths.save_version=0;bpy.ops.wm.save_as_mainfile(filepath=str(BASE/'exterior-reconciled.blend'))
scope['render']([o],BASE/'exterior-reconciled.png')
print('EXTERIOR_RECONCILED',entry['triangles'],flush=True)
