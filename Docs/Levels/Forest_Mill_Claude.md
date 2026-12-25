# Forest_Mill_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_Mill_Claude`
**Status:** blockout. Built on 2026-12-19 from the Basic template, no World Partition. Landscape imported and nav mesh built the same day.
**Type:** combat room, wide clearing (Forest's third), three exits.
**Landmark:** a ruined, roofless brick mill with a tower about 20 m tall. The player fights in it and leaves through its arch.
**Look:** a flat rocky plain of pale stone slabs with a thin layer of water resting on it, cut by a shallow river.
**Preview:** the approved 3D model is the artifact "Forest room: Ruined Mill" (https://claude.ai/artifact/VGyrjfhi3oTh6T75kJbxjr).
**Playtest result:** not played by hand yet. Play In Editor test on 2026-12-19: slimes placed on the mill floor, the outcrop, both ends
of the river bed, behind the mill and on the plain all reached the player at the entrance.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_Mill_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Material | `M_Blockout_MillGround`: one color picture (`/Game/Blockout/Mill/T_Mill_Ground`) stretched over the whole ground. A stand-in until real ground painting in the art pass |
| Generator | Python script (kept outside the project). Checked with 388 traces after import: 218 hit the ground within 6 cm of the plan, 150 hit a slab or step at most 35 cm above it, 20 hit rocks or mill walls |

## Layout

| Area | Height | Where |
| --- | --- | --- |
| Rocky plain (main floor) | -0.9 to +0.9 m | Circle 60 m across. Shallow water on about 45% of it, 0.5 m at the deepest |
| River bed | -2.4 m | Crosses the floor along Y at about x 7, about 20% of the floor. Four gentle banks, two on each side |
| Mill floor | +3 m | x 20..32, y -17..1. Ramps 6 and 7 m wide at (13..20, -10..-4) and behind at (23..29, -24..-17) |
| Rock outcrop | +3 m | Left of the river on the player's right, x -17..-7, y 17..25. Two ramps, 6 m wide |
| Entrance terrace | +2.6 m | x -44..-32, y -6..6. Ramp 8 m wide down to x -24.5 |
| Exit A, mill | Doorway +0.3 m | Arch under the tower (20, 5.5). Passage runs straight on to x 46 |
| Exit B, woods | Doorway +2.6 m | Left side (-8, -30). Passage turns toward +X and ends at x 0, y -43.5 |
| Exit C, downstream | Doorway -2.0 m | Right side (16, 28.4), from the river bed. Passage turns toward +X and ends at x 45, y 37.5 |
| Worn path | Pale dry stone | Entrance, then splits toward each exit |

Ramps are 16 to 22 degrees; the steepest river bank is 24 degrees. Exits are 45 m (A to B), 23 m (A to C) and 63 m
(B to C) apart. A and C are on different sides and 2.3 m apart in height.

## Shapes placed on the Landscape

Imported meshes in `/Game/Blockout/Mill/` (source files in `SourceArt/Meshes/Mill/`), all placed at 0, 0, 0 except the trees.

| Part | Details |
| --- | --- |
| Mill | SM_Mill_Walls and _Trim (solid), _Bricks and _Ivy (no collision). Includes a second, smaller ruin as scenery at x 24..32, y -38..-29. Folder Blockout/Mill |
| Rock | SM_Mill_Rock (edge cliffs, outcrop, river sides, three cover rocks at (-17, -15), (-20, 8.5) and (0, -19)) and _Slabs (135 flat slabs, at most 0.3 m high). Solid. Folder Blockout/Rock |
| Water | SM_Mill_Water, see-through, no collision. Folder Blockout/Water |
| Forest | 331 trees in four shapes, plus SM_Mill_Bushes. No collision (all outside the walls). Folder Blockout/Trees |
| Backdrop | SM_Mill_Hills, three rings of hills. No collision |
| Doorways | 6 x 5 m: entrance at x -44, Exit B at y -30, Exit C at y 28.4. Exit A is the mill arch, 6 m wide and about 5.5 m tall |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A` to `ExitSymbol_C`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Invisible walls | 68 BlockingVolumes, 16 m tall, traced around the playable area. Block Pawn only. Folder Gameplay/InvisibleWalls |
| Materials | `/Game/Blockout/Materials/`: M_Blockout_VertexColor, plus new M_Blockout_MillGround and M_Blockout_ShallowWater |

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-41.5, 0), facing +X |
| Room director | (-41, -4) |
| Arena trigger | BP_ArenaTrigger at (-24, 0), 6 m deep, 90 m wide: the waves start when the player walks through it |
| Spawn points | 13 BP_SpawnPoint: 10 Ground (2 of them in the river bed) and 3 Ledge (1 on the outcrop, 2 on the mill floor) |
| Portal Exit A | BP_BasePortal_ExitA_Mill at (40, 5.5), yaw 90, Portal Index 0 |
| Portal Exit B | BP_BasePortal_ExitB_Woods at (-8, -40), yaw 0, Portal Index 1 |
| Portal Exit C | BP_BasePortal_ExitC_Downstream at (16, 36), yaw 0, Portal Index 2 |
| Nav mesh bounds | x -47..47, y -48.5..42.5, z -4..8 |
| Lighting | Template sky, sun, fog, clouds and sky sphere in the Lighting folder |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Wide clearing about 60 m across, open center | Yes, about 3,000 m2. Few solid objects: three cover rocks, the outcrop and the mill |
| Three height levels | Low 20%, raised 13% of the floor |
| Ramps at least 4 m wide and about 30 degrees at most | Yes: 6 to 8 m wide, 22 degrees at most |
| Every level reachable without jumping | Yes. Confirmed for a slime from every level to the entrance |
| Cover at least 4 m from each other and from the wall | Yes: 13.5 m and 5.1 m at the closest |
| Exits on different sides, passages bend to the same direction | Far, left and right; all leave facing +X |
| Water walkable or blocked | All of it is shallow enough to walk in |
| 10 to 14 spawn points on all sides | 13 |
| Red is only for enemies | Brick is faded orange-brown on purpose |
| No World Partition; lighting grouped | Yes |

## Guesses

- The mill floor is about 12 x 18 m. It may be tight for a fight; it can be made deeper.
- The amount of water, and that walking in it does not slow anyone.
- Pale dry stone as the worn path instead of dirt.
- Spawn point positions.

## Open points

- Listed in DT_RoomsCPP since 2026-12-24 (commit `00bc8282`), so runs can pick it.
- Only slimes were tested. Nav mesh coverage was not checked point by point, and nobody has fought here yet.
- Main chest spots, health shard spots and secret spots are not placed yet.
- Trees are separate actors; turn them into foliage in the art pass.

**Combat test (2026-12-22):** Tested automatically on 2026-12-22 (nav mesh built, every spawn point reaches the arena, all Forest enemy types fight without getting stuck). Not yet playtested by hand.
