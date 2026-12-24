"""Import only the measured replacement. Preserve legacy meshes and materials."""
from pathlib import Path
import unreal

src = Path(__file__).resolve().parents[1]/'Art/EnvironmentConcepts/leak-fit-v1/SM_HF_Counter.fbx'
task=unreal.AssetImportTask()
task.filename=str(src)
task.destination_path='/Game/PrototypeAssets/LeakFit'
task.automated=True
task.replace_existing=True
task.save=True
opts=unreal.FbxImportUI()
opts.import_mesh=True
opts.import_as_skeletal=False
opts.import_materials=True
opts.import_textures=False
opts.import_animations=False
opts.static_mesh_import_data.combine_meshes=True
opts.static_mesh_import_data.auto_generate_collision=True
task.options=opts
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh=unreal.load_asset(task.destination_path+'/'+src.stem)
if not mesh or not task.imported_object_paths: raise RuntimeError('Counter import failed')
bbox=mesh.get_bounding_box()
size=bbox.max-bbox.min
unreal.log('HF_COUNTER_BOUNDS '+str(size)+' min '+str(bbox.min))
if max(abs(size.x-240),abs(size.y-65),abs(size.z-88),abs(bbox.min.z),abs(bbox.min.y+32.5))>.05:
    raise RuntimeError('Invalid counter bounds')
unreal.EditorAssetLibrary.save_directory(task.destination_path,only_if_is_dirty=True)
unreal.log('HF_IMPORT_OK')
