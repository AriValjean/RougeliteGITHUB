# Room paths: which room can follow which

Started 2026-12-24. The rules are in the Claude Doc "Run rules" (https://claude.ai/artifact/KUCMgHa3k6V6LPLtEvWCqY), which is also the
baseline for encounters, rewards and progression. This file is the build status.

## Why

Every Forest room sat in one pool, so cave rooms showed up on the surface and the other way around. The boss was offered next to the
shop, so the shop could be skipped. At most two exits ever opened.

## How it works (`Source/PathfinderOtherEarth/RoomFlow`)

- `RoomPathPlanner`: all rules, without world or assets. `URoomFlowSubsystem` gives it the tables and opens the rooms.
- `DT_RoomsCPP` → **Area**: Surface, Cave Entrance, Cave, Cave Exit. Never mixed. Cave Entrance rows also have **Cave Portal Index**: the exit
  that is the cave mouth.
- `DT_StagesCPP`: Min Rooms Before Boss, Max Exits, and Cave Open Chance, Cave Entrance Max Room, Cave Fights, Cave Shop Chance, Max Cave
  Shops, Rooms After Cave.
- Exits are matched by Portal Index (`FPortalOption::Find`), no longer by their place in the list, so an exit in the middle can stay closed.
  The game counts the portals in the level: a room with three opens three.
- In the cave, Portal Index 0 is the lower exit (deeper, elite) and 1 the upper one (the way out after the third fight).
- `Is Cave Open` (Room Flow Subsystem) is known as soon as the cave entrance room loads. The rockfall uses it.
- A stage without a Cave Exit room uses a normal surface fight as the way out. The Forest has one: `Forest_CaveExit1`.
- The cave entrance after the 4th room is only used when no other fight is left, with its mouth blocked, so no room has to repeat.
- Console: `Rooms.ForceCave 1` (always open), `2` (always blocked), `0` (normal). Set it before entering the room.
- Tests (`Tests/RoomPathTests.cpp`, `Pathfinder.RoomPath.*`): Forest and Early simulate runs; Tables checks the real tables and that every
  room in the pool has a portal and a room director.

## Status

- [x] C++ and tests. In a separate copy: 40,000 simulated runs without a broken rule, 6 to 11 rooms before the boss
- [x] Cave symbol `T_Guide_Cave` (drawn by `SourceArt/Scripts/Icons/guidance.py`)
- [x] Rider build in the real project (2026-12-24)
- [x] Table values: Area for the cave rows and the entrance, Forest_Room7 (Grove: no portals, director or spawn points) Weight 0, Forest Min Rooms
      Before Boss 6, six Room Budgets (55 to 65, 60 to 75, 65 to 80, 70 to 85, 70 to 90, 75 to 95; later rooms use the last one)
- [x] Rule tests in the editor: `Pathfinder.RoomPath.Tables` failed on `Jungle_Shop` (no room director). Fixed 2026-12-25: BP_RoomDirector added,
      the shop clears and opens its portal in a hidden game run. It still has no shopkeeper
- [x] Played by console in the editor, cave open: entrance, cave fights 2, 3 and 1, cave elite, way out, two Forest fights, shop, boss exit. Cave blocked:
      the mouth's portal stays closed. Symbols, compass and prompt show the cave. Not yet played by hand
- [x] Cave entrance map: third exit on the right side and the rockfall (`BP_CaveRockfall`, one map, not two). Built and tested in
      Play In Editor on 2026-12-24, both open and blocked. Not played by hand yet
- [x] Cave exit map `Forest_CaveExit_Claude` (row `Forest_CaveExit1`), built 2026-12-25 after the user approved the preview. Rule tests and the
      automatic room fight pass. Not tested: a run that reaches it from the cave, playing by hand
- [ ] Playtest: one run with the cave, one without. Watch the difficulty: 0.5 levels per room adds up in long runs
