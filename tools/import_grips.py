"""Import only the view arms. Reuse the character's jacket material."""
import unreal as u
from pathlib import Path
folder=Path(__file__).resolve().parents[1]/'Art/Characters/Protagonist-v2/Unreal'
dest='/Game/PrototypeAssets/Protagonist'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
materials={'Jacket':u.load_asset(dest+'/M_Player')}
for name,col in [('Skin',(.47,.246,.158)),('Nail',(.52,.285,.21)),('Cuff',(.029,.031,.035))]:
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
for side in ['Right','Left']:
 name='SM_Grip'+side
 opt=u.FbxImportUI();opt.import_mesh=True;opt.import_as_skeletal=False;opt.import_materials=False;opt.import_textures=False;opt.import_animations=False
 opt.static_mesh_import_data.combine_meshes=True;opt.static_mesh_import_data.auto_generate_collision=False
 opt.static_mesh_import_data.normal_import_method=u.FBXNormalImportMethod.FBXNIM_COMPUTE_NORMALS
 t=u.AssetImportTask();t.filename=str(folder/(name+'.fbx'));t.destination_path=dest;t.automated=True;t.replace_existing=True;t.save=True;t.options=opt
 tools.import_asset_tasks([t])
 assert t.imported_object_paths
 mesh=u.load_asset(dest+'/'+name)
 slots=mesh.get_editor_property('static_materials')
 assert len(slots)==4
 for i,slot in enumerate(slots):
  key=str(slot.get_editor_property('material_slot_name'))
  assert materials[key]
  mesh.set_material(i,materials[key])
 u.EditorAssetLibrary.save_loaded_asset(mesh)
 u.log('GRIP_READY '+side+' '+str(mesh.get_bounds()))

