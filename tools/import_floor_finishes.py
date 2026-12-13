"""World-space PVC finishes based on the reviewed v3 concept; cm, no geometry edits."""
from pathlib import Path
import json,unreal
ROOT=Path(__file__).resolve().parents[1]
DEST='/Game/PrototypeAssets/FloorFinishes'
tools=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.MaterialEditingLibrary
noise='''
struct FNoise {
 float hash(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
 float noise(float2 p){float2 i=floor(p),s=frac(p);s=s*s*(3-2*s);return lerp(lerp(hash(i),hash(i+float2(1,0)),s.x),lerp(hash(i+float2(0,1)),hash(i+1),s.x),s.y);}
 float fbm(float2 p){return noise(p)*.57+noise(p*2.03+7.1)*.29+noise(p*4.13+13.7)*.14;}
};FNoise n;
'''
aged=noise+'''
float row=floor(Pos.y/15.0),shift=n.hash(float2(row,17))*90;
float col=floor((Pos.x+shift)/90.0);float2 cell=float2(col,row);
float2 q=float2(frac((Pos.x+shift)/90.0),frac(Pos.y/15.0));
float variant=n.hash(cell);
float2 uv=float2(q.y*.22+n.hash(cell+23)*.75,q.x+n.hash(cell+47));
float3 oak=Texture2DSample(Wood,WoodSampler,uv).rgb;
float3 base=oak*float3(.94,.88,.80)*lerp(.84,1.07,variant);
float seam=min(min(q.x,1-q.x)*90,min(q.y,1-q.y)*15);
float joint=1-smoothstep(.025,.11,seam);
float cloud=n.fbm(Pos.xy/38.0),patch=n.fbm(Pos.xy/115.0+11);
float corridor=step(350,Pos.x)*step(Pos.x,3500)*step(-200,Pos.y)*step(Pos.y,-70);
float edge=corridor*smoothstep(25,62,abs(Pos.y+135));
float dirt=saturate(smoothstep(.30,.72,cloud)*.42+smoothstep(.38,.65,patch)*.32+edge*.3);
base=lerp(base,float3(.075,.062,.045),dirt);
base*=1-joint*.38;
float2 sc=Pos.xy/18;float2 si=floor(sc),sp=frac(sc)-.5;
float angle=n.hash(si+9)*2-1;
float scratchDistance=abs(sp.y+sp.x*angle*.7);
float mark=(1-smoothstep(.009,.035,scratchDistance))*(1-smoothstep(.14,.31,abs(sp.x)))*step(.65,n.hash(si));
mark*=smoothstep(.2,.55,n.noise(Pos.xy*1.8));
base=lerp(base,float3(.028,.025,.021),mark*.75);
float abrasion=smoothstep(.35,.7,n.fbm(Pos.xy/9.0))*corridor*(1-edge);
base=lerp(base,float3(.22,.18,.12),abrasion*.12);
float rough=clamp(.70+dirt*.23+mark*.15+abrasion*.04,.66,.96);
return float4(base,rough);
'''
clean=noise+'''
float2 q=frac(Pos.xy/45.0),cell=floor(Pos.xy/45.0);
float seam=min(min(q.x,1-q.x),min(q.y,1-q.y))*45;
float joint=1-smoothstep(.025,.075,seam);
float cloudy=n.fbm(Pos.xy/11.0)*.035+n.noise(Pos.xy*1.4)*.009;
float shade=(n.hash(cell)-.5)*.018;
float3 base=float3(.46,.455,.43)+cloudy+shade;
base=lerp(base,float3(.31,.305,.285),joint*.52);
return float4(base,.73+cloudy);
'''
items=[]
for name,code,wood in [('M_NR_PVC_Aged_20261209',aged,True),('M_NR_PVC_Clean_20261209',clean,False)]:
 path=DEST+'/'+name
 if unreal.EditorAssetLibrary.does_asset_exist(path):
  mat=unreal.load_asset(path)
 else:
  mat=tools.create_asset(name,DEST,unreal.Material,unreal.MaterialFactoryNew())
  pos=lib.create_material_expression(mat,unreal.MaterialExpressionWorldPosition)
  custom=lib.create_material_expression(mat,unreal.MaterialExpressionCustom)
  names=['Pos','Wood'] if wood else ['Pos'];inputs=[]
  for v in names:
   inp=unreal.CustomInput();inp.set_editor_property('input_name',v);inputs.append(inp)
  custom.set_editor_property('inputs',inputs);custom.set_editor_property('code',code)
  custom.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
  assert lib.connect_material_expressions(pos,'XYZ',custom,'Pos')
  if wood:
   tex=lib.create_material_expression(mat,unreal.MaterialExpressionTextureObject)
   texture=unreal.load_asset('/Game/ThirdParty/PolyHaven/oak_veneer_01_diff_1k')
   if not texture:raise RuntimeError('Existing CC0 oak texture missing')
   tex.set_editor_property('texture',texture)
   assert lib.connect_material_expressions(tex,'',custom,'Wood')
  color=lib.create_material_expression(mat,unreal.MaterialExpressionComponentMask)
  color.set_editor_property('r',True);color.set_editor_property('g',True);color.set_editor_property('b',True);color.set_editor_property('a',False)
  assert lib.connect_material_expressions(custom,'',color,'')
  assert lib.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
  rough=lib.create_material_expression(mat,unreal.MaterialExpressionComponentMask)
  for axis in ['r','g','b']:rough.set_editor_property(axis,False)
  rough.set_editor_property('a',True)
  assert lib.connect_material_expressions(custom,'',rough,'')
  assert lib.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
  lib.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat)
 items.append({'material':path,'finish':'aged printed wood PVC' if wood else 'renovated grey PVC','module_cm':[90,15] if wood else [45,45],'world_space':True})
out=ROOT/'Art/EnvironmentConcepts/floor-material-runtime-20261209';out.mkdir(parents=True,exist_ok=True)
(out/'materials.json').write_text(json.dumps({'materials':items,'concept':'floor-material-review-v3','grain_source':'existing Poly Haven oak_veneer_01 CC0','new_generation_credits':0},indent=2),'utf-8')
unreal.log('FLOOR_FINISHES_IMPORTED count=2')
