import bpy,json,pathlib,math
from mathutils import Vector
root=pathlib.Path('C:/Users/dbdls/Projects/night-rules')
folder=root/'Art/GeneratedProps/batch-20261204'
data=json.loads((folder/'manifest.json').read_text(encoding='utf-8'))
results=[]
for row in data['assets']:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(root/row['model_file']))
    objects=[o for o in bpy.context.scene.objects if o.type=='MESH']
    points=[o.matrix_world @ v.co for o in objects for v in o.data.vertices]
    dims=[(max(p[i] for p in points)-min(p[i] for p in points))*100 for i in range(3)]
    target=row['dimensions_cm']
    alternatives=[]
    for swap in [False,True]:
        d=[dims[1],dims[0],dims[2]] if swap else dims
        scale=math.exp(sum(math.log(target[i]/d[i]) for i in range(3))/3)
        fitted=[v*scale for v in d]
        error=max(abs(fitted[i]/target[i]-1) for i in range(3))
        alternatives.append((error,swap,scale,fitted))
    error,swap,scale,fitted=min(alternatives)
    triangles=0
    for obj in objects:
        obj.data.calc_loop_triangles(); triangles+=len(obj.data.loop_triangles)
    result={'id':row['id'],'name':row['name'],'target_cm':target,'raw_blender_xyz_cm':[round(v,3) for v in dims],'mesh_objects':len(objects),'triangles':triangles,'has_uv':all(len(o.data.uv_layers)>0 for o in objects),'images':len(bpy.data.images),'xy_swap_for_comparison':swap,'comparison_uniform_scale':scale,'comparison_only_cm':[round(v,2) for v in fitted],'max_proportion_error_pct':round(error*100,1),'status':'비율 차이 검토 필요' if error>0.1 else '외형 비율 오차 10% 이내 · 개폐/충돌 미검증','source_modified':False}
    results.append(result); print('AUDIT',row['id'],result['max_proportion_error_pct'],flush=True)
(folder/'dimension-audit.json').write_text(json.dumps(results,ensure_ascii=False,indent=2),encoding='utf-8')
