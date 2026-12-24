# Forest_CaveEntrance_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_CaveEntrance_Claude`
**Status:** blockout. Built on 2026-12-18 from the Basic template, no World Partition. Nav mesh built on 2026-12-22.
**Type:** combat room, ledge arena, with one exit into the cave system (Forest_Cave_Entrance in
`Docs/LevelDesignDecisions.md`). Takes that name once approved.
**Landmark:** a tall carved cliff with windows and doors along the far and right sides (Ghar il-Kbir and Cappadocia look).
**Playtest result:** started in Play In Editor on 2026-12-18 and loads without errors. No fight tested yet.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_CaveEntrance_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Extent | 126 x 126 m, from -63 to +63 m on X and Y, 1 vertex per meter |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project). Checked with 812 traces after import: 799 within 1 cm, the other 13 hit planned pillar bases and ramp-side rock |

## Layout

| Area | Height | Where |
| --- | --- | --- |
| Arena floor | -0.8 to +0.7 m, slopes up to 13 degrees | About 60 x 49 m with cut corners (about 2,680 m2) |
| Entrance terrace | +2.5 m | x -44..-34, y -6..6. Ramp 6 m wide down to x -25 |
| High ledge | +3.5 m | Left side, x -6 to about 20, y -25..-14. About 10% of the floor. Ramps 6 m wide at both ends |
| Low basin | -3.5 m | Far right, x 3..30, y 0..24. About 21% of the floor. Ramps 7 m wide on its west side (3, 10.5) and north side (25.5, 0) |
| Side room | -3.5 m | Carved room off the basin, x 11..19, y 24..31 |
| Exit A, cave | Doorway -4.1 m, passage down to -6.5 m | Cave mouth on the far side (30, 10.5), 14 m wide. Passage turns right at x 42, then leaves toward +X at x 60 |
| Exit B, surface | Doorway +3.4 m, passage up to +5.5 m | Left side (4, -25), from the ledge. Passage turns toward +X and ends at x 26 |
| Dirt path | Shallow groove | Entrance, then splits at (-20, 0) toward each exit |

Ramps are 21 to 24 degrees. The exits are on different sides and about 7 m apart in height.

## Shapes placed on the Landscape

| Part | Details |
| --- | --- |
| Carved cliff | Pale stone blocks with rounded tops, 13 to 28 m tall. 31 dark windows and doors (visual only). Folder Blockout/CarvedCliff |
| Cave warning | Two posts with horned skulls and two lit braziers at the cave mouth. Folder Blockout/CaveWarning |
| Solid cover | 8 objects: 2 pillars (3 m and 7 m), 3 boulders, 3 trees. Closest pair 6.3 m apart, closest to the wall 4.1 m. Folder Blockout/Cover |
| Doorways | 6 x 5 m: entrance at x -44, Exit A at x 36, Exit B at y -25.6 |
| Rock faces | On the basin, ledge, ramps and surface passage. Folder Blockout/RockFaces |
| Forest | 62 trees and 8 cliffs on the left side and behind the entrance. Folders Blockout/Trees and Blockout/Cliffs |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A`, `ExitSymbol_B`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Invisible walls | 53 BlockingVolumes, 13 m tall. Block Pawn only. Folder Gameplay/InvisibleWalls |
| Materials | `/Game/Blockout/Materials/`: new _Stone and _Dark, plus existing ones |

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-41.5, 0), facing +X |
| Room director | (-40, -4) |
| Arena trigger | BP_ArenaTrigger at (-27, 0), 6 m deep, 90 m wide: the waves start when the player walks through it |
| Spawn points | 12 BP_SpawnPoint: 2 on the ledge, 3 in the basin, 7 on the main floor |
| Portal Exit A | BP_BasePortal_ExitA_Cave at (40, 10.5), yaw 90, Portal Index 0 |
| Portal Exit B | BP_BasePortal_ExitB_Surface at (4, -33), yaw 0, Portal Index 1 |
| Nav mesh bounds | x -46..61, y -43..32, z -9..9 |
| Lighting | Template sky, sun, fog and clouds in the Lighting folder; 2 warm point lights in Lighting/Cave |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| One exit is the cave: lower, looks like a cave mouth | Yes, -4.1 m against +3.4 m for the surface exit |
| Warning that caves are harder | Skull posts and braziers |
| Ledge arena about 60 x 45 m, high ground on at most a quarter | 60 x 49 m, ledge about 10% |
| Three height levels, ramps at least 4 m wide and about 30 degrees at most | Yes: 6 to 7 m wide, 24 degrees at most |
| Solid objects at least 2.5 m tall, 4 m from each other and from the wall | Yes |
| 10 to 14 spawn points | 12 |
| Exits on different sides, passages bend to the same direction | Far and left, both leave facing +X |
| Standard doorway size, no World Partition, lighting grouped | Yes |

## Guesses

- Which side each exit is on, and the size of the basin, ledge and side room.
- Skulls and braziers as the warning.
- Spawn point positions.

## Open points

- Row `Forest_Room6` in DT_RoomsCPP, Area Cave Entrance, Cave Portal Index 0: Exit A always leads into the cave, and is open in 50% of
  the runs. When it is closed, nothing in the map shows it yet and only Exit B is left. Tested both ways on 2026-12-24.
- To do (rules of 2026-12-24, see `Docs/RoomPaths.md`): a third exit on the right side, and a rockfall in the cave mouth when it is closed.
- The generator script of this map is lost. The path is a simple cross-like split, which the newer path rule no longer allows.
- Tested automatically on 2026-12-22 (nav mesh built, every spawn point reaches the arena, all Forest enemy types fight without getting stuck). Not yet playtested by hand.
- Not decided: is this the Forest ledge room, or an extra room on top of the planned five?
- Ground, path and cliff are plain blockout (art pass).
