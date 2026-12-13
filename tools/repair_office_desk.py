"""Rebuild the office desk as closed bevelled panels, at its existing 264x55x75 cm bounds."""
import bpy,json,math,numpy as np
from pathlib import Path
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1];BASE=ROOT/'Art/GeneratedProps/recent-assets-v1';OUT=BASE/'Unreal'
bpy.ops.wm.read_factory_settings(use_empty=True)
scope={'bpy':bpy,'Vector':Vector,'OUT':OUT,'entries':[]}
src=(ROOT/'tools/prepare_core_props.py').read_text('utf-8')
exec(src[src.index('def activate('):src.index('for source in sorted(')],scope)
# Original procedural texture, not a stretched AI atlas. A repeatable wood grain.
n=1024;x,y=np.meshgrid(np.linspace(0,1,n),np.linspace(0,1,n))
rng=np.random.default_rng(14011)
grain=np.sin((y*95+np.sin(x*6)*.75+np.sin(x*13+y*7)*.2)*math.pi*2)
fine=np.sin(y*1200+x*8)*.035+rng.normal(0,.014,(n,n))
value=np.clip(.62+.10*grain+fine,0,1)
rgba=np.ones((n,n,4),dtype=np.float32)
for k,c in enumerate([.40,.235,.12]):rgba[:,:,k]=value*c
im=bpy.data.images.new('DeskWoodGrain',width=n,height=n);im.pixels.foreach_set(rgba.ravel())
im.filepath_raw=str(OUT/'T_CP_desk_base.png');im.file_format='PNG';im.save()
wood=scope['constant']('M_RA_DeskWood',(.24,.14,.07),.65)
p=wood.node_tree.nodes.get('Principled BSDF');t=wood.node_tree.nodes.new('ShaderNodeTexImage');t.image=im
wood.node_tree.links.new(t.outputs['Color'],p.inputs['Base Color'])
inner=scope['constant']('M_RA_DrawerInside',(.18,.105,.055),.8)
metal=scope['constant']('M_RA_DeskHandle',(.20,.21,.19),.36,.65)
def panel(name,xyz,size,mat=wood):
 o=scope['box'](name,xyz,size,mat)
 mod=o.modifiers.new('Real rounded edge','BEVEL');mod.width=.002;mod.segments=2
 scope['activate'](o);bpy.ops.object.modifier_apply(modifier=mod.name)
 return o
body=[
 panel('DeskTop',(0,0,.732),(2.64,.55,.036)),
 panel('Left side',(-1.29,0,.357),(.036,.52,.714)),
 panel('Pedestal outer',(1.29,0,.357),(.036,.52,.714)),
 panel('Pedestal inner',(.93,0,.357),(.03,.52,.714)),
 panel('Back modesty board',(0,.247,.49),(2.55,.022,.40)),
 panel('Pedestal floor',(1.114,0,.025),(.345,.50,.05)),
]
for z in [.365,.53,.70]:body.append(panel('Drawer runner crossbar',(1.114,.01,z),(.345,.45,.012),inner))
main=scope['join'](body,'SM_RA_DeskBody')
parts=[main];edges=[.052,.37,.535,.704]
for i in range(3):
 low,high=edges[i]+.003,edges[i+1]-.003
 bottom=edges[i]+.018;h=min(edges[i+1]-edges[i]-.042,.19);cx=1.114
 pieces=[panel('Drawer front',(cx,-.256,(low+high)/2),(.343,.025,high-low)),
 panel('Drawer bottom',(cx,-.009,bottom),(.317,.434,.012),inner),
 panel('Drawer left',(cx-.1525,-.009,bottom+h/2),(.012,.434,h),inner),
 panel('Drawer right',(cx+.1525,-.009,bottom+h/2),(.012,.434,h),inner),
 panel('Drawer back',(cx,.202,bottom+h/2),(.317,.012,h),inner),
 panel('Handle',(cx,-.288,high-.052),(.115,.016,.014),metal)]
 for dx in [-.05,.05]:pieces.append(panel('Handle standoff',(cx+dx,-.275,high-.052),(.012,.025,.014),metal))
 parts.append(scope['join'](pieces,'SM_RA_Drawer'+str(i+1)))
for i,o in enumerate(parts):
 scope['activate'](o);bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 scope['export'](o,o.name,'desk')
scope['render'](parts,BASE/'office-desk-closed.png')
for o in parts[1:]:o.location.y-=.38
scope['render'](parts,BASE/'office-desk-open.png')
for o in parts[1:]:o.location.y+=.38
bpy.context.preferences.filepaths.save_version=0;bpy.ops.wm.save_as_mainfile(filepath=str(BASE/'office-desk-repaired.blend'))
items=json.loads((OUT/'import.json').read_text('utf-8'))
entries=scope['entries']
for e in entries:e['slug']=e['mesh'];e['preserve_authored_pivot']=True
items=[e for e in items if e.get('id')!='desk']+entries
(OUT/'import.json').write_text(json.dumps(items,indent=2),'utf-8')
print('DESK_REBUILT:264x55x75 cm; three separate drawers; existing pivots preserved',flush=True)
