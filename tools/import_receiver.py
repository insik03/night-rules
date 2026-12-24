"""Import only the view arms. Reuse the character's jacket material."""
import unreal as u
from pathlib import Path
folder=Path(__file__).resolve().parents[1]/'Art/CoreProps/v1/Unreal'
dest='/Game/PrototypeAssets/CoreProps'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
materials={'Dial':u.load_asset(dest+'/M_CP_O03_0_c83279a1')}
for name,col in [('Ivory',(.63,.54,.413)),('Rubber',(.067,.051,.04))]:
 asset='M_FP_'+name
 mat=u.EditorAssetLibrary.load_asset(dest+'/'+asset) if u.EditorAssetLibrary.does_asset_exist(dest+'/'+asset) else None
 if not mat:
  mat=tools.create_asset(asset,dest,u.Material,u.MaterialFactoryNew())
  color=lib.create_material_expression(mat,u.MaterialExpressionConstant3Vector)
  color.set_editor_property('constant',u.LinearColor(*col,1))
  lib.connect_material_property(color,'',u.MaterialProperty.MP_BASE_COLOR)
  rough=lib.create_material_expression(mat,u.MaterialExpressionConstant)
  rough.set_editor_property('r',.75 if name=='Cuff' else .53)
  lib.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
  lib.recompile_material(mat)
  u.EditorAssetLibrary.save_loaded_asset(mat)
 materials[name]=mat
for side in ['Cradle','Receiver']:
 name='SM_O03'+side
 opt=u.FbxImportUI();opt.import_mesh=True;opt.import_as_skeletal=False;opt.import_materials=False;opt.import_textures=False;opt.import_animations=False
 opt.static_mesh_import_data.combine_meshes=True;opt.static_mesh_import_data.auto_generate_collision=True
 opt.static_mesh_import_data.normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS
 t=u.AssetImportTask();t.filename=str(folder/(name+'.fbx'));t.destination_path=dest;t.automated=True;t.replace_existing=True;t.save=True;t.options=opt
 tools.import_asset_tasks([t])
 assert t.imported_object_paths
 mesh=u.load_asset(dest+'/'+name)
 slots=mesh.get_editor_property('static_materials')
 assert len(slots)>=2
 for i,slot in enumerate(slots):
  key=str(slot.get_editor_property('material_slot_name'))
  assert materials[key]
  mesh.set_material(i,materials[key])
 u.EditorAssetLibrary.save_loaded_asset(mesh)
 u.log('PHONE_READY '+side+' '+str(mesh.get_bounds()))

