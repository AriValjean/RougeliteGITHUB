# Forest_Boss_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_Boss_Claude`
**Status:** first boss arena blockout. Built on 2026-12-18 from the Basic template, no World Partition. Empty map
committed in `abb6ec37`, Landscape in `20881e99`.
**Type:** soulslike boss arena: one large, mainly flat circle with a soft raised edge and cliffs all around.
**Boss:** Gororan (`BP_Boss_Gororan`, about 5.4 m tall, placeholder body), placed 2026-12-25. Moves and numbers:
https://claude.ai/artifact/PvL57Az3B7qmr6hE59vx8s
**Landmark:** a giant broken tree trunk behind the exit, its roots framing the stage portal.
**Replaces:** the old Forest_BOSS (World Partition on), deleted on 2026-12-21 (commit `6e7bc474`).
DT_RoomsCPP refers to this map.
**Playtest result:** the automatic fight test passes, and the user played it on 2026-12-25. Halo, the pushes and the sword timing were fixed after
that (see the doc's tuning log). Second playtest the same day as Rogue: feels good, and leaving the arena works.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_Boss_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices (Epic recommended size), 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Extent | 126 x 126 m, from -63 to +63 m on X and Y, 1 vertex per meter |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project); checked with traces after import (12 points, all within 0.4 cm) |

## Heights

| Area | Height | Where |
| --- | --- | --- |
| Fighting floor | -0.4 to +0.4 m, steepest spot 5.3 degrees | Circle of radius 35 m (70 m across), centered on the origin. Flat around the ramp foot, the boss start and the exit |
| Soft bank | Rises 1 m, about 20 degrees | From 35 m to 39 m from the center. Invisible walls at 38.5 m (77 m walkable) |
| Behind the walls | Rises to +6 m by 46 m from the center | Under the cliffs |
| Entrance terrace | +2.0 m | x -48..-38, y -7..7 (10 x 14 m) |
| Entrance ramp | +2.0 down to 0, 14 degrees | x -38..-30, y -3..3 (6 m wide, 8 m long) |
| Exit alcove | 0 m | x 35..48, y -6..6, cut through the bank and rim |

## Shapes placed on the Landscape

| Part | Details |
| --- | --- |
| Rock faces | Dark boxes on every step of 1 m or more: terrace front on both sides of the ramp, terrace sides, ramp side walls (2 m down to 0), exit alcove sides and back. Folder Blockout/RockFaces |
| Fog gate (entrance) | Doorway 6 x 5 m at x -48 on the terrace: two posts, a lintel and a closed panel. A large rock behind it and two flanking rocks hide the corridor. Folder Blockout/Entrance |
| Exit | Doorway 6 x 5 m at x 44 in the alcove. Folder Blockout/Exit |
| Giant trunk | Cylinder 12 m wide, 30 m tall at (55, 0), base on the rim behind the alcove; four roots (11 x 3 x 3 m) and two filler cliffs beside it. All outside the walls. Folder Blockout/Landmark |
| Stone pillars | 4 cylinders 3 m wide at 30 m from the center on the diagonals: (19.3, 23.0) 2.8 m tall, (-19.3, 23.0) 2.5 m, (-19.3, -23.0) 3.0 m, (19.3, -23.0) 2.6 m. About 7 m from the wall and 39 m apart. Folder Blockout/Pillars |
| Cliffs | 14 boxes in a ring 52 m from the center (9 m deep), tops 18 to 30 m above the floor, open sky above. Closed all round with the gate rocks and trunk. Folder Blockout/Cliffs |
| Invisible walls | 58 BlockingVolumes, 13 m tall, along the 77 m circle plus the terrace and alcove edges. Block Pawn only; ignore Camera, Visibility and projectiles. Folder Gameplay/InvisibleWalls |
| Materials | `/Game/Blockout/Materials/`: MI_Blockout_Rock (faces, gate rocks), _Cliff (cliffs, pillars, gate panel), _Stump (trunk, roots) |

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-44, 0) on the terrace, facing +X |
| Boss | BP_Boss_Gororan at (20, 0), scale 3, facing the entrance. Waits, and can't be hurt, until the arena trigger. The placed copy's Max Walk Speed is 450. Starts underground and rises in the intro |
| Arena trigger | BP_ArenaTrigger at (-28, 0), just past the ramp foot, Y scale 2.9. Starts the fight |
| Boss gate | BP_BossGate at (-36, 0) on the ramp. Wall of starlight: closes when the fight starts, opens when the room is cleared |
| Spawn points (6) | For adds the boss may summon: 31 m from the center at 20, 90, 160, 200, 270 and 340 degrees, facing the center |
| Room director | (-44, -5) on the terrace |
| Stage portal | BP_BasePortal at (44, 0), on the ground, yaw 90, Portal Index 0, in the exit alcove (height and rotation fixed 2026-12-18) |
| Nav mesh bounds | x -49..48 m, y -40..40 m, z -5..12 m. Nav built 2026-12-25 (rebuild with Build > Build Paths after moving anything solid) |
| Lighting | Template sky, sun, fog, clouds and sky sphere grouped in the Lighting folder. The boss intro turns it to night while playing, the final blow back to day |
| Room director | Clear Delay 4.2 s, so the exit opens after the final blow (4 s) |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Boss arenas are clearings of about 70 m | 70 m floor, 77 m to the walls |
| Boss arenas are mainly flat, gentle slopes at most; no three height levels needed | -0.4 to +0.4 m, 5.3 degrees at most; height only at the bank, terrace and rim |
| Cliffs and scenery stay outside the fighting floor | Cliffs, trunk and gate rocks all sit behind the walls |
| Few or no solid objects in a boss arena | 4 pillars at the edge; middle 50 m empty |
| Solid objects at least 2.5 m tall, 4 m from each other and the wall | 2.5 to 3.0 m tall, about 7 m from the wall, 39 m apart |
| Rock face on every height step of 1 m or more | Terrace, ramp sides and alcove |
| Ramps at least 4 m wide, no steeper than about 30 degrees | 6 m wide, 14 degrees |
| Cliffs 15 to 30 m tall beyond the room edge, open sky | Tops 18 to 30 m above the floor |
| Nothing overhead below 6 m | Nothing overhead at all |
| Entrance overlooks the arena; enter and leave facing +X | Terrace 2 m up with the whole floor, the boss, the trunk and the exit in view; exit at +X |
| Standard doorway size | 6 x 5 m (same as the earlier tests) |
| One landmark unique to the room | Giant trunk (the stump is used in ClaudeTest2) |
| Portals stay for moving to the next stage after a boss | One stage portal; boss rooms have no two-exit choice |
| No World Partition; lighting grouped | No World Partition; Lighting folder |

