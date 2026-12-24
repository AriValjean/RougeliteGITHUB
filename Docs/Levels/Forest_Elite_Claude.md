# Forest_Elite_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_Elite_Claude`
**Status:** blockout, built on 2026-12-21 with the shared LevelKit. No preview artifact (user's choice). Made as a copy of
Forest_ClaudeTest2 (no World Partition) with all of its room content removed.
**Type:** elite room of the surface Forest, "The Spore Hollow". Replaces `Forest_EliteRoom1` (the original World Partition
map, encounter "Cthulu"). The DT_RoomsCPP row `Forest_Elite1` still points at the old map until the user approves this one.
**Theme:** a mushroom forest (user's request): large mushroom colonies on the ground and on the trees.
**Landmark and view feature:** the Mother Cap, a giant mushroom about 30 m tall with a 15 m cap, just beyond the far-left
wall at (45, -25). The backdrop cliffs leave a gap so it is visible from the whole arena.
**Generator:** `SourceArt/Scripts/Rooms/Forest_Elite_Claude.py` (layout data and the mushroom meshes in `extra_meshes`),
built with `SourceArt/Scripts/LevelKit/` (see `Rooms/README.md`).
**Playtest result:** not played yet.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_Elite_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads (actor `Landscape_0`) |
| Import values | Location 0, 0, 0; Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m |
| Check | 12 traces after import, all within 1 cm of the generator |
| Material | `M_Blockout_ShroomGround` with `/Game/Blockout/Shroom/T_Shroom_Ground`: darker, bluer grass, lilac and cream specks instead of yellow flowers, dark loam beyond the walls, worn dirt paths |

## Layout

Angles and sides as in `Docs/Levels/README.md`: the player enters from -X, +Y is the player's right.

| Area | Height | Where |
| --- | --- | --- |
| Main floor | -0.9 to +1.3 m, rolling (95% under 5 degrees) | Round clearing about 62 m across (superellipse power 3, "radius" 31 m) |
| Entrance terrace | +3.0 m | x -46..-30, y -6..6. Ramp 8 m wide down to x -21, 18 degrees |
| Root mound A (raised) | +3.6 m | Left far, x 12..22, y -24..-14. Ramps 7 m wide toward the center (to x 5) and toward the middle (to y -6), about 27 degrees |
| Root mound B (raised) | +3.8 m | Left near, x -22..-12, y -24..-14. Ramps 7 m wide to x -5 and to y -6, about 28 degrees |
| Spore bog (low) | Bed -2.8 m | Right side, bowl centered at (10, 16): flat murky water 13 m across, gentle sides (26 degrees) all round, about 25 m across in total |
| Side pocket (secret) | -0.5 m | (19, 31), 12 x 7 m, reached past the bog. Holds a fairy ring of 16 lilac mushrooms |

Raised areas are about 9% of the floor. The largest drop inside the walls is 3.5 m. Walk check: PASS, 99.2% of the
playable area reachable from the player start with a 30 degree limit; all exits, portals, mounds, bog and pocket reached.

**Exits:** three, all with the standard 6 x 5 m doorway. Each passage bends so the player leaves facing +X.

| Exit | Doorway | Style | Portal |
| --- | --- | --- | --- |
| A, far | (30.5, -4) | Stone arch | BP_BasePortal_ExitA_Far at (56, 2), Portal Index 0 |
| B, left | (2, -30.5), between the two mounds | Root arch | BP_BasePortal_ExitB_Left at (31, -43), Portal Index 1 |
| C, right | (-2, 30.5), past the bog | Root arch | BP_BasePortal_ExitC_Right at (31, 43), Portal Index 2 |

**Paths (redone 2026-12-21, after the user rejected a straight cross through the middle):** desire lines that pass
the kit's path check. The main trail drifts across the entrance ramp, swings round the rock, threads between the indigo
giant and the elite, and wanders past the rust giant to exit A, narrowing from 2 m to 1.3 m. Exit C forks off early at
(-15, 1) and curls round the west rim of the bog; exit B forks 13 m later at (-3, -4) and weaves between the rock and the
two mound ramps. A faint trail forks at (12, -3.6) up mound A's north ramp, the view of the Mother Cap. Longest straight
stretch inside the arena: 11.2 m; all three junctions are Y-forks of 39 to 57 degrees.

**Cover (solid):** three giant mushrooms on the floor, with solid stems and no collision on the caps: violet at (-11, 10), 8 m;
indigo at (7, -9), 7.5 m; rust at (22, 6), 8.6 m. Caps are 4.2 to 5 m across, and their lowest edge is above 7 m. Three
rocks, 2.9 to 3 m tall: (-6, -10), (26, -11), (-20, 18).

## Imported models

Models are in `/Game/Blockout/Shroom`; source files in `SourceArt/Meshes/Shroom/*.fbx`. All are placed at 0, 0, 0 and
use `M_Blockout_VertexColor`.

| Model | What it is | Collision |
| --- | --- | --- |
| SM_Shroom_Edge, _Rocks, _Gates, _Cliffs | Kit pieces: rock faces on height steps, cover rocks, doorways, backdrop cliffs | Exact shape (Cliffs: none) |
| SM_Shroom_ShroomStems | Stems of the three giant arena mushrooms | Exact shape |
| SM_Shroom_ShroomCaps | Their caps, with pale spots | None |
| SM_Shroom_MotherCap | The landmark: stem with a skirt ring, shelf fungi spiralling up, mycelium toes, nine smaller mushrooms at its foot | Exact shape (outside the walls) |
| SM_Shroom_ShroomForest | 55 giant mushrooms (6 to 15 m) between the trees of the forest ring, shelf fungi and small clusters on about 45% of the trees | None |
| SM_Shroom_ShroomColonies | 75 clusters of small mushrooms (0.3 to 1.1 m) along the walls, around the giant stems, on the bog rim and at the mound bases, plus the fairy ring | None |
| SM_Shroom_Water | Murky green bog water, walkable | None |
| SM_Shroom_Bushes, _Backdrop, _FarPines, _Walls | Kit pieces | None (Walls: Pawn only, hidden) |

Trees: 164 Lake trees (`/Game/Blockout/Lake/SM_Lake_*`) from `Rooms/Forest_Elite_Claude/trees.json`.

**Colors:** caps in violet, indigo, lilac and rust with cream stems. The room uses no red (enemy danger), hot pink
(exploding plants), gold (rewards), cyan (exits) or glowing white (health shards). New kit key `MESH_COLORS` makes the bog
water murky green instead of the kit's cyan water.

## Gameplay actors

| Part | Details |
| --- | --- |
| Player start | (-32.5, 0) on the entrance terrace, facing +X |
| Room director | (-41, -4) |
| Elite stand-in | Elite_EnemyTest at (6, 0), facing the entrance (folder Gameplay/Elite). Same stand-in as the old room |
| Spawn points (12) | Both mound tops, (-24, 10), (-22, -8), (-6, -26), (10, -27), (26, -12), (27, 8), (20, -2), bog center (10, 16), (-12, 24), (14, 26) |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A` to `ExitSymbol_C`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Nav mesh bounds | Center (6.7, -0.1, 3.5) m, size 107 x 95 x 17 m. The nav mesh must be rebuilt in the editor (Build → Build Paths) |
| Lighting | Unchanged from Forest_ClaudeTest2 (sun, sky, fog, cloud in the Lighting folder) |

## Sightlines from the entrance (traced from the player start eye, walls off)

Exits A and B, both mound tops, the bog and the Mother Cap are clear. Exit C's doorway and its top are clear; the trace to
the symbol point hits the root arch 1 m short of it.

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Elite rooms (no rule of their own) | Built to the combat room rules (user's decision, 2026-12-21), like Forest_CaveElite_Claude |
| About 60 m, round clearing, open center | 62 m, center kept open; cover near the edges |
| Three height levels, ramps at least 4 m wide and at most about 30 degrees | Yes; ramps 7 to 8 m wide, steepest about 28 degrees |
| Drops inside the floor 4 m at most | 3.5 m |
| Nothing overhead below 6 m | Lowest cap edge above 7 m |
| Solid objects at least 2.5 m tall, gaps about 6 m and never under 4 | Yes |
| One clear 30 m sightline | Entrance to exit A along the path, about 60 m |
| One to three exits, usually on different sides | Three: far, left, right |
| Unique landmark and view feature | The Mother Cap (no other Forest room uses a giant mushroom) |
| Water walkable or blocked | Walkable bog |
| 10 to 14 spawn points on every side and on raised areas | 12, including both mounds and the bog |
| No World Partition, no Level Blueprint logic | Yes (copy of a non-WP map) |

## Guesses

- The look of the mushroom forest, the colors, sizes and amount of mushrooms.
- The fairy ring as the clue for the secret, and the pocket past the bog.
- That an elite fight wants a round arena with the bog and mounds as the height levels.
- The Mother Cap as the elite's home; the elite itself ("Cthulu") is not designed.

## Open points

- The user must approve the room; then point DT_RoomsCPP row `Forest_Elite1` at this map. The old map stays until the user deletes it.
- Rebuild and check the nav mesh (P in the viewport), then playtest with all four classes.
- The mushrooms don't glow yet: glowing caps (soft violet) are for the art pass, not white or cyan.
- The Mother Cap's skirt is a thin ring for now.
- The secret has no reward yet.
