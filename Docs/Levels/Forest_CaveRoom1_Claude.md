# Forest_CaveRoom1_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_CaveRoom1_Claude`
**Status:** blockout. Built on 2026-12-19 from the Basic template, no World Partition. Nav mesh built on 2026-12-22.
**Type:** cave combat room for cave levels 1 to 3, "the Sunken Village". Closest to the rocks and trees arena type.
**Landmark:** an old fig tree growing toward the collapsed roof opening.
**Playtest result:** played once on 2026-12-19 (no waves, no feedback noted yet). No Blueprint errors in the log.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_CaveRoom1_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project). Checked in Unreal: 317 of 332 test points are within 5 cm of the plan; the other 15 hit a column, wall, tree root or ledge |

## Layout

Angles are measured from +X (entry direction) toward +Y (the player's right).

| Area | Height | Where |
| --- | --- | --- |
| Arena floor | -0.8 to +0.8 m | Round, 60 m across, outer wall pushed in by about 2 m at four places |
| Entrance balcony | +3 m | x -44..-34, y -6..6. Ramp 6 m wide down to x -24.5 |
| Raised terrace | +3.5 m | Far side, 9 m deep, from -58 to 2 degrees. About 8% of the floor. Curved ramps at both ends |
| Sunken hollow | -3 m | Right side, 15 m deep, from 60 to 130 degrees. About 16% of the floor. Curved ramps at both ends |
| Side home | 0 m | Carved room on the left, x -11..-4, y -39..-30. No use decided (was meant for the cursed chest, dropped 2026-12-22) |
| Exit A, lower | -3 m, passage down to -5.5 m | Right side (0, 30), from the hollow. Passage turns toward +X and ends at x 26 |
| Exit B, upper | +3.5 m, passage down to -2 m | Far side (29.6, -10), from the terrace. Passage sidesteps and ends at x 60 |
| Roof | About 14 m in the middle, a bit over 11 m at the edges | Opening about 22 x 19 m, centered on (2, -4) |

Ramps are 29 degrees at most. Both exits lead deeper, as the cave rules say.

## Cave rock (imported models)

The rock is too curved for simple shapes, so it is imported as models in `/Game/Blockout/CaveRoom1`, all placed at
0, 0, 0. Source files: `SourceArt/Meshes/CaveRoom1/*.fbx`.

| Model | What it is | Collision |
| --- | --- | --- |
| SM_CaveRoom1_Rock | Walls up to 9.6 m, carved homes, columns, interior walls, passages | Exact shape (Use Complex Collision As Simple) |
| SM_CaveRoom1_Roof | Everything above 9.6 m. Hide it in the Outliner to work from above | Exact shape |
| SM_CaveRoom1_Ledges | Rock faces on the balcony, terrace and hollow | Exact shape |
| SM_CaveRoom1_FigTree_Trunk | Trunk | Exact shape |
| SM_CaveRoom1_FigTree_Leaves | Branches, roots, crown and hanging roots | None |
| SM_CaveRoom1_Stalactites | 426 stalactites | None |

- Colors are painted into the models and shown by the material `M_Blockout_VertexColor`. When importing a new version
  by hand, set Vertex Color Import Option to Replace, or the model turns white.
- Columns: (-11, 9.5), (13.8, 1.5), (-21.5, 8.5), (10, 19.6), (17.2, 12.2).
- Interior walls with an oval opening to walk through: from (-18.5, -9.5) to (-7, -17.5), and from (-2.5, 13.2) to
  (8.8, 9.6).
- Gaps between columns, walls and the tree are 6.1 m or more. Column (-21.5, 8.5) is 4.8 m from the outer wall.

## Other shapes and gameplay actors

| Part | Details |
| --- | --- |
| Doorways | 6 x 5 m: entrance at x -44, Exit A at (0, 30.6), Exit B at (29.6, -10) |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A`, `ExitSymbol_B`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Lamps | 9 braziers and lamps in some carved homes. Folder Blockout/Lamps. 21 point lights in Lighting/Cave |
| Surface trees | 14 around the roof opening, seen from below. No collision |
| Invisible walls | 72 BlockingVolumes. Block Pawn only. They keep the player out of the carved homes |
| Player start | (-41.5, 0), facing +X |
| Room director | (-41, -4) |
| Arena trigger | BP_ArenaTrigger at (-26, 0), 6 m deep, 90 m wide: the waves start when the player walks through it |
| Spawn points | 12: 2 on the terrace, 3 in the hollow, 7 on the main floor. At least 3 m from any rock |
| Portals | Exit A at (0, 36), yaw 0, Portal Index 0. Exit B at (35, -10), yaw 90, Portal Index 1 |
| Nav mesh bounds | x -45..60.5, y -39..45.5, z -8..6.5 |
| Sun | Turned to pitch -72, yaw 38, so it shines through the roof opening |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Large carved chamber, about 60 m, no narrow passes | 60 m; gaps of 6 m or more between solid objects |
| Ceiling about 12 to 15 m, never under 6 m | **Differs at the edges:** a bit over 11 m. Stalactites end at least 6.3 m above the floor |
| Three height levels joined by ramps at least 4 m wide | Yes |
| Collapsed roof opening lights the arena center | Yes |
| Own landmark | Fig tree |
| Both exits lead deeper and are visible on arrival | Yes |
| 10 to 14 spawn points | 12 |

## Guesses

- Where the columns, walls, terrace and hollow are.
- Lamp positions and brightness.

## Open points

- The light only looks right with shadows on. At Low shadow quality (sg.ShadowQuality 0, how the editor was set on
  2026-12-19) the sun shines straight through the roof, so there is no sunlit patch and the cave looks evenly bright.
  Final brightness still has to be judged with shadows on, and players on Low settings would see the same problem.
- In DT_RoomsCPP since 2026-12-24 (Area Cave): runs reach it only through the open cave mouth. See `Docs/RoomPaths.md`.
- Tested automatically on 2026-12-22 (nav mesh built, every spawn point reaches the arena, all Forest enemy types fight without getting stuck). Not yet playtested by hand.
- Cave rewards, difficulty and healing are still open in the design doc.
- Plain blockout ground and colors (art pass).
