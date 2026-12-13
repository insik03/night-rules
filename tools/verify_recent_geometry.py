import bpy,json
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree
R=Path(__file__).resolve().parents[1];B=R/'Art/GeneratedProps/recent-assets-v1'
bpy.ops.wm.open_mainfile(filepath=str(B/'office-desk-repaired.blend'))
report={'units':'cm','desk':[]}
import bmesh
for o in bpy.data.objects:
 if not o.name.startswith('SM_RA_'):continue
 bm=bmesh.new();bm.from_mesh(o.data)
 bad=sum(1 for e in bm.edges if not e.is_manifold)
 report['desk'].append({'mesh':o.name,'non_manifold_edges':bad,'dimensions_cm':[round(x*100,3) for x in o.dimensions]})
 assert bad==0,(o.name,bad)
 bm.free()
bpy.ops.wm.open_mainfile(filepath=str(B/'exterior-reconciled.blend'))
o=bpy.data.objects['SM_RA_ExteriorSkin'];tree=BVHTree.FromObject(o,bpy.context.evaluated_depsgraph_get())
meta=json.loads((B/'exterior-reconciliation.json').read_text('utf-8'))
n=0
for a,b,c,d in meta['north_apertures']:
 for fx,fz in [(0.1,.1),(.5,.5),(.9,.9)]:
  x=(a+(b-a)*fx)/100;z=(c+(d-c)*fz)/100
  loc,normal,index,dist=tree.ray_cast(Vector((x,-2.45,z)),Vector((0,1,0)),.12)
  assert loc is None,('Blocked facade opening',a,b,c,d)
  n+=1
report['facade']={'apertures':len(meta['north_apertures']),'clear_ray_samples':n,'triangles':meta['triangles'],'scope':'new exterior skin only; existing architecture checked separately in Unreal'}
(B/'geometry-audit.json').write_text(json.dumps(report,indent=2),'utf-8')
print('GEOMETRY_AUDIT_OK',report)