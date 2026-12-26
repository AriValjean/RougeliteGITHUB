# Level descriptions

One file per room map. Each file records what the map is for, its layout (sizes, heights and positions), how it
compares with `Docs/LevelDesignDecisions.md`, what was guessed, and playtest notes. Update the file whenever the map
changes, and commit it together with the map.

Units: 1 m = 100 Unreal units. Coordinates are (x, y) in meters from the arena center. +X is the direction the player
enters (entrance at -X); exits sit on the far, left or right side, and their passages bend so the player leaves
facing +X. +Y is to the player's right when facing +X.

Portal placement: BP_BasePortal's origin is at its base, so its Z is the ground height. Its opening faces along Y at
yaw 0: use yaw 90 when the player walks toward +X, and yaw 0 when they walk toward -Y or +Y.

| Map | Path | Status | Arena |
| --- | --- | --- | --- |
| [Forest_Room1](Forest_Room1.md) | `/Game/Levels/Stages/Forest_1/Forest_Room1` | Map deleted on 2026-12-21 (commit `6e7bc474`), description kept for reference | Landscape 126 m |
| [Forest_RoomClaudeTest](Forest_RoomClaudeTest.md) | `/Game/Levels/Stages/Forest_1/Forest_RoomClaudeTest` | Test 1: 40 m blockout. Playtested: too small, too enclosed | 40 m, flat |
| [Forest_ClaudeTest1](Forest_ClaudeTest1.md) | `/Game/Levels/Stages/Forest_1/Forest_ClaudeTest1` | Test 2: 50 m size test with a sloped bank | 50 m, flat |
| [Forest_ClaudeTest2](Forest_ClaudeTest2.md) | `/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2` | Combat room "The Stump Falls" (rebuilt 2026-12-21 with custom meshes): clearing split by a stream, waterfall into a pool, arched bridge to a side pocket, giant stump. Exits far side and left side. Nav not built yet | 62 m, rolling, three levels |
| [Forest_Boss_Claude](Forest_Boss_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_Boss_Claude` | Boss arena blockout with Gororan's fight (built 2026-12-25, placeholder body). First playtested 2026-12-25. Nav built | 70 m, mainly flat |
| [Forest_BeachClaude](Forest_BeachClaude.md) | `/Game/Levels/Stages/Forest_1/Forest_BeachClaude` | Combat room "The Wreck Cove" (rebuilt 2026-12-21 with custom meshes): forest turning into a beach, a shipwreck in the surf between two headlands. Exits far side and left side. Playtested and fixed by the user | 62 m, rolling, three levels |
| [Forest_Shop_Claude](Forest_Shop_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_Shop_Claude` | Shop room blockout with the merchant's camp. The old Forest_Shop was deleted on 2026-12-21 | 28 m, flat, no enemies |
| [Forest_CaveEntrance_Claude](Forest_CaveEntrance_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_CaveEntrance_Claude` | Rebuilt 2026-12-24 with the LevelKit: carved cliff landmark, two forest exits and the cave mouth (open or blocked by a rockfall). Tested in Play In Editor, not by hand | 62 x 50 m, ledge, three levels |
| [Forest_CaveExit_Claude](Forest_CaveExit_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_CaveExit_Claude` | Combat room "First Light" (LevelKit, 2026-12-25): the way out of the caves. The player starts inside a cave and climbs into a wide clearing; stone arch landmark, rock slab, dell, three exits. Nav built, automatic fight passes, not played by hand | 62 x 58 m, starts 3.2 m below, three levels |
| [Forest_CaveRoom1_Claude](Forest_CaveRoom1_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_CaveRoom1_Claude` | Cave combat room blockout, the Sunken Village: imported cave rock, roof opening with a fig tree. Nav not checked | 60 m, round, three levels |
| [Forest_CaveRoom2_Claude](Forest_CaveRoom2_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_CaveRoom2_Claude` | Cave combat room blockout, the Mirror Cavern: imported cave rock, huge side opening, stream, pool and flooded low area. Nav not checked | 60 m, round, three levels |
| [Forest_CaveRoom3_Claude](Forest_CaveRoom3_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_CaveRoom3_Claude` | Cave combat room blockout, the Sunken Shrine: closed cave lit by fire, statue of a god, sacred pool with pillars. Nav not checked | 60 x 48 m, carved hall, three levels |
| [Forest_CaveShop_Claude](Forest_CaveShop_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_CaveShop_Claude` | Cave shop blockout, the Last Hearth: an abandoned temple hall where an old woman lives, violet crystals | 27 m, flat, no enemies |
| [Forest_CaveElite_Claude](Forest_CaveElite_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_CaveElite_Claude` | Elite cave room blockout, the Empty Cistern: drained basin under a well shaft, hanging great root, one exit up to daylight. Elite_EnemyTest stands in. Tested by the user | 60 m, round, three levels |
| [Forest_Elite_Claude](Forest_Elite_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_Elite_Claude` | Elite room "The Spore Hollow" (LevelKit, 2026-12-21): mushroom forest, murky bog bowl, two root mounds, Mother Cap landmark, three exits. Replaces Forest_EliteRoom1 once approved. Elite_EnemyTest stands in | 62 m, round, three levels |
| [Forest_Marsh_Claude](Forest_Marsh_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_Marsh_Claude` | Combat room "The Drowned Grove" (LevelKit, 2026-12-21, rocks and trees): marsh hollow with a shallow mere, drowned silver trunks as cover, granite and peat knolls, weeping willow on a lake island as landmark, three exits. Nav not built | 62 m, round, three levels |
| [Forest_Mill_Claude](Forest_Mill_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_Mill_Claude` | Combat room blockout: rocky plain under shallow water, ruined mill to fight in, river, three exits. Nav built, slimes reach every level | 60 m, rolling, three levels |
| [Forest_Lake_Claude](Forest_Lake_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_Lake_Claude` | Combat room blockout (rocks and trees): grassy hillside above a lake with a snowy mountain backdrop, beach path, two forest exits. Nav built, slimes reach every level | 70 m, rolling, three levels |
| [Forest_Start_Claude](Forest_Start_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_Start_Claude` | Start room blockout, the Fallen Warden: stone ring on a knoll at dawn, fallen stone giant and his planted sword, one carved gate. No enemies | Glade 44 x 30 m, knoll +2.4 m |

DT_RoomsCPP refers to every map in this table except Forest_Room1 (table file, 2026-12-24). Which rows can be picked depends on their
settings, see `Docs/RoomPaths.md`. `Forest_Grove_Claude` is also in the table, with Weight 0, and has no description here yet.