## Guesses

- Gororan's needs: arena size, pillar count and the soft bank are generic choices for a large boss of unknown type.
- Pillars as the only cover, for breaking line of sight against ranged attacks. Remove them if Gororan charges through
  the arena or if they block the camera.
- Six add spawn points, in case the boss summons enemies.
- Terrace height (2 m) and fog-gate position.
- Trunk size and cliff heights.

## Open points

Unfinished as of 2026-12-25:

- DT_RoomsCPP refers to this map (seen in the table file, 2026-12-24). Its row settings were not checked.
- **Fog gate: lock-in decided on 2026-12-24.** The player is locked in once the fight starts, by a wall of starlight. Older notes: Today it is only shapes (posts, lintel, closed panel). Proposed purpose: a warning
  before the boss, sealing the player in once they walk down the ramp (no running back into the passage), the trigger
  for the boss intro (same arena trigger as "waves start when the player enters the arena"), and hiding the passage
  while the old room unloads. Still to decide: whether the player is locked in at all, and its Forest look (mist,
  roots growing over the doorway, a stone slab or thorns). If there is no lock-in, rename the BO_Gate shapes to
  Entrance.
- **Gororan: the fight and the three cinematics are built (2026-12-25); playtested, the intro is now 7 s.** Still to revisit: the arena size, the pillars (remove
  them for a big charger, keep them for a ranged boss), the soft bank and the add spawn points.
- The boss gate's look was toned down after an editor capture and not looked at again.
- The test confirms the room clears and the gate opens when Gororan dies. Moving on to the next stage works (user, 2026-12-25).
- Rock faces are rough boxes; some areas of the terrace blend still show steep Landscape.
- Played with Ranger and Rogue. Not yet played with Wizard or Warrior.
