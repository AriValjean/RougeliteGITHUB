# Forest_CaveElite_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_CaveElite_Claude`
**Status:** blockout. Built on 2026-12-19 from the Basic template, no World Partition. Ground imported and checked
(309 of 328 test points within 6 cm; the rest hit water, rubble or ledge edges). Nav mesh built by the user.
**Type:** elite cave room, "the Empty Cistern". Reached from cave level 4; leads back to the surface.
**Landmark:** a great root hanging out of an old well shaft, stopping just short of the last puddle of water.
**Story:** all the water of the caves above flows down here, and something drinks it. The roots followed the water down
until it dropped out of their reach, so a part of them came loose and went after it. That part is the elite.
**Playtest result:** tested by the user on 2026-12-19: fine as it is.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_CaveElite_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project) |

## Layout

Angles are measured from +X (entry direction) toward +Y (the player's right).

| Area | Height | Where |
| --- | --- | --- |
| Main ring | 0 m | Round hall, 60 m across |
| Drained basin | -3 m | Middle, 24 m across, about 17% of the floor. Three ramps, 5.5 m wide, at 174, 71 and -41 degrees |
| Raised ledge, far right | +3.5 m | Along the wall from -30 to 62 degrees, 6.5 m deep. A curved ramp at each end |
| Raised ledge, left | +3.5 m | Along the wall from -135 to -80 degrees, 6.5 m deep. A curved ramp at each end |
| Entrance | +3.5 m | x -44.5..-34. Ramp 7 m wide down to x -24 |
| Exit (only one) | +3.5 m, passage climbs to +12 m | Far wall (29.6, 10), from the ledge. Passage turns right, then toward +X, and ends in daylight at x 59 |
| Graves (secret) | +3.5 m | Side pocket behind the left ledge, x -13..-5, y -38.5..-29. The six relatives of the old woman in the cave shop, and a seventh grave that is dug but empty |
| Roof | 14.6 m in the middle, 11.6 m at the wall | Well shaft 12 m wide above the center, 10 m deep |

Raised areas are about 20% of the floor. Ramps are 22 degrees at most.

**Columns:** seven, 17.7 m from the center, 10.5 m apart. The ones at 134 and -62 degrees are broken stumps. They are 4.6 m
from the basin edge and the ledges.

## Imported models

Models are in `/Game/Blockout/CaveElite`. Source files: `SourceArt/Meshes/CaveElite/*.fbx`. All are placed at 0, 0, 0.

| Model | What it is | Collision |
| --- | --- | --- |
| SM_CaveElite_Rock | Walls up to 9.6 m with old waterlines, columns, passages | Exact shape (Use Complex Collision As Simple) |
| SM_CaveElite_Roof | Everything above 9.6 m. Hide it in the Outliner to work from above | Exact shape |
| SM_CaveElite_Ledges | Rock faces on the basin, ledges and entrance ramp | Exact shape |
| SM_CaveElite_WallRoots | Ten roots along the roof and down the walls | Exact shape |
| SM_CaveElite_Ruins, _Graves | Fallen column pieces, rubble, water spout; graves | Exact shape |
| SM_CaveElite_GreatRoot | The hanging root. Lowest tip 6.7 m above the basin floor | None |
| SM_CaveElite_Water | Puddle (about 10 cm deep), stream and two thin falls | None |
| SM_CaveElite_Paving, _Signs, _Candles, _Flames, _Stalactites | Paving slabs, the god's sign beside the exit, small parts | None |
| SM_CaveElite_Daylight | Pale caps that close the well and the exit passage, lit to look like daylight | None |

- Colors are painted into the models and shown by `M_Blockout_VertexColor`. When importing a new version by hand, set
  Vertex Color Import Option to Replace, or the model turns white.

## Other shapes and gameplay actors

| Part | Details |
| --- | --- |
| Doorways | 6 x 5 m: entrance at x -44, exit at (29.6, 10) |
| Exit symbol | BP_ExitSymbol (`ExitSymbol_A`) over the exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Lights | One spot light down the well (the only one with shadows) and 17 point lights, in Lighting/Cave. No sun or sky. A dim SkyLight (gray cubemap, intensity 0.12) fills the dark parts |
| Exposure | `PP_CaveElite` (Post Process Volume, unbound) fixes the exposure at -2.5 EV100, as in Forest_CaveShop_Claude |
| Invisible walls | 2: behind the entrance and at the end of the exit passage |
| Player start | (-41.5, 0), facing +X |
| Elite stand-in | Elite_EnemyTest at (3, 0) in the puddle, facing the entrance. Replace with the root creature when it exists |
| Room director | (-41, -4) |
| Spawn points (6) | For helpers the elite may call: four on the main ring, two on the ledges |
| Portal | BP_BasePortal_Exit_Surface at (46, 27), yaw 90, Portal Index 0 |
| Nav mesh bounds | x -45..60, y -39..31, z -5..13 |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Large chamber, about 60 m, no narrow passes | 60 m; gaps between columns 10.5 m |
| Three height levels joined by ramps at least 4 m wide, high ground at most a quarter | Yes |
| Ceiling about 12 to 15 m, nothing below 6 m | 11.6 to 14.6 m; lowest point over the floor is 8.4 m, apart from the great root (6.7 m) |
| Roof opening lights the center | Yes, through the well shaft |
| Own landmark | The great root |
| Leads back to the surface | Yes, the passage climbs to daylight |
| Two exits | **Differs:** one exit, because the elite room only leads to the surface |
| Hazards | None (user's decision, 2026-12-19) |
| Water is walkable or blocked | Walkable |

## Guesses

- The elite: a root creature swollen with the caves' water. Its size, attacks and name are not designed.
- The family graves as the secret, and that they can be reached during the fight.
- Where the columns, ledges and ramps are, and how bright the room is.

## Open points

- The root creature needs a design, model, attacks and AI. The room size may have to follow it.
- In DT_RoomsCPP since 2026-12-24 (Area Cave): runs reach it only through the open cave mouth. See `Docs/RoomPaths.md`.
- Nav mesh coverage was not checked point by point.
- Small points of ground show at the foot of the basin wall. Left as is (user's decision, 2026-12-19); the art pass covers it.
- The secret has no reward yet, and the design doc has no rule for secrets in elite rooms.
- The camera can go inside pillars (cause and fix in [Forest_CaveRoom2_Claude](Forest_CaveRoom2_Claude.md), not applied yet).
- Daylight is a lit white cap, not a real sky. Plain blockout ground and colors (art pass).
