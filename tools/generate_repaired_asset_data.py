from pathlib import Path
import json
R=Path(__file__).resolve().parents[1]
specs=json.loads((R/'Art/GeneratedProps/repaired-20261209/Unreal/assemblies.json').read_text('utf-8'))
def vec(a):return 'FVector('+','.join(str(x) for x in a)+')'
text='// Generated from repaired-20261209/Unreal/assemblies.json; cm, FBX mirrored Y.\nnamespace {\nstruct FRepairedPart {const TCHAR* Name;FVector At;int32 Axis;float Angle;};\nstruct FRepairedSpec {FVector Size;TArray<FRepairedPart> Parts;};\nconst TArray<FRepairedSpec> RepairedSpecs={\n'
for a in specs:
 text+='{'+vec(a['dimensions_cm'])+',{'+','.join('{TEXT("'+p['mesh']+'"),'+vec(p['at_cm'])+','+str(p['axis'])+','+str(p['angle'])+'f}' for p in a['parts'])+'}},\n'
text+='};\n}\n'
(R/'NightRulesPrototype/Source/NightRulesPrototype/NRRepairedAssetsData.inl').write_text(text,'utf-8')
