# Room files (LevelKit)

One room = one Python file here (`<Map>.py`) with only its layout data, plus a folder `<Map>/` with `trees.json`
(forest tree spots, kept so rebuilds never move trees). The shared code is in `../LevelKit/`.
Example: `Forest_ClaudeTest2.py`.

## Workflow for a new room or a rebuild

1. Copy an existing room file, rename it to the map name, change `MAP`, `LEVEL`, `PREFIX` and the layout.
2. `build.py <Map> ground` (Blender's Python): heightmap, ground texture, walls, probes, editor manifest.
3. `build.py <Map> check`: walk test and path check. Fix the layout until both say PASS (the path check names every
   straight run and bad junction with its position).
4. The user imports the heightmap (Landscape mode, Manage, Import from File; 127 x 127, location 0, 0, 0, scale 100).
5. The first time, `blender ... build.py -- <Map> meshes trees_new` (writes only the tree spots), then `... meshes`
   (all meshes; it reads the tree spots). Later just `meshes`.
6. In Unreal, with the map open: send `LevelKit/editor_build.py` with STEPS
   `ground, meshes, walls, trees, actors, symbols, sight, save` (ground only the first time).
7. Two captures (overview, entrance view), then the level doc, then commit.

Commands are at the top of `LevelKit/build.py`.

Two warnings from building Forest_CaveExit_Claude: step `save` of `editor_build.py` saves EVERY unsaved asset in the editor, also the
user's, so save the room's assets by name instead. And the ground material is in `/Game/Blockout/Materials`, not in the room's folder.

**Automatic fight in a map that isn't in the list of `Tests/RoomFightTests.cpp`:** run the test of a listed room and add a package
redirect to the command line; no project file changes. The report names the listed room, but the log shows the real map:
`-ini:Engine:[CoreRedirects]:+PackageRedirects=(OldName="/Game/Levels/Stages/Forest_1/Forest_Marsh_Claude",NewName="/Game/Levels/Stages/Forest_1/<Map>")`

## Keys

| Key | Meaning |
| --- | --- |
| MAP, LEVEL, PREFIX | Map name, level path, short name for assets (SM_<PREFIX>_*, /Game/Blockout/<PREFIX>) |
| ARENA | Fighting floor: superellipse `r` (about 30 for 60 m), `power` (2 circle, 4 rounded square), `c` center |
| RIM | Rise behind the walls: `height` (default 7 m) |
| rim_scale(x, y) | Optional function, 0 to 1: lowers the rise where a cliff mesh of the room replaces it |
| ARENA `ry` | Optional half width on Y, for an oblong arena |
| floor(x, y) | Rolling main floor height (numpy); keep within about -1..1.3 m |
| TERRACE, ENTRANCE_RAMP | Optional raised entrance (not every room: starting heights must vary, user rule 2026-12-25): center, half size, top; ramp from, to, width |
| OUTCROPS | Raised areas: center, half size, top, ramps (from top edge to floor) |
| BASINS | Sunken areas: center `c`, half size `h`, `bed`, `steep`, corner `r`, `ramps` (from floor edge to bed) |
| LANE_Z | Heights along a passage (one per lane point), for exits that start high or low |
| RAMP_W | Outcrop ramp width (rule: 4 m or more) |
| STREAMS | Low area: points, bed, half width, steep bank slope, gentle banks `(x, side)`, where it leaves the room |
| POOLS | Round low pools: center, radius, bed, rim_bed (the stream bed it joins), steep (bank slope), wobble (m, wavy shoreline instead of a circle) |
| WATER_LEVEL | One flat water level for the whole room `dict(z, radius, cell)`: every dip below z fills with water, plus open water out to the backdrop; replaces the per-stream and per-pool water strips. Trees and bushes stay out of it |
| OPEN_WATER | Lakes beyond the walls: `pts` (one point = circle), `r`, `bed`, `steep`, `shallow`. Cuts the rim down to a lake bed; inside the walls it only makes walkable shallows. Open the CLIFFS there |
| POCKETS | Side pockets: center, half size |
| LANES, LANE_HALF | Exit passages, doorway first and portal spot last; they must end facing +X |
| PATHS | Worn dirt paths: `(points, width)` or `(points, width at start, width at end)`. Desire lines, never a cross: staggered Y-forks (a branch starts on another path's points), bends around cover and height, open grass center. Must pass the PATH CHECK |
| DOORS | entrance/A/B/C: position, yaw (walking direction), style stone, stone_closed, roots |
| COVER_ROCKS, BIG_TREES | Solid cover: (x, y, height) and (x, y) |
| BRIDGES | Arched bridges along +Y at x (optional yaw, mid, arch_half) |
| WATERFALLS | pool index, lip height, dir (0 = cliff on the pool's +Y side) |
| CLIFFS | Backdrop cliffs: level outside the walls, height range, open circles, stream gorges |
| TREES, TREE_CLEAR | Forest spot rules; boxes cleared of trees after placement |
| BUSH_CLEAR | Boxes (x0, x1, y0, y1) without edge bushes |
| DOORS style `none` | No gate: the room file models that doorway in `extra_meshes` |
| GROUND_COLORS, MESH_COLORS | Optional palette overrides (hex) for the ground texture (kit_ground.GROUND_COLORS) and the meshes (kit_meshes.C), e.g. murky water |
| paint_extra(x, y, h, col, noise, hexc) | Optional function: gets the finished ground colors and returns them changed, e.g. bare rock on a cave floor (Forest_CaveExit_Claude). Colors are 0 to 255; `hexc("#6d6a78")` turns a hex color into those |
| MESH_BLUEPRINTS | Mesh short name to Blueprint: places that Blueprint with the mesh in its `<Name>Mesh` component (BP_CaveRockfall) |
| SYMBOL_POS | Exit letter to x, y, z: puts an exit symbol there instead of over its doorway |
| EXTRA_MESHES, extra_meshes(K) | Room-specific meshes (landmarks), built with the kit helpers |
| SPAWNS, PLAYER_START, DIRECTOR, PORTALS | Gameplay actors; PORTALS maps exit to the portal actor's object name and label |
| ACTORS | Optional overrides of actor object names (defaults: PlayerStart_0, BP_RoomDirector_C_0, ...) |
| PROBES, WALK_TARGETS, SIGHTLINES | Checks: heights to print, places that must be reachable, lines of sight from the start |

## Known limits

- `trace_world` (sightlines, probes) tests visible geometry, not collision: it stops on water surfaces, leaves and
  invisible walls whatever their collision settings.

- A partial mesh run (some jobs only) uses a different random sequence, so rocks and bushes come out different from
  a full run. Do full runs before committing.
- Only the steps actors, symbols, sight and save of `editor_build.py` were tested live on 2026-12-21; ground, meshes,
  walls and trees use the calls proven on ClaudeTest2 but were not run as part of this script yet.
