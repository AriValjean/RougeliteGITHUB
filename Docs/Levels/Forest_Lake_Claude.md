# Forest_Lake_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_Lake_Claude`
**Status:** blockout. Built on 2026-12-19 from the Basic template, no World Partition. Landscape imported and nav mesh built on 2026-12-20.
**Type:** combat room, rocks and trees (Forest's only one), two exits.
**Landmark:** a snowy mountain peak across a large blue lake, ahead and to the left of the entrance.
**Look:** a grassy hillside with tall pines and grey boulders above the lake. No flowers (removed at the user's request).
**Preview:** the approved 3D model is the artifact "Forest room: Mountain Lake, version 2" (https://claude.ai/artifact/WSJ3sZoibjiCFvpLQENDMp).
Version 1 (60 m, three exits, flowers) was not built.
**Playtest result:** not played by hand yet. Play In Editor test on 2026-12-20: eight slimes, placed on the shelf, both ends of the
bench, the beach, the overlook, the far side and in both exit passages, all reached the player at the entrance.

User decisions for this room: the lake and the mountains are only a backdrop and the player never touches the water; both
exits lead back into the forest, never toward the lake; the third dirt path goes down to the water, as if people swim
there, and is not linked to the forest trail exit.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_Lake_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Material | `M_Blockout_LakeGround`: one color picture (`/Game/Blockout/Lake/T_Lake_Ground`) stretched over the whole ground. A stand-in until real ground painting in the art pass |
| Generator | Python script (kept outside the project). Checked with 503 traces after import: 489 hit the ground within 6 cm of the plan, 14 hit rocks |

## Layout

The lake fills the left side (-Y) and the far left. The forest is on the right (+Y), behind, and on the far side.

| Area | Height | Where |
| --- | --- | --- |
| Grassy slope (main floor) | -1.2 to +1.2 m | Circle about 70 m across, tilting gently down toward the lake |
| Lakeside bench (low) | -2.8 to -3.5 m | Far left, along the lake, about 16% of the floor. Two grassy ramps, 7 and 8 m wide, centered at about (-1, -13) and (25, -6) |
| Forest shelf (raised) | +3.3 to +3.5 m | Right side, about 17% of the floor. Two grassy ramps, each about 8 m wide, centered at about (-13, 10) and (12, 18) |
| Overlook | About 0 m | Left, around (-17, -27): the main floor runs up to the lake edge |
| Beach | -3.1 m down to -5.2 m | x 5..13, y -41..-31, a 14 degree sand slope. The player stops about 1.5 m before the water |
| Lake surface | -5.6 m | Outside the walls everywhere |
| Entrance terrace | +3.2 m | x -49..-37, y -6..6. Ramp 8 m wide down to x -28.5 |
| Exit A, forest trail | Doorway +0.3 m | Far side (36, 17.5). Passage turns right, away from the lake, then ends at x 52, y 26.5 |
| Exit B, upper woods | Doorway +3.4 m | Right side (2.5, 36), from the shelf. Passage turns toward +X and ends at x 52, y 46.5 |
| Dirt paths | Painted only | Entrance to Exit A, a branch to Exit B, and a branch to the beach |

Ramps are 17 to 25 degrees. The exits are 38 m apart, on different sides, and 3.1 m apart in height.

## Shapes placed on the Landscape

Imported meshes in `/Game/Blockout/Lake/` (source files in `SourceArt/Meshes/Lake/`), all placed at 0, 0, 0 except the trees.

| Part | Details |
| --- | --- |
| Cover | 6 boulders, 3.2 to 3.6 m tall (SM_Lake_Rock), at (-20, -11.5), (-9.5, -24), (0, -2.5), (9.5, -9), (14, 3), (14, -24); 6 big pines at (-10.5, -6), (-23, 11.5), (-2, 12), (25.5, 6), (-6.5, 22.5), (9.5, 26). Pine trunks are solid (SM_Lake_PineTrunks); the branches start about 6 m up and have no collision (SM_Lake_PineCrowns) |
| Edge rocks | SM_Lake_Edge: rock faces on the steps, low rocks along the lake, taller rocks at the foot of the woods. Solid. Folder Blockout/Rock |
| Water | SM_Lake_Water, opaque, no collision. Folder Blockout/Water |
| Forest | 292 trees in four shapes, plus SM_Lake_Bushes. No collision (all outside the walls). Folder Blockout/Trees |
| Backdrop | SM_Lake_Mountains (reaches 740 m out, peak 263 m high) and SM_Lake_FarPines (6,500 simple pines in one mesh). No collision, no shadows |
| Doorways | SM_Lake_Logs: pine log gates, 6 x 5 m, at the entrance and both exits, plus dead trees on the bluff |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A`, `ExitSymbol_B`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Invisible walls | 86 BlockingVolumes, 20 m tall, traced around the playable area. Block Pawn only. Folder Gameplay/InvisibleWalls |
| Materials | `/Game/Blockout/Materials/`: M_Blockout_VertexColor, plus new M_Blockout_LakeGround and M_Blockout_LakeWater |

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-46.5, 0), facing +X |
| Room director | (-46, -4) |
| Arena trigger | BP_ArenaTrigger at (-29, 0), 6 m deep, 90 m wide: the waves start when the player walks through it |
| Spawn points | 13 BP_SpawnPoint: 10 Ground (3 of them on the bench) and 3 Ledge (on the forest shelf) |
| Portal Exit A | BP_BasePortal_ExitA_ForestTrail at (49, 26.5), yaw 90, Portal Index 0 |
| Portal Exit B | BP_BasePortal_ExitB_UpperWoods at (49, 46.5), yaw 90, Portal Index 1 |
| Nav mesh bounds | x -51..54, y -44..53, z -6.5..8.5 |
| Lighting | Template sky, sun, fog, clouds and sky sphere in the Lighting folder, plus an unbound PostProcessVolume that lowers Exposure Compensation to 0.4 (the default made rocks and grass look washed out) |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Arena about 60 m across | **About 70 m** (about 3,900 m2), an exception for this room only, decided by the user on 2026-12-20. 60 m stays the baseline |
| Rocks and trees: 10 to 14 solid objects, at least 2.5 m tall | 12 |
| Gaps of 6 m, never under 4 m | At least 7.4 m between cover, 5.3 m to the wall |
| One clear 30 m sightline | Yes |
| Three height levels, 2 to 4 m apart | Yes. The beach is the one exception, at about 5 m below the main floor |
| Ramps at least 4 m wide and about 30 degrees at most | Yes: 7 to 8 m wide, 25 degrees at most |
| Nothing overhead below 6 m | Pine branches start at about 6 m |
| Exits on different sides, passages bend to the same direction | Far and right; both leave facing +X |
| Water walkable or blocked | Blocked by the invisible walls |
| 10 to 14 spawn points on all sides | 13 |
| No World Partition; lighting grouped | Yes |

## Guesses

- 70 m keeps fights at a good pace. Melee enemies need about 15 seconds to cross it.
- The bigger size does not make the Warrior spend too long chasing.
- Spawn point positions.

## Open points

- Listed in DT_RoomsCPP since 2026-12-24 (commit `00bc8282`), so runs can pick it.
- Only slimes were tested. The invisible wall at the beach has not been tried with the player.
- Main chest spots, health shard spots and secret spots are not placed yet. The beach is a good candidate for one.
- Trees are separate actors; turn them into foliage in the art pass.

**Combat test (2026-12-22):** Tested automatically on 2026-12-22 (nav mesh built, every spawn point reaches the arena, all Forest enemy types fight without getting stuck). Not yet playtested by hand.
