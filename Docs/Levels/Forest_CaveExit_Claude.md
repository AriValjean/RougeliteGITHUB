# Forest_CaveExit_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_CaveExit_Claude`
**Status:** blockout, built on 2026-12-25 with the shared LevelKit after the user approved a 3D preview
(https://claude.ai/artifact/CGfXLb7j7WAKtqY6KkbMr2). Made as a copy of Forest_Marsh_Claude (no World Partition) with its room
content removed.
**Type:** combat room, wide clearing, "First Light". The way out of the cave system: the first surface fight after the third cave
fight or the cave elite. User's request: a lower entrance, so that it physically looks like the player comes out of a cave. Three
reference pictures: a wide pale arch with curved rock layers; a mossy hillside with an old gnarled tree over a dark opening; a leaning
mauve rock slab with birches and pines.
**Landmark and view feature:** the Sky Arch, a natural stone arch about 27 m tall on the far side, at (50, 4). Exit A runs under it.
**Table row:** `Forest_CaveExit1` in `DT_RoomsCPP`, Area Cave Exit, Weight 1.
**Generator:** `SourceArt/Scripts/Rooms/Forest_CaveExit_Claude.py` (layout data; cave, hill, arch, birches and pines in `extra_meshes`,
cave floor colors in `paint_extra`), built with `SourceArt/Scripts/LevelKit/` (see `Rooms/README.md`).
**Playtest result:** not played by hand yet.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_CaveExit_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices (actor `Landscape_0`) |
| Import values | Location 0, 0, 0; Rotation 0, 0, 0; Scale 100, 100, 100 |
| Material | `M_Blockout_CaveExitGround` with `/Game/Blockout/CaveExit/T_CaveExit_Ground`: grass with flowers, tan paths, bare rock in the cave |

## Layout

Angles and sides as in `Docs/Levels/README.md`: the player enters from -X, +Y is the player's right.

| Area | Height | Where |
| --- | --- | --- |
| Main floor | -0.8 to +1.0 m, gently rolling | Clearing 62 x 58 m (superellipse power 3) |
| Cave (start) | -3.2 m | x -52..-34, about 12 m wide. The walls close it off behind the player |
| The climb | -3.2 to 0 m | Grassy ramp 8 m wide, x -32.5 to -20.5 (about 15 degrees), out through the cave mouth |
| The Slab (raised) | +3.2 m | Right, center (8, 21.8), 22 x 14.6 m. Ramps 8 m wide from the west and the south |
| The dell (low) | -3.0 m | Left, center (6, -17), 20 x 15 m. Ramps 8 m wide at both ends |

Largest drop inside the walls 3.6 m. Walk check: PASS, 98.8% of the playable area reachable; all exits, portals, slab, dell and the back
of the cave reached. 95% of the main floor is under 19 degrees (this figure includes the ramps; the rule is about 15).

| Exit | Doorway | Style | Portal |
| --- | --- | --- | --- |
| A, far | (30.5, -1), main level | Root arch, under the Sky Arch | BP_BasePortal_ExitA_SkyArch at (58, 4), Portal Index 0 |
| B, left | (6, -29), low, out of the dell | Root arch | BP_BasePortal_ExitB_Dell at (32, -41), Portal Index 1 |
| C, right | (8, 28.5), high, over the slab | Stone arch | BP_BasePortal_ExitC_Slab at (33, 41), Portal Index 2 |

**Paths:** desire lines that pass the kit's path check. Exit B forks off at the top of the climb, exit C 13 m later; a faint trail
climbs the slab. Longest straight stretch 11.8 m; three Y-forks of 35 to 55 degrees.

**Cover (solid):** four rocks of 3 to 3.2 m at (-6, -6), (20, -6.5), (20.5, 10.5), (-20, 11) and two big trees at (-13, -23),
(-20.5, 20). At least 9 m apart and 4.6 m from the edge. Fewer than in other rooms on purpose: this is the open, wide clearing.

## Imported models

In `/Game/Blockout/CaveExit`; source files in `SourceArt/Meshes/CaveExit/*.fbx`. All placed at 0, 0, 0 with `M_Blockout_VertexColor`.

| Model | What it is | Collision |
| --- | --- | --- |
| SM_CaveExit_CaveHill, _CaveInside, _CaveRocks | The hill with curved rock layers around the mouth, the cave's walls and ceiling, boulders at its sides | Exact shape |
| SM_CaveExit_CavePlants, _OldTree | Vines over the mouth, moss and bushes on the hill, the gnarled tree on top | None |
| SM_CaveExit_SkyArch | The landmark | Exact shape |
| SM_CaveExit_ArchPlants, _Birches, _TallPines | Plants on the arch, birches by the cave and the edges, tall pines by the arch | None |
| SM_CaveExit_Edge, _Rocks, _TreeTrunks, _Gates | Kit pieces: rock faces, cover rocks, big tree trunks, doorways | Exact shape |
| SM_CaveExit_TreeCrowns, _Bushes, _Backdrop, _FarPines, _Cliffs, _Walls | Kit pieces | None (Walls: Pawn only, hidden) |

Trees: 159 Lake trees (`/Game/Blockout/Lake/SM_Lake_*`) from `Rooms/Forest_CaveExit_Claude/trees.json`.

## Gameplay actors

| Part | Details |
| --- | --- |
| Player start | (-45, 0) in the cave, facing +X |
| Room director | (-48, -3) |
| Arena trigger | BP_ArenaTrigger at (-18, 0), at the top of the climb, so the fight never starts while the player is in the cave |
| Spawn points (13) | (3, 21), (14, 21) on the slab; (0, -14), (11, -20) in the dell; (25, 6), (26, -7), (-21, -17), (-23, 14), (-3, -26), (16, 5), (-9, -9), (-14, 9), (21, 18) |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A` to `ExitSymbol_C`) over each doorway. Folder Gameplay/ExitSymbols |
| Nav mesh | Built and saved. Enemies walk into the cave |

## Light

| Part | Details |
| --- | --- |
| Sun, sky, fog | Unchanged from Forest_Marsh_Claude |
| `PP_CaveExit` | Post Process Volume, unbound: Min EV100 1, Max EV100 8. Without it the camera brightens the dark cave so much that everything outside turns white and hides the arch and exit A |
| `CaveLight_Back`, `CaveLight_Middle`, `CaveLight_Mouth` | Three point lights without shadows in Lighting/Cave (80, 70 and 45 candelas; cool at the back, warm at the mouth) |

To make the cave brighter or darker, change the three lights. Lower Min EV100 only a little: it changes how bright the outside looks from the cave.

## Tests (2026-12-25)

- Rule tests `Pathfinder.*`: 38 of 38 pass, with the new table row.
- Automatic room fight (`PathfinderRooms.Fight`, room 3 = all enemy types): passed. 66 s, three waves, at most 10 alive, 0 stuck, every
  enemy could reach the player. The map isn't in the list in `Tests/RoomFightTests.cpp` yet, so it was run with the package redirect
  described in `SourceArt/Scripts/Rooms/README.md`.
- Player standing at the start inside the cave: bomber, rusher, shooter and slime came in and hit the player. The melee enemy and the tank
  were not seen hitting the player there (the run ended first); in the arena both reach the player.
- Seen in game: the cave is readable, the arch and exit A are clear from the start.
- NOT tested: a run that reaches this room from the cave, the three exits in game, all four classes, playing by hand.

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Starting height varies (user rule 2026-12-25) | Starts 3.2 m below the arena |
| About 60 m, three height levels, ramps at least 4 m wide and at most about 30 degrees | 62 x 58 m; dell, main floor, slab; ramps 8 m |
| Every level has two ways in and out | Slab and dell: two ramps each |
| Solid objects at least 2.5 m tall and 4 m from walls and each other | 3 m and up, 4.6 m, 9 m |
| Nothing overhead below 6 m | In the arena yes. The cave mouth is about 8.8 m above the cave floor; its top is 5.6 m above the arena floor |
| The player sees the arena, the landmark and every exit from the entrance | From the top of the climb. From the cave: the landmark and exit A |
| 10 to 14 spawn points on every side and on raised areas | 13, including slab and dell |
| Paths are desire lines | Path check PASS |

## Guesses and open points

- Six solid objects instead of the usual 10 to 14. Watch in the playtest whether ranged enemies have too free a shot.
- Enemies follow the player back into the cave, where there is no cover. If players hide there, the cave mouth could close behind them.
- Chest and health shard spots are not placed yet (as in the other rooms).
