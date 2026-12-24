# Forest_Shop_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_Shop_Claude`
**Status:** blockout. Built on 2026-12-18 from the Basic template, no World Partition. Map and Landscape committed in
`65af1f89`.
**Type:** shop room: a small, safe, mainly flat clearing with no enemies.
**Landmark:** the merchant's camp (covered wagon, awning, crates, lanterns, campfire).
**Replaces:** nothing yet. The old Forest_Shop (World Partition on, flat placeholder) is untouched and is still the map
in DT_RoomsCPP row `Forest_Shop`. Once this map is approved it takes over the name Forest_Shop.
**Playtest result:** not played by hand yet. A short Play In Editor check on 2026-12-18 confirmed that the room counts
as cleared about a second after arrival.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_Shop_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Extent | 126 x 126 m, from -63 to +63 m on X and Y, 1 vertex per meter |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project); checked with traces after import (16 points, within about 2 cm) |

## Layout

| Area | Height | Where |
| --- | --- | --- |
| Floor | About 0 m, up to +0.3 m where the entrance slope comes in | Circle of radius 14 m (28 m across), centered on the origin |
| Soft bank | Rises 1.2 m | From 14 to 18 m from the center. Invisible walls at 16 m (32 m walkable) |
| Behind the walls | Rises to about +5 m by 26 m from the center | Under the trees and cliffs |
| Entrance | +1.0 m | x -24..-18, y -4..4, with a gentle 8 m slope down (about 7 degrees) |
| Exit A passage | -0.1 m | Far side: x 11..31, y 3.5..10.5, then a jog to y 13..20, leaving toward +X at x 46 |
| Exit B passage | -0.1 m | Left side: x 3.5..10.5, y -33..-11, then a turn toward +X, ending at x 32 |
| Dirt path | Groove 3 m wide, 10 cm deep | Entrance to the fork at (-4, -0.5), then around both sides of the wagon to each exit |

Exits A and B are on different sides (far and left), about 25 m apart between doorways. Both passages bend in the
ground itself and leave facing +X.

## Shapes placed on the Landscape

| Part | Details |
| --- | --- |
| Rock faces | Along both sides of the entrance and both exit passages. Folder Blockout/RockFaces |
| Doorways | 6 x 5 m: entrance at x -24, Exit A at (16, 7), Exit B at (7, -16). A rock behind the entrance hides the corridor. Folders Blockout/Entrance and Blockout/Exits |
| Wagon | 2.4 x 5 m body with a round canvas, center (5.5, -1), long side facing the entrance |
| Awning | Over the merchant, about 3 m high. No collision, so the camera passes through it |
| Camp props | 3 crates, 2 barrels, 4 lantern posts, campfire at (-2.5, 7.5) with 2 log seats. Folder Blockout/Camp |
| Symbols | BP_ExitSymbol above the awning (`MerchantSymbol`, Fixed Symbol Shop, always on) and over both exits (`ExitSymbol_A`, `ExitSymbol_B`). Folder Gameplay/ExitSymbols |
| Trees | 49 trunks with round crowns, 20 m or more from the center, at least 4 m behind the walls. Folder Blockout/Trees |
| Cliffs | 16 boxes in a ring 44 to 54 m from the center, tops 18 to 26 m. Folder Blockout/Cliffs |
| Invisible walls | 37 BlockingVolumes, 13 m tall. Block Pawn only. Folder Gameplay/InvisibleWalls |
| Materials | `/Game/Blockout/Materials/`: existing _Rock, _Cliff, _Stump, _Bridge; new _Canvas, _Fire, _Leaves, _Interact (cyan) |

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-21, 0), facing +X |
| Merchant | BP_MerchantNPC at (2.7, -1) under the awning, facing the entrance |
| Room director | (-21, -3). No enemies, so the room clears on arrival |
| Portal Exit A | BP_BasePortal_ExitA_Far at (22, 7), yaw 90, Portal Index 0 (the boss exit when the shop comes before the boss) |
| Portal Exit B | BP_BasePortal_ExitB_Left at (7, -22), yaw 0, Portal Index 1 |
| Lighting | Template sky, sun, fog, clouds and sky sphere in the Lighting folder; 5 warm point lights in Lighting/Camp |

No spawn points, arena trigger or nav mesh bounds: nothing fights or walks here.

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Shop room about 25 to 30 m, mainly flat | 28 m floor, flat apart from the entrance slope and the soft bank |
| Entrance leads straight to the merchant, exits just past them | Merchant 24 m ahead of the player start; both exits past or beside the wagon |
| Camp is the landmark, visible from the entrance | Yes, checked with a screenshot |
| Warmer light, calmer music | Warm point lights at the camp; **music not set up** |
| Merchant has the cyan symbol, nothing red | Yes; nothing red |
| Counts as cleared on arrival, no arena trigger | Yes, no code change needed |
| Two exits; only the boss exit opens before the boss | Two portals; the room flow code rolls only a boss option there. Not tested in a run yet |
| Exits on different sides, passages bend to the same direction | Far and left, both leave facing +X |
| Standard doorway size, no World Partition, lighting grouped | Yes |

## Guesses

- Camp layout, wagon size and where the props stand.
- Exit positions and the 1 m high entrance.
- Tree spacing, and cliffs set further back than usual so the small room does not feel boxed in.

## Open points

- No DT_RoomsCPP row points here, so a run still picks the old Forest_Shop and the portals stay closed when playing
  this map directly. The swap: rename the old map, rename this one to Forest_Shop, then check the row.
- Buying, rerolling and both exits are untested in this map.
- No calm music, and the shop potion does not exist yet.
- Ground, dirt path and camp are plain blockout (art pass).
