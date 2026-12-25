# Forest_CaveShop_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_CaveShop_Claude`
**Status:** blockout. Built on 2026-12-19 from the Basic template, no World Partition. Landscape imported the same day.
**Type:** cave shop room for cave levels 1 to 3, "the Last Hearth". A small, safe, mainly flat hall with no enemies.
**Landmark:** a rock pillar with the old woman's home cut into it, her cooking fire in front and violet crystals above.
**Story:** a hall of the old temple, abandoned by its people. An old woman still lives here, the last member of her
family. She sells what she has on a blanket by the door.
**Playtest result:** not played by hand yet. A short Play In Editor check on 2026-12-19 confirmed that the room counts as
cleared about a second after arrival, and that the player and the shopkeeper stand on the ground.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_CaveShop_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project). Checked in Unreal: 218 of 230 test points are within 6 cm of the plan; the other 12 hit the spring, a column, the table, the pillar, the blanket or a crystal |

## Layout

| Area | Height | Where |
| --- | --- | --- |
| Hall floor | About 0 m | 27 x 27 m with rounded corners: x and y -13.5..13.5 |
| Entrance | +1 m | x -25..-17.5, y -3.6..3.6. Gentle 8 m ramp down (10 degrees) |
| Her home | 0 m | Rock pillar 5.3 m wide at (4, 0). At least 7.3 m of floor between it and the walls |
| Exit A | Passage down to -2.6 m | Far wall (14.1, -7). Passage turns left, then toward +X, and ends at x 42 |
| Exit B | Passage down to -1.8 m | Right wall (7, 14.1). Passage turns toward +X and ends at x 32 |
| Roof | 7.2 m at the lowest, about 9 m on average | Closed, no opening |

The exits are 22 m apart on different sides. Both lead deeper into the cave.

**Traces of the family:** six sleeping alcoves in the right wall, only one still used; a stone table with eight stools,
one with a cushion; seven handprints, largest to smallest, beside Exit B; the old altar, with a small statue and a lit
candle for each of six relatives and an unlit candle at an empty place.

**What is left of the temple:** a spring that still runs at (-5.5, -8.6), three broken columns, a broken and a leaning
worshipper statue, two torn banners, worn paving and the god's half-faded sign on the floor.

## Imported models

Models are in `/Game/Blockout/CaveShop`. Source files: `SourceArt/Meshes/CaveShop/*.fbx`. All are placed at 0, 0, 0
except the crystals (Goods sits 3 cm higher, so the blanket clears the paving).

| Model | What it is | Collision |
| --- | --- | --- |
| SM_CaveShop_Rock | Walls up to 6.2 m, the home pillar, alcoves, passages | Exact shape (Use Complex Collision As Simple) |
| SM_CaveShop_Roof | Everything above 6.2 m. Hide it in the Outliner to work from above | Exact shape |
| SM_CaveShop_Home, _Hearth | Door frame, curtain, window, jars, firewood; the fire and pot | Exact shape |
| SM_CaveShop_Table, _Altar, _Spring, _Ruins | Table and stools, altar, spring basin, columns | Exact shape |
| SM_CaveShop_Crystals_A, _B, _C | Violet crystal clusters, 1 m tall, pivot at the root, growing along +Z. Placed 19 times, can be moved one by one | Exact shape |
| SM_CaveShop_Goods, _Beds, _Handprints, _Banners, _Rubble, _Stalactites | Small parts | None |
| SM_CaveShop_Paving | Paving slabs and the god's sign | None |
| SM_CaveShop_Water, _Flames, _Candles | Spring water, fire, candles | None |

- The worshipper statues and the six family figures reuse `SM_CaveRoom3_Worshipper` and `_Broken`. Changing those models
  changes this map too.
- Colors are painted into the models and shown by `M_Blockout_VertexColor`. When importing a new version by hand, set
  Vertex Color Import Option to Replace, or the model turns white.

## Other shapes and gameplay actors

| Part | Details |
| --- | --- |
| Doorways | 6 x 5 m: entrance at x -25, Exit A at (14.1, -7), Exit B at (7, 14.1) |
| Symbols | BP_ExitSymbol over both exits (`ExitSymbol_A`, `ExitSymbol_B`) and a half-size one over the shopkeeper (`MerchantSymbol`, Fixed Symbol Shop, always on). Folder Gameplay/ExitSymbols |
| Lights | 22 point lights in Lighting/Cave: the hearth is the strongest, then candles, crystals and passages. No sun or sky. A dim SkyLight (gray cubemap, intensity 0.12) fills the dark parts |
| Exposure | `PP_CaveShop` (Post Process Volume, unbound) fixes the exposure at -2.5 EV100, so the room stays dim instead of the camera brightening it. The other cave rooms don't have this |
| Invisible walls | 54 BlockingVolumes. Block Pawn only. `IW_001_HomeDoor` closes her doorway |
| Player start | (-21.5, 0), facing +X |
| Shopkeeper | BP_MerchantNPC at (0.1, 0.3), facing the entrance. A stand-in until the old woman has her own character |
| Room director | (-21, -3). No enemies, so the room clears on arrival |
| Portals | Exit A at (17.6, -7), yaw 90, Portal Index 0. Exit B at (7, 20), yaw 0, Portal Index 1 |

No spawn points, arena trigger or nav mesh bounds: nothing fights or walks here.

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Shop room about 25 to 30 m, mainly flat | 27 m |
| Entrance leads straight to the merchant, exits just past them | Shopkeeper 22 m ahead of the player start; both exits past the pillar |
| Camp is the landmark; warmer light | Her home and fire are the brightest spot. No wagon, tent or lanterns: the room is meant to feel abandoned (user's request, 2026-12-19) |
| Calmer music | **Not set up** |
| Merchant has the cyan symbol, nothing red | Yes |
| Counts as cleared on arrival, no arena trigger | Yes |
| Exits on different sides, both visible on arrival | Far and right wall, both visible |
| Cave exits lead deeper | Yes, both passages slope down |
| Reserved colors | Crystals are violet: white is for health shards, cyan for exits, pink for exploding plants |
| Standard doorway size, no World Partition, lighting grouped | Yes |

## Guesses

- That the old woman is human, and that she runs only this shop while the usual merchant stays in Forest_Shop.
- That there were seven in the family (six relatives and her), and everything that shows it.
- Where the crystals, ruins and furniture are, and how dark the room is.

## Open points

- The old woman needs her own character model, name and dialogue.
- The design doc leaves open whether the cave heals through shards or a cave shop. This room doesn't decide that.
- In DT_RoomsCPP since 2026-12-24 (Area Cave): runs reach it only through the open cave mouth. See `Docs/RoomPaths.md`.
- Buying and both exits are untested in this map.
- Fixed exposure is only in this cave room. If it works well, use it in the others too.
- Point lights cast no shadows in the blockout, so some light leaks through the pillar.
- The camera can go inside pillars (cause and fix in [Forest_CaveRoom2_Claude](Forest_CaveRoom2_Claude.md), not applied yet).
- Plain blockout ground and colors (art pass).
