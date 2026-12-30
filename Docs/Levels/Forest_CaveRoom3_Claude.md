# Forest_CaveRoom3_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_CaveRoom3_Claude`
**Status:** blockout. Built on 2026-12-19 from the Basic template, no World Partition. Nav mesh built on 2026-12-22.
**Type:** cave combat room for cave levels 1 to 3, "the Sunken Shrine". Closest to the wide clearing arena type.
**Landmark:** an 11 m statue of the god on the far wall, pouring water from a bowl.
**Story:** the people who lived in these caves worshipped a god here. It is shown as a water god, hooded and faceless, whose sign is a ring with a drop of water.
**Playtest result:** not played by hand yet.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_CaveRoom3_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project). Checked in Unreal on 2026-12-19: 262 of 347 test points are within 6 cm of the plan; nearly all the others hit the water surface 26 cm above the pool floor, the rest a pillar, statue, rock or ledge. Not tested in Play yet |

## Layout

| Area | Height | Where |
| --- | --- | --- |
| Hall floor | About 0 m | 60 x 48 m with rounded corners: x -30..30, y -24..24 |
| Entrance balcony | +3 m | x -44..-33.5, y -6..6. Ramp 7 m wide down to x -24 |
| Sacred pool | -3 m, water about 25 cm deep | x -8.5..16.5, y -17.5..4.5. About 20% of the floor. Walkable. Two ramps 6 m wide: near side (x -16.5..-8.5) and far side (x 16.5..24.5) |
| Raised gallery | +3.5 m | Along the right wall, x -12..16, y 13.5..24. About 10% of the floor. A ramp at each end, about 10 m wide |
| Offering room | 0 m | Side pocket on the left wall, x -15..-7, y -37..-24. Altar, jars and candles. No use decided (was meant for the cursed chest, dropped 2026-12-22) |
| Exit A, lower | 0 m, passage down to -4.2 m | Left wall (10, -24.6). Passage turns toward +X and ends at x 32 |
| Exit B, upper | +3.5 m, passage down to 0 m | Right wall (2, 24.6), from the gallery. Passage turns toward +X and ends at x 26 |
| Roof | About 11.6 m at the sides, 13.6 m in the middle | Closed, no opening |

Ramps are 24 degrees at most. A painted ceremonial path leads from the entrance and splits toward both exits.

## Imported models

Models are in `/Game/Blockout/CaveRoom3`. Source files: `SourceArt/Meshes/CaveRoom3/*.fbx`. All are placed at 0, 0, 0 except the worshippers.

| Model | What it is | Collision |
| --- | --- | --- |
| SM_CaveRoom3_Rock | Walls up to 9.6 m, pillars, wall niches, passages | Exact shape (Use Complex Collision As Simple) |
| SM_CaveRoom3_Roof | Everything above 9.6 m. Hide it in the Outliner to work from above | Exact shape |
| SM_CaveRoom3_Ledges | Rock faces on the balcony, pool, gallery and ramps | Exact shape |
| SM_CaveRoom3_God | The statue | Exact shape |
| SM_CaveRoom3_Worshipper, _Worshipper_Broken | Praying statues, 3.1 m. Pivot at the feet, facing +X. Placed 13 times (2 broken), can be moved one by one | Exact shape |
| SM_CaveRoom3_Water | Pool, channel and two waterfalls. Plain blue (MI_Blockout_Water) | None |
| SM_CaveRoom3_FireRing | Hanging bronze ring above the pool at (4, -6.5), 10.6 m up | None |
| SM_CaveRoom3_Flames, _Candles | All candle and ring flames, and the candles | None |
| SM_CaveRoom3_Offerings | Jars, bowls and the altar | None |
| SM_CaveRoom3_Banners, _WallPaintings, _FloorPaint | Banners, the painted procession, the ceremonial path and the god's sign | None |
| SM_CaveRoom3_Stalactites | 110 stalactites | None |

- Colors are painted into the models and shown by `M_Blockout_VertexColor`. When importing a new version by hand, set
  Vertex Color Import Option to Replace, or the model turns white.
- Pillars: four in the pool at (-1, -11.5), (-1, -1.5), (9, -11.5), (9, -1.5); three outside it at (-17, 7.5), (-18, -15.5), (23, -17).
- Gaps between pillars are 7.8 m or more. Pillars are at least 4 m from ledges and walls.

## Other shapes and gameplay actors

| Part | Details |
| --- | --- |
| Doorways | 6 x 5 m: entrance at x -44, Exit A at (10, -24.6), Exit B at (2, 24.6) |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A`, `ExitSymbol_B`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Lamps | 8 braziers, 10 pillar torches |
| Lights | All light comes from fire: 17 point lights and one spot light under the fire ring, in Lighting/Cave. No sun, sky atmosphere or clouds in this map. A dim blue SkyLight (gray cubemap, intensity 0.12) fills the dark parts |
| Invisible walls | 72 BlockingVolumes. Block Pawn only. They keep the player out of the wall niches |
| Player start | (-41.5, 0), facing +X |
| Room director | (-41, -4) |
| Arena trigger | BP_ArenaTrigger at (-27, 0), 6 m deep, 90 m wide: the waves start when the player walks through it |
| Spawn points | 12: 2 on the gallery, 3 in the pool, 7 on the main floor. At least 2.9 m from any rock |
| Portals | Exit A at (10, -31), yaw 0, Portal Index 0. Exit B at (2, 31), yaw 0, Portal Index 1 |
| Nav mesh bounds | x -45..33, y -40..40, z -6.5..6 |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Large chamber, about 60 m, no narrow passes | 60 x 48 m |
| Three height levels joined by ramps at least 4 m wide | Yes |
| Roof opening above the center | **Differs:** closed roof (user's request, 2026-12-19: not every cave room should have an opening). The fire ring lights the center instead |
| Carved dwellings look | Carved shrine of the same people |
| Water is walkable or blocked | Walkable |
| Nothing overhead below 6 m | Yes, except close to the pillars, where they widen, and the bowl of the statue at the far wall |
| Own landmark | Statue of the god |
| Both exits lead deeper and are visible on arrival | Yes |
| 10 to 14 spawn points | 12 |

## Guesses

- That the god is a water god, and its look, sign and colors (indigo, ochre, pale stone).
- Where the pillars, torches and statues are, and how bright the lights are.

## Open points

- The camera goes inside pillars in every map (cause and fix in [Forest_CaveRoom2_Claude](Forest_CaveRoom2_Claude.md), not applied yet).
- Fire light through walls: point lights cast no shadows in the blockout, so some light leaks around pillars.
- In DT_RoomsCPP since 2026-12-24 (Area Cave): runs reach it only through the open cave mouth. See `Docs/RoomPaths.md`.
- Tested automatically on 2026-12-22 (nav mesh built, every spawn point reaches the arena, all Forest enemy types fight without getting stuck). Not yet playtested by hand.
- Cave rewards, difficulty and healing are still open in the design doc.
- Plain blockout ground and colors (art pass).
