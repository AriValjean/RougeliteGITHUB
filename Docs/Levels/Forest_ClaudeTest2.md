# Forest_ClaudeTest2

**Path:** `/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2`
**Status:** blockout, rebuilt on 2026-12-21 at the same level of detail as the Lake, the Mill and the Beach ("The Stump
Falls"). No preview artifact: the user asked to build it straight in Unreal. The old primitive build (test 3, 2026-12-17/18)
is kept in Git before commit `2f388216`.
**Type:** combat room, wide clearing split by a shallow stream. The theme of test 3 is kept: stream, waterfall into a pool,
arched bridge to a side pocket, two raised outcrops, giant stump.
**Landmark:** a giant hollow stump (about 14 m across, 16 m tall) on the bank at the left wall, roots spilling down to the
arena edge, a young tree growing out of its broken top.
**View feature:** a waterfall falling about 22 m from a curved cliff into the pool at the right-hand corner.
**Generator:** the shared LevelKit (`SourceArt/Scripts/LevelKit/`) with the room file `SourceArt/Scripts/Rooms/Forest_ClaudeTest2.py` (layout data and the stump) and `Rooms/Forest_ClaudeTest2/trees.json`. See `SourceArt/Scripts/Rooms/README.md`.
the heightmap, the ground texture and `layout.json`; `meshes.py` builds every mesh in Blender 5.2 and exports FBX;
`walkcheck.py` is the walk test. Run commands are at the top of each file.
**Playtest result:** not played yet.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_ClaudeTest2.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m |
| Check | 11 traces after import, all within 1 cm of the generator |
| Material | `M_Blockout_FallsGround` (copy of the Beach one) with `/Game/Blockout/Falls/T_Falls_Ground`: grass bands, worn dirt path, flagstones on the terrace, pebbles in the stream bed, rock on steep ground, small flowers. A stand-in until real ground painting in the art pass |

## Layout

The player enters from -X. The stream crosses the right (+Y) part of the clearing from the pool to the far right corner;
the side pocket lies beyond it. The left wall holds the two outcrops with the stump between them.

| Area | Height | Where |
| --- | --- | --- |
| Main floor | -0.9 to +1.3 m, rolling, higher toward the left wall | Rounded square about 62 m across (superellipse, "radius" 31 m) |
| Entrance terrace | +3.0 m | x -46..-30, y -6..6. Ramp 8 m wide down to x -21, 18 degrees |
| Outcrop A (raised) | +3.8 m, about 3 m above the floor | x -23..-13, y -28..-18, merged into the left wall. Ramps 7 m wide: east to x -5 (22 degrees), north to y -9 (21 degrees) |
| Outcrop B (raised) | +3.6 m, about 3 m above the floor | x 15..25, y -28..-18, merged into the left wall. Ramps 7 m wide: west to x 7 (20 degrees), north to y -10 (21 degrees) |
| Stream (low) | Bed -3.3 m, 6 m wide, 3 to 3.6 m below the banks | From the pool (-12, 38) through (-3, 21.5), (4, 20), (14, 21), (24, 23) and out of the room past (32, 26). Steep rock banks except three gentle banks (18 degrees, about 8 m long): arena side at x -3 and x 20, pocket side at x 20 (a ford) |
| Pool (low) | Bed -3.5 m, radius 6.5 m | (-12, 38), under the waterfall |
| Side pocket | About -0.6 m | x -4..30, y 25..41, across the stream. Reached by the bridge or the ford. No use decided (was meant for the cursed chest, dropped 2026-12-22) |
| Worn path | Dirt | Terrace ramp to a fork at (2, -2), then to each exit; a faint branch to the bridge |
| Exit A, far side | Doorway about 0 m | (30.5, 2). Passage goes forward, bends right, then forward; ends at (55, 8) |
| Exit B, left side | Doorway +0.4 m | (4, -30), between the stump and outcrop B. Passage goes left, then bends forward; ends at (31, -43) |
| Behind the walls | Rim rises about 7 m over 5 m | All around, covered by rock faces, then trees and cliffs |

Exits are 41 m apart on different sides and both passages leave facing +X (exit rule of 2026-12-18 is now met).

## Shapes placed on the Landscape

Imported meshes in `/Game/Blockout/Falls/` (sources in `SourceArt/Meshes/Falls/`), all placed at 0, 0, 0 with
`M_Blockout_VertexColor`. Solid meshes use complex collision as simple.

| Part | Details |
| --- | --- |
| Rock faces | SM_Falls_Edge: a rocky skin with ledges over every slope steeper than 36 degrees (outcrop and terrace sides, ramp side walls, steep stream banks, the rim), plus 140 loose boulders just outside the floor. Solid. Folder Blockout/Rock |
| Stump | SM_Falls_Stump: bark ridges and moss, broken jagged top with a hollow, nine roots that stop at the invisible wall, hanging moss, young tree on top. Folder Blockout/Landmark |
| Waterfall | SM_Falls_FallsCliff (curved cliff with a notch, wet streak, solid) and SM_Falls_Water (falling curtain, foam, stream and pool surface 0.3 m over the bed, no collision). Folder Blockout/Waterfall |
| Bridge | SM_Falls_Bridge: arched stone bridge at x 8, y 7..35. Walkway 6 m between parapets 1 m wide, posts every 3 m. Deck +3.3 m (crown +3.5), ramps 17 and 24 degrees. Underside 6.0 m or more above the stream bed. Solid. Folder Blockout/Bridge |
| Doorways | SM_Falls_Gates, openings 6 x 5 m: stone arch with a closed plank door (entrance), stone arch (exit A), two twisted roots of the stump forming an arch (exit B). Solid. Folder Blockout/Exits |
| Cover | SM_Falls_Rocks: 3 rock groups 3.0 to 3.4 m tall at (-13, 9), (23, 9), (25, -8). SM_Falls_TreeTrunks (solid) and SM_Falls_TreeCrowns (no collision, from 6.6 m up): 3 big trees at (-20, -6), (-11, 13), (11, -8). Folder Blockout/Cover |
| Forest | 223 trees (SM_Lake_Tree_A, _B, _Pine, _Slim) between the rim and the cliffs; 7 near the terrace corners were removed for the entrance view. SM_Falls_Bushes (no collision) along the wall. Folder Blockout/Trees |
| Cliffs | SM_Falls_Cliffs: soft strata 14 to 26 m above the floor, open behind the stump and where the stream leaves. No collision. Folder Blockout/Cliffs |
| Backdrop | SM_Falls_Backdrop (forested hills 140 to 430 m out, 14 snowy mountains 560 to 720 m out) and SM_Falls_FarPines. No collision, no shadows. Folder Blockout/Backdrop |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A`, `ExitSymbol_B`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Invisible walls | SM_Falls_Walls: one strip along the edge of the playable area (59 corners), 24 m tall. Hidden (Visible off, Hidden in Game). Collision Custom: blocks Pawn only, ignores Camera, Visibility, EnemyAttack and the rest. Folder Gameplay/InvisibleWalls |

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-32.5, 0) near the front of the terrace, facing +X (moved forward so the waterfall and the left exit are in view) |
| Room director | (-41, -4) on the terrace |
| Arena trigger | BP_ArenaTrigger at (-22, 0), 6 m deep, 90 m wide: the waves start when the player walks through it |
| Spawn points (12) | Outcrop tops (-18, -23), (20, -23); edges (-26, 9), (-24, -15), (-6, -26), (12, -27), (27, -15), (28, 10), (16, 9); stream (-3, 20.5), (21, 22.5); pocket (18, 35). All face the center |
| Portal Exit A | BP_BasePortal_ExitA_Far at (55, 8), yaw 90, Portal Index 0 |
| Portal Exit B | BP_BasePortal_ExitB_Left at (31, -43), yaw 90, Portal Index 1 |
| Nav mesh bounds | x -47.0..59.2, y -47.9..45.5, z -6..12 (computed by the LevelKit from the walls) |
| Lighting | Template sky, sun, fog, clouds and sky sphere in the Lighting folder |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Arena about 60 m across | About 62 m; 62 x 72 m with the pocket and pool |
| Three height levels: low 2 to 4 m below, raised 2 to 4 m above | Stream 3 to 3.6 m below; outcrops about 3 m above |
| Ramps at least 4 m wide, about 30 degrees at most; two ways onto every level | 7 to 8 m wide, 17 to 24 degrees; each outcrop 2 ramps; stream 3 gentle banks; pocket by bridge and ford |
| Drops inside the floor 4 m at most | Largest step inside the walls 3.3 m (walk test) |
| Rock face on every step of 1 m or more | Rock skin on every slope over 36 degrees |
| Every level reached on foot, no jumping | Walk test from the player start on a 0.5 m grid (30 degrees max): both outcrop tops, stream, pool, pocket, both exits and both portals reached; 98.7% of the playable area |
| Exits on different sides; passages bend to the same direction | Far and left, 41 m apart; both passages leave facing +X |
| From the entrance: arena, landmark, every exit | Traces from the player start: both exits, the stump and both outcrop tops clear; viewport check from the start shows the bridge, the stream and both exits |
| Bridge at least 6 m wide, railings, 6 m clearance, never the only route | 6 m walkway, parapets, 6.0 m over the bed, ford as second route |
| Solid objects at least 2.5 m tall, 4 m apart and from walls | Rocks 3.0 to 3.4 m, trunks 10 m; spacing kept in the layout (not yet checked with the real camera) |
| Nothing overhead below 6 m | Tree crowns from 6.6 m, bridge 6.0 m over the bed |
| Water walkable or blocked | Stream and pool 0.3 m deep, walkable, no water collision |
| Red only for enemies; cyan for exits | No red in the scenery; cyan only on the exit symbols |
| No World Partition; lighting grouped | Yes |

## Guesses

- Stump size and place, waterfall height, cliff heights, rim height (+7 m).
- Cover rock and big tree positions (the first tree moved to (-20, -6) to clear the view to exit B).
- Spawn point positions; player start moved forward to (-32.5, 0).

## Open points

- Nav mesh not built yet: run Build > Build Paths, then press P and check green on both outcrops, the stream, the pool,
  the pocket, the bridge and both passages.
- Not played yet with any class: camera near the cliffs, the stump roots and the bridge parapets.
- DT_RoomsCPP refers to this map (seen in the table file, 2026-12-24). Its row settings were not checked.
- From the player start one big tree trunk hides the top of outcrop B for a moment; the waterfall is seen from the
  terrace front, not from the start.
- Chests and health shards are later build steps; the side pocket is empty.
- Trees are separate actors; turn them into foliage in the art pass.

**Combat test (2026-12-22):** Tested automatically on 2026-12-22 (nav mesh built, every spawn point reaches the arena, all Forest enemy types fight without getting stuck). Not yet playtested by hand.
