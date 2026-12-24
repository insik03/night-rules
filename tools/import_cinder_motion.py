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

skeleton=unreal.load_asset('/Game/PrototypeAssets/GhostMeshy/SK_SmilingCaretaker_Skeleton')
for name in ('A_CinderWalk','A_CinderRun','A_CinderChairRun'):
    options = unreal.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
    options.import_mesh = False
    options.import_animations = True
    options.import_materials = False
    options.import_textures = False
    options.skeleton = skeleton
    options.override_animation_name = name
    clip = import_task(name + '.fbx', name, options)
    if not isinstance(clip, unreal.AnimSequence) or clip.get_editor_property('sequence_length') <= .1:
        raise RuntimeError('Missing animation: ' + name)

    unreal.log('SWAY_IMPORTED '+clip.get_path_name()+' '+str(clip.get_editor_property('sequence_length')))
