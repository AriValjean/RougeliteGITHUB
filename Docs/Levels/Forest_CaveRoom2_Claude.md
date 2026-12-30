# Forest_CaveRoom2_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_CaveRoom2_Claude`
**Status:** blockout. Built on 2026-12-19 from the Basic template, no World Partition. Nav mesh built on 2026-12-22.
**Type:** cave combat room for cave levels 1 to 3, "the Mirror Cavern". Closest to the wide clearing arena type.
**Landmark:** one huge daylight opening high in the far right wall, reflected in the water (reflection comes in the art pass).
**Playtest result:** played once on 2026-12-19: the camera gets stuck in the pillars (see Open points). To be polished later.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_CaveRoom2_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project). Checked in Unreal: 274 of 339 test points are within 6 cm of the plan; the others hit the water surface, a pillar, boulder or ledge |

## Layout

Angles are measured from +X (entry direction) toward +Y (the player's right).

| Area | Height | Where |
| --- | --- | --- |
| Arena floor | About 0 to +1 m | Round, 60 m across, outer wall pushed in by about 2 m at four places |
| Entrance balcony | +3 m | x -44..-34, y -6..6. Ramp 6 m wide down to x -24.5 |
| Rock shelf | +3.5 m | Left side, 10 m deep, from -122 to -62 degrees. About 10% of the floor. Curved ramps at both ends |
| Flooded low area | -3 m | Far right, under the opening, 16 m deep, from 2 to 72 degrees. About 15% of the floor. Curved ramps at both ends |
| Shallow pool | Bed -0.4 m, water -0.14 m | Middle of the arena, about 18 m long. Walkable |
| Stream and waterfall | Same as the pool | From the side grotto into the pool, then over the ledge into the low area at about 31 to 44 degrees |
| Side grotto | About 0 m | Dark cave on the right, x -18..-8, y 26..40. No use decided (was meant for the cursed chest, dropped 2026-12-22) |
| Exit A, lower | -3 m, passage down to -5.5 m | Far side (29.6, 6), from the low area. Passage sidesteps and ends at x 60 |
| Exit B, upper | +3.5 m, passage down to 0 m | Left side (0, -30.6), from the shelf. Passage turns toward +X and ends at x 26 |
| Roof | About 13 to 16 m, lower at the edges | |
| Daylight opening | Lower edge at about 4 m | Direction 40 degrees, about 25 m wide. A valley with trees and hills outside |

Ramps are 29 degrees at most. A dry path leads to both exits. Both exits lead deeper, as the cave rules say.

## Cave rock (imported models)

Models are in `/Game/Blockout/CaveRoom2`, all placed at 0, 0, 0. Source files: `SourceArt/Meshes/CaveRoom2/*.fbx`.

| Model | What it is | Collision |
| --- | --- | --- |
| SM_CaveRoom2_Rock | Walls up to 9.6 m, pillars, boulders, grotto, passages, valley ground | Exact shape (Use Complex Collision As Simple) |
| SM_CaveRoom2_Roof | Everything above 9.6 m. Hide it in the Outliner to work from above | Exact shape |
| SM_CaveRoom2_Ledges | Rock faces on the balcony, shelf and low area | Exact shape |
| SM_CaveRoom2_Water | Stream, pool, waterfall and flooded area. Plain blue (MI_Blockout_Water) | None, tested: the player stands on the pool bed |
| SM_CaveRoom2_Stalactites | 322 stalactites | None |
| SM_CaveRoom2_Trees | Trees in the valley and hanging roots on the opening | None |
| SM_CaveRoom2_Hills | Far hills seen through the opening | None |

- Colors are painted into the models and shown by `M_Blockout_VertexColor`. When importing a new version by hand, set
  Vertex Color Import Option to Replace, or the model turns white.
- Pillars: (-6.5, -10.5), (9.6, -9.8), (-17, 14). Boulders: (-4.8, 16.5), (19, 16), (9, 22.5), each about 2.8 m tall.
- Gaps between solid objects are 7.8 m or more. Every pillar and boulder is at least 4 m from ledges and walls.

## Other shapes and gameplay actors

| Part | Details |
| --- | --- |
| Doorways | 6 x 5 m: entrance at x -44, Exit A at (29.6, 6), Exit B at (0, -30.6) |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A`, `ExitSymbol_B`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Lamps | 7 braziers and lamps in some carved homes. 14 point lights in Lighting/Cave |
| Invisible walls | 71 BlockingVolumes. Block Pawn only. They keep the player out of the opening and the carved homes |
| Player start | (-41.5, 0), facing +X |
| Room director | (-41, -4) |
| Arena trigger | BP_ArenaTrigger at (-26, 0), 6 m deep, 90 m wide: the waves start when the player walks through it |
| Spawn points | 12: 2 on the shelf, 4 in the low area, 6 on the main floor. At least 2.3 m from any rock |
| Portals | Exit A at (36, 6), yaw 90, Portal Index 0. Exit B at (0, -36), yaw 0, Portal Index 1 |
| Nav mesh bounds | x -45..60.5, y -45.5..40.5, z -8..5.5 |
| Sun | Pitch -38, yaw -140, so it shines in through the opening onto the middle of the arena |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Large chamber, about 60 m, no narrow passes | Yes |
| Three height levels joined by ramps at least 4 m wide | Yes |
| Roof opening above the center | **Differs:** the opening is on the far right side (user's reference picture). The light still lands close to the center |
| Carved dwellings look | **Differs:** mostly natural rock (user's reference pictures), with carved homes by the upper exit |
| Water is walkable or blocked | Walkable, about 25 cm deep |
| Own landmark | Daylight opening |
| Both exits lead deeper and are visible on arrival | Yes |
| 10 to 14 spawn points | 12 |

## Guesses

- Where the pillars, boulders, stream and pool are.
- Lamp positions and brightness.

## Open points

- Camera goes inside the pillars. Cause: in BP_PlayerCharacter, FollowCamera sits 60 cm behind and 34 cm above the end of
  CameraBoom, and the boom only checks its own end point for walls. Fix (tested during Play, not applied yet):
  FollowCamera Location 0, 0, 0; CameraBoom Target Arm Length 410 and Socket Offset Z 104; in the MouseWheelAxis event,
  Clamp Min 160 and Max 410. The view in open space stays the same. This affects every level.
- The light only looks right with shadows on. At Low shadow quality the sun shines straight through the roof.
- The reflecting water needs a water material in the art pass, and reflections need a higher quality level than Low.
- In DT_RoomsCPP since 2026-12-24 (Area Cave): runs reach it only through the open cave mouth. See `Docs/RoomPaths.md`.
- Tested automatically on 2026-12-22 (nav mesh built, every spawn point reaches the arena, all Forest enemy types fight without getting stuck). Not yet playtested by hand. The nav mesh may also cover part of the
  valley outside the opening, where nobody can go.
- Cave rewards, difficulty and healing are still open in the design doc.
- Plain blockout ground and colors (art pass).
