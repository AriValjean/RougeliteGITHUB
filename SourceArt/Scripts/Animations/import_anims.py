"""Imports animation FBX files onto the player skeleton, like dragging them into the Content Browser. Runs INSIDE Unreal, not in a terminal.

Run: anim_setup.py runs this first. On its own, in the Cmd box:  py "<project folder>/SourceArt/Scripts/Animations/import_anims.py"
What to import: imports.json (same folder), "new clip path": "FBX path inside the project folder".
Safe to run again: a clip that already exists is skipped, never replaced (add "reimport": true to the entry to update it from its FBX).
Melee clips ("_Melee_" in the name) get Enable Root Motion, so the character really moves and the camera follows; "root_motion": true or false in the entry decides otherwise.
Results: Output Log, lines with "import_anims".
"""
import json, os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
SKELETON = '/Game/Characters/Playable_Characters/Meshes/SK_Mannequin'
EAL = unreal.EditorAssetLibrary


def run_import(path, fbx, skeleton, root_motion):
    folder, name = path.rsplit('/', 1)
    ui = unreal.FbxImportUI()
    ui.set_editor_property('automated_import_should_detect_type', False)
    ui.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_ANIMATION)
    ui.set_editor_property('import_mesh', False)
    ui.set_editor_property('import_as_skeletal', False)
    ui.set_editor_property('import_animations', True)
    ui.set_editor_property('import_materials', False)
    ui.set_editor_property('import_textures', False)
    ui.set_editor_property('skeleton', skeleton)
    task = unreal.AssetImportTask()
    for key, value in dict(filename=fbx, destination_path=folder, destination_name=name, options=ui, automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(key, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    made = [str(p).split('.')[0] for p in task.get_editor_property('imported_object_paths')]
    clips = [p for p in made if isinstance(unreal.load_asset(p), unreal.AnimSequence)]
    if len(clips) != 1:
        unreal.log_error('import_anims: expected one clip from %s, got %s' % (fbx, made))
        return
    if clips[0] != path and not EAL.rename_asset(clips[0], path):      # Unreal can add a suffix to the name
        unreal.log_error('import_anims: %s could not be renamed to %s' % (clips[0], path))
        return
    clip = unreal.load_asset(path)
    clip.set_editor_property('enable_root_motion', root_motion)
    saved = EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log('import_anims: %s done, %.3f s, root motion %s, skeleton %s, saved: %s' % (path, clip.get_play_length(), clip.get_editor_property('enable_root_motion'), clip.get_editor_property('skeleton').get_path_name(), saved))


def main():
    with open(os.path.join(HERE, 'imports.json'), encoding='utf-8') as f:
        todo = json.load(f)
    todo = {p: v if isinstance(v, dict) else {'fbx': v} for p, v in todo.items()}
    skeleton = unreal.load_asset(SKELETON)
    bad = [] if skeleton else ['skeleton not found: ' + SKELETON]
    bad += ['FBX not found: ' + v['fbx'] for v in todo.values() if not os.path.isfile(os.path.join(ROOT, v['fbx']))]
    if bad:
        for b in bad:
            unreal.log_error('import_anims: ' + b)
        unreal.log_error('import_anims: nothing was imported')
        return
    for path, v in todo.items():
        if EAL.does_asset_exist(path) and not v.get('reimport'):
            unreal.log('import_anims: skipped %s, it already exists' % path)
            continue
        run_import(path, os.path.join(ROOT, v['fbx']), skeleton, v.get('root_motion', '_Melee_' in path))


main()
