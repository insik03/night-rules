"""Import the 2026-12-14 Meshy UI props (notice board, ledger, DVR) at real size; cm."""
from pathlib import Path
import json, shutil, unreal
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'Art/GeneratedProps/ui-props-20261214'
OUT=SRC/'Unreal'
DEST='/Game/PrototypeAssets/UIProps20261214'
# Meshy output is normalised; one uniform factor per mesh sets its longest side (cm).
# The ledger is the pen-free mirrored book from tools/split_ledger_pen.py; the pen keeps the ledger's scale and material.
PEN=30.0*json.loads((SRC/'game/ledger-split.json').read_text('utf-8'))['pen_over_book']
ITEMS=[('board.fbx','Board',120.0),('ledger-clean.fbx','Ledger',30.0),('pen.fbx','Pen',PEN),('dvr-clean.fbx','DVR',40.7)]
ROLES={'base_color':unreal.MaterialProperty.MP_BASE_COLOR,'normal':unreal.MaterialProperty.MP_NORMAL,'metallic_roughness':None}
tools=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.MaterialEditingLibrary
def bring(path,scale=None):
 t=unreal.AssetImportTask();t.filename=str(path);t.destination_path=DEST;t.automated=True;t.replace_existing=True;t.save=True
 if scale is not None:
  # The FBX files embed textures under one shared material name; materials are built per mesh below.
  opt=unreal.FbxImportUI();opt.import_mesh=True;opt.import_as_skeletal=False;opt.import_materials=False;opt.import_textures=False;opt.import_animations=False
  data=opt.static_mesh_import_data;data.combine_meshes=True;data.auto_generate_collision=False;data.import_uniform_scale=scale
  t.options=opt
 tools.import_asset_tasks([t])
 if not t.imported_object_paths:raise RuntimeError('Import failed: '+str(path))
def size(name):
 box=unreal.load_asset(DEST+'/'+name).get_bounding_box();d=box.max-box.min
 return [d.x,d.y,d.z]
report=[]
for source,key,longest in ITEMS:
 name='SM_UI_'+key;target=OUT/(name+'.fbx');shutil.copyfile(SRC/'game'/source,target)
 bring(target,1.0)
 factor=longest/max(size(name))
 bring(target,factor)
 mesh=unreal.load_asset(DEST+'/'+name);actual=size(name)
 if abs(max(actual)-longest)>.25:raise RuntimeError('Import size mismatch '+name+str(actual))
 material_name='M_UI_'+('Ledger' if key=='Pen' else key);mat=unreal.load_asset(DEST+'/'+material_name)
 if not mat:
  mat=tools.create_asset(material_name,DEST,unreal.Material,unreal.MaterialFactoryNew())
  for role,target_property in ROLES.items():
   texture_name='T_UI_'+key+'_'+role;bring(OUT/(texture_name+'.png'))
   texture=unreal.load_asset(DEST+'/'+texture_name);texture.set_editor_property('srgb',role=='base_color')
   if role=='normal':
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_NORMALMAP);texture.set_editor_property('flip_green_channel',True)
   elif role=='metallic_roughness':texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_MASKS)
   unreal.EditorAssetLibrary.save_loaded_asset(texture)
   node=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample);node.set_editor_property('texture',texture)
   node.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if role=='normal' else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS if role=='metallic_roughness' else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
   if target_property:lib.connect_material_property(node,'RGB',target_property)
   else:
    # glTF packing: G roughness, B metallic.
    lib.connect_material_property(node,'G',unreal.MaterialProperty.MP_ROUGHNESS);lib.connect_material_property(node,'B',unreal.MaterialProperty.MP_METALLIC)
  lib.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat)
 mesh.set_material(0,mat)
 # Thin generated shells: trace the visible surface, not a sealing hull.
 mesh.get_editor_property('body_setup').set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
 unreal.EditorAssetLibrary.save_loaded_asset(mesh)
 box=mesh.get_bounding_box()
 report.append({'mesh':name,'source':'game/'+source,'uniform_scale':factor,'dimensions_cm':actual,'min_cm':[box.min.x,box.min.y,box.min.z],
  'slots':len(mesh.static_materials),'materials':[str(m.material_interface.get_path_name()) if m.material_interface else None for m in mesh.static_materials]})
 unreal.log('UI_PROP_IMPORTED '+name+' '+str(actual))
unreal.EditorAssetLibrary.save_directory(DEST,only_if_is_dirty=True,recursive=True)
(SRC/'unreal-import.json').write_text(json.dumps(report,indent=2),'utf-8')
unreal.log('UI_PROPS_IMPORT_COMPLETE count='+str(len(report)))
