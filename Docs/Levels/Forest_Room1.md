# Forest_Room1

**Path:** `/Game/Levels/Stages/Forest_1/Forest_Room1`
**Status:** map deleted on 2026-12-21 (commit `6e7bc474`). It was the original first Forest combat room. This file is kept for reference.
**DT_RoomsCPP:** the table no longer refers to this map (table file, 2026-12-24).

## What is in it

- World Partition is on (asset tag `LevelIsPartitioned=1`, external actors). The level design rules say room maps
  must not use World Partition, so step 1 of the Forest build plan is still open for this map.
- Landscape about 126 m across.
- 4 spawn points, 2 portals, 1 room director, 2 BP_BasicChest, 1 PlayerStart (rotated with a 37 degree roll).
- The Level Blueprint is not data-only (it contains nodes). The rules say no gameplay logic in the Level Blueprint;
  what it contains has not been checked.
- `Forest_2.umap` was an ObjectRedirector to this map. The file is still in the project.

## Open questions

Unfinished: step 1 of the Forest build plan (make Forest_Room1 a map without World Partition) is not done. World
Partition can't be switched off in place; the fix is a new map with the content moved over.


- Which test layout (or a mix) should replace this room, and whether to rebuild it without World Partition or
  start a new map and point the DT_RoomsCPP row at it.
