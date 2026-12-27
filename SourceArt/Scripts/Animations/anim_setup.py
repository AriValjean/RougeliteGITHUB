"""Runs the three animation scripts in order: import_anims.py (FBX to clip), make_montages.py (clip to montage), place_notifies.py (markers on the montage).

Run INSIDE Unreal, in the Cmd box at the bottom of the editor:  py "<project folder>/SourceArt/Scripts/Animations/anim_setup.py"
What to do is in imports.json, montages.json and notifies.json. Safe to run again: everything that already exists is skipped.
"""
import os
import runpy

HERE = os.path.dirname(os.path.abspath(__file__))
for script in ('import_anims.py', 'make_montages.py', 'place_notifies.py'):
    runpy.run_path(os.path.join(HERE, script), run_name='__main__')
