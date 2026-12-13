"""Import the approved Meshy caretaker with its own skeleton, PBR maps and clips."""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'Art/GhostMeshy/Cinder'
DEST = '/Game/PrototypeAssets/Cinder'
assets = unreal.AssetToolsHelpers.get_asset_tools()

def import_task(filename, name, options=None):
    task = unreal.AssetImportTask()
    task.filename = str(SOURCE / filename)
    task.destination_path = DEST
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    if options:
        task.options = options
    assets.import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('Import failed: ' + filename)
    return unreal.load_asset(DEST + '/' + name)

opts = unreal.FbxImportUI()
opts.automated_import_should_detect_type = False
opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
opts.import_as_skeletal = True
opts.import_mesh = True
opts.import_animations = False
opts.import_materials = False
opts.import_textures = False
opts.skeleton=unreal.load_asset('/Game/PrototypeAssets/GhostMeshy/SK_SmilingCaretaker_Skeleton')
mesh = import_task('SK_CinderLocks.fbx', 'SK_CinderLocks', opts)
if not isinstance(mesh, unreal.SkeletalMesh):
    raise RuntimeError('Missing caretaker skeletal mesh')
skeleton = mesh.get_editor_property('skeleton')
lib=unreal.MaterialEditingLibrary
base=unreal.load_asset(DEST+'/M_Cinder')
mat=unreal.load_asset(DEST+'/M_CinderLocks') or assets.create_asset('M_CinderLocks',DEST,unreal.Material,unreal.MaterialFactoryNew())
lib.delete_all_material_expressions(mat)
lib.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
color=lib.create_material_expression(mat,unreal.MaterialExpressionConstant3Vector)
color.set_editor_property('constant',unreal.LinearColor(.012,.008,.006,1))
lib.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
rough=lib.create_material_expression(mat,unreal.MaterialExpressionConstant)
rough.set_editor_property('r',.58)
lib.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
lib.recompile_material(mat)
slots=mesh.get_editor_property('materials')
names=[str(s.get_editor_property('material_slot_name')) for s in slots]
if len(slots)!=2 or sum('Locks' in name for name in names)!=1:raise RuntimeError(repr(names))
for i,name in enumerate(names):
 slot=slots[i];slot.set_editor_property('material_interface',mat if 'Locks' in name else base);slots[i]=slot
mesh.set_editor_property('materials',slots)
unreal.EditorAssetLibrary.save_loaded_asset(mat)
unreal.EditorAssetLibrary.save_loaded_asset(mesh)
unreal.log('CINDER_COMPLETE '+repr(names))

