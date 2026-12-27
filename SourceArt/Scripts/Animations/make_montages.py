"""Creates animation montages from animation clips, like right-click > Create > Create AnimMontage. Runs INSIDE Unreal, not in a terminal.

Run: in the Cmd box at the bottom of the editor:  py "<project folder>/SourceArt/Scripts/Animations/make_montages.py"
What to make: montages.json (same folder), "new montage path": "clip path". Slot, blend times and the weapon table are set afterwards.
Safe to run again: a montage that already exists is skipped, never replaced. The whole list is checked before anything is made.
Why not copy an old montage: a copy keeps the old length and cuts the new clip short.
Results: Output Log, lines with "make_montages".
"""
import json, os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
EAL = unreal.EditorAssetLibrary


def main():
    with open(os.path.join(HERE, 'montages.json'), encoding='utf-8') as f:
        todo = json.load(f)
    clips, bad = {}, []
    for path, clip in todo.items():
        clips[path] = unreal.load_asset(clip) if EAL.does_asset_exist(clip) else None
        if not isinstance(clips[path], unreal.AnimSequence):
            bad.append('%s: clip %s not found' % (path, clip))
    if bad:
        for b in bad:
            unreal.log_error('make_montages: ' + b)
        unreal.log_error('make_montages: nothing was made')
        return
    for path, clip in clips.items():
        if EAL.does_asset_exist(path):
            unreal.log('make_montages: skipped %s, it already exists' % path)
            continue
        folder, name = path.rsplit('/', 1)
        factory = unreal.AnimMontageFactory()
        factory.set_editor_property('target_skeleton', clip.get_editor_property('skeleton'))
        factory.set_editor_property('source_animation', clip)
        montage = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.AnimMontage, factory)
        if not montage:
            unreal.log_error('make_montages: Unreal did not create %s' % path)
            continue
        saved = EAL.save_asset(path, only_if_is_dirty=False)
        unreal.log('make_montages: %s made, %.3f s (clip %.3f s), saved: %s' % (path, montage.get_play_length(), clip.get_play_length(), saved))


main()
