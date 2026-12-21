"""LevelKit entry point. One room = one file in SourceArt/Scripts/Rooms/<Map>.py (see Rooms/README.md).

Ground (heightmap, ground texture, walls, editor manifest) and checks, with Blender's Python (it has numpy):
  "C:/Program Files/Blender Foundation/Blender 5.2/5.2/python/bin/python.exe" build.py <Map> ground
  "C:/Program Files/Blender Foundation/Blender 5.2/5.2/python/bin/python.exe" build.py <Map> check

Meshes (run ground first), in Blender:
  "C:/Program Files/Blender Foundation/Blender 5.2/blender.exe" -b --factory-startup --python build.py -- <Map> meshes [jobs]
  jobs (comma list, default all): edge,rocks,trees,extra,bridge,gates,water,bushes,backdrop,walls,cliffs
  add trees_new to (re)generate the forest tree spots in Rooms/<Map>/trees.json (moves every tree!).
  Note: the random sequence depends on which jobs run, so a partial run gives different rocks/bushes than a full run.

Then in Unreal: send LevelKit/editor_build.py to ProgrammaticToolset.execute_tool_script (set MAP and STEPS first).
"""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import kit_ground as KG  # noqa: E402

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
if len(argv) < 2:
    raise SystemExit(__doc__)
room_name, step = argv[0], argv[1]
cfg = KG.load_room(room_name)

if step == "ground":
    KG.build_ground(cfg)
elif step == "check":
    import kit_check
    kit_check.walk_check(cfg)
elif step == "meshes":
    import kit_meshes as KM
    KM.init(cfg, KG.Ground(cfg))
    jobs = argv[2].split(",") if len(argv) > 2 else None
    KM.build(jobs)
    if jobs and "trees_new" in jobs:          # refresh the manifest so the editor sees the new trees
        import json
        walls = json.load(open(os.path.join(KG.saved_dir(), cfg.MAP + "_walls.json")))["walls"]
        KG.write_manifest(cfg, KG.Ground(cfg), walls)
else:
    raise SystemExit("unknown step " + step)
