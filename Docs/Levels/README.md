# Level descriptions

One file per room map. Each file records what the map is for, its layout (sizes, heights and positions), how it
compares with `Docs/LevelDesignDecisions.md`, what was guessed, and playtest notes. Update the file whenever the map
changes, and commit it together with the map.

Units: 1 m = 100 Unreal units. Coordinates are (x, y) in meters from the arena center. +X is the direction the player
enters and leaves (entrance at -X, exits at +X). +Y is to the player's right when facing +X.

| Map | Path | Status | Arena |
| --- | --- | --- | --- |
| [Forest_Room1](Forest_Room1.md) | `/Game/Levels/Stages/Forest_1/Forest_Room1` | Original room, World Partition on, not yet rebuilt | Landscape 126 m |
| [Forest_RoomClaudeTest](Forest_RoomClaudeTest.md) | `/Game/Levels/Stages/Forest_1/Forest_RoomClaudeTest` | Test 1: 40 m blockout. Playtested: too small, too enclosed | 40 m, flat |
| [Forest_ClaudeTest1](Forest_ClaudeTest1.md) | `/Game/Levels/Stages/Forest_1/Forest_ClaudeTest1` | Test 2: 50 m size test with a sloped bank | 50 m, flat |
| [Forest_ClaudeTest2](Forest_ClaudeTest2.md) | `/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2` | Test 3: 60 m sculpted Landscape with three height levels. Draft approved, nav not yet built | 60 m, rolling |
| [Forest_Boss_Claude](Forest_Boss_Claude.md) | `/Game/Levels/Stages/Forest_1/Forest_Boss_Claude` | Boss arena blockout for Gororan (not designed yet); BP_Boss_Test stands in. Nav not built | 70 m, mainly flat |

None of the test maps (including Forest_Boss_Claude) has a row in DT_RoomsCPP, so pressing Play spawns no waves (the room director uses placed
enemies only).
