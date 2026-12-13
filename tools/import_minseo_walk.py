"""Import locomotion only. Reuse the installed resident skeleton."""
import unreal
from pathlib import Path
folder=Path(__file__).resolve().parents[1]/'Art/Characters/Residents-Tripo-v1/models/minseo/Unreal'
dest='/Game/PrototypeAssets/ResidentsV1/Minseo'
skeleton=unreal.load_asset(dest+'/SK_Minseo').get_editor_property('skeleton')
for name,frames in [('A_Minseo_Walk',26),('A_Minseo_Descend',34)]:
    opts=unreal.FbxImportUI();opts.automated_import_should_detect_type=False
    opts.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION
    opts.import_mesh=False;opts.import_animations=True;opts.import_materials=False;opts.import_textures=False
    opts.skeleton=skeleton;opts.override_animation_name=name
    task=unreal.AssetImportTask();task.filename=str(folder/(name+'.fbx'))
    task.destination_path=dest;task.destination_name=name;task.automated=True
    task.replace_existing=True;task.save=True;task.options=opts
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    clip=unreal.load_asset(dest+'/'+name)
    if not task.imported_object_paths or not isinstance(clip,unreal.AnimSequence):raise RuntimeError(name)
    duration=clip.get_editor_property('sequence_length')
    unreal.log(f'NR_WALK {name} {duration}')
    if abs(duration-frames/30)>.04:raise RuntimeError(name)
