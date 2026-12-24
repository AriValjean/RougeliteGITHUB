# Forest_CaveEntrance_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_CaveEntrance_Claude`
**Status:** blockout, rebuilt 2026-12-24 with the LevelKit (first version 2026-12-18, kept in Git). Design approved by the user from the 3D
preview: https://claude.ai/artifact/UE4VhJbiXvrW5R15317cQE
**Type:** combat room, ledge arena, three exits. The only way into the cave system. Row `Forest_Room6` in DT_RoomsCPP, Area Cave Entrance,
Cave Portal Index 0.
**Landmark:** a tall pale limestone cliff full of carved windows and doors, along the far and right sides (Ghar il-Kbir and Cappadocia look).
**Cave mouth:** one map for both cases. Open in 50% of the runs (DT_StagesCPP); otherwise `BP_CaveRockfall` fills it.

## Build

| What | Where |
| --- | --- |
| Room file | `SourceArt/Scripts/Rooms/Forest_CaveEntrance_Claude.py`, tree spots in the folder of the same name |
| Heightmap | `SourceArt/Heightmaps/Forest_CaveEntrance_Claude.png`, 16-bit grayscale, 127 x 127 |
| Import values | Location 0, 0, 0; Rotation 0, 0, 0; Scale 100, 100, 100. The map's landscape is `Landscape_1` |
| Ground material | `/Game/Blockout/Materials/M_Blockout_CaveEntranceGround` |
| Meshes | 19 in `/Game/Blockout/CaveEntrance`, FBX in `SourceArt/Meshes/CaveEntrance` |

## Layout (meters, +X forward, +Y right)

| Area | Height | Where |
| --- | --- | --- |
| Arena | about 0 | 62 x 50 m, center (0, 0) |
| Entrance terrace | +3.0 | center (-38, 0), 16 x 12 m; ramp 8 m wide, x -30 to -21.5 |
| High ledge | +3.5 | left, center (6, -20), 24 x 11 m, a ramp at each end (6.5 m wide) |
| Low basin | -3.3 | far right, center (18.5, 11.5), 27 x 22 m, two ramps |
| Side room | -3.3 | carved room off the basin at (20, 27), for a chest or secret |
| Exit A, cave (index 0) | -3.4 to -6.5 | cave mouth at (32.5, 11), 11 m wide, carved gateway at x 40.5, portal (59, 15) |
| Exit B, forest (index 1) | +3.5 to +5.0 | stone gate on the ledge at (4, -25.5), portal (30, -39) |
| Exit C, forest (index 2) | +0.2 to +1.2 | root arch in a gap of the cliff at (-14, 25.5), portal (9, 39.5) |

Paths: a main trail from the entrance through the basin to the cave, a fork to exit B, a staggered fork to exit C, and a faint trail along
the ledge. Cover: 3 rocks, 3 big trees, 2 carved pillars, a rock line in front of the ledge.

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-32.5, 0) on the terrace |
| Room director | (-41, -4) |
| Arena trigger | (-27, 0), 6 m deep, 90 m wide, across the ramp |
| Spawn points | 12: 2 on the ledge, 3 in the basin, 7 on the main floor |
| Portals | `BP_BasePortal_C_0` / `_C_1` / `_C_2` = Portal Index 0 / 1 / 2 |
| `BP_CaveRockfall` | (`Content/Systems/RoomFlowSystem`) Rocks shown and solid by default. One tick after Begin Play it asks `Is Cave Open` and, if so, hides itself and turns its collision off |
| Exit symbols | A on the rock above the cave mouth, B and C over their gates. Dark until the room is cleared |
| Invisible walls | `SM_CaveEntrance_Walls`, blocks pawns only |

## Checks (2026-12-24)

- Kit: WALK CHECK and PATH CHECK pass. In the map, every spawn point, portal and the start is within 1 cm of the ground.
- From the start the player sees exits B and C, the ledge, the basin and the cave mouth.
- Play In Editor, blocked: rocks solid (378 test lines, no gap), cave portal off, exits B and C open after the fight.
- Play In Editor, open: rocks gone, three portals open (cave fight, forest fight, shop), and the cave portal leads to `Forest_CaveRoom3`.
- Three waves ran. Enemies from the ledge, the basin and the main floor all reached the player or came into shooting range.
- `Pathfinder.*`: 23 of 24 pass; the other one is the known Jungle_Shop problem.

## Comparison with the rules

| Rule | This map |
| --- | --- |
| Three exits: two forest, the third is the cave mouth | Yes |
| Cave lower than the other exits and looks like a cave mouth | Yes, -3.4 m against 0.2 and 3.5 m |
| Warning that caves are harder | Two skull posts and two lit braziers |
| Ledge arena about 60 x 45 m, three height levels, ramps at least 4 m wide | 62 x 50 m, yes |
| Paths are desire lines, never a cross | Yes, PATH CHECK passes |
| 10 to 14 spawn points | 12 |
| Exits on different sides | Far, left and right |

## Open points

- **Not played by hand yet.** The player was moved by script, so the feel of fights, ramps and camera near the cliff is untested.
- No Reward Spots placed, so no chests or health shards (true for all Forest rooms).
- The first version's 374 grey blocks are in the outliner folder `Old version (switched off)`: hidden, no collision, editor only. Deleting
  them needs the steps in `Docs/CodeRemoval.md`.
- Not decided: is this the Forest ledge room, or an extra room on top of the planned five?
- Blockout art: vertex colors, no grass.
