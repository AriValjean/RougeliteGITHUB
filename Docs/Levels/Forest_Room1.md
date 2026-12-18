# Forest_Room1

**Path:** `/Game/Levels/Stages/Forest_1/Forest_Room1`
**Status:** original first Forest combat room. Not changed by the blockout tests.
**DT_RoomsCPP row:** `Forest_Room1` (Combat, Generated waves, 3 waves) points at this map.

## What is in it

- World Partition is on (asset tag `LevelIsPartitioned=1`, external actors). The level design rules say room maps
  must not use World Partition, so step 1 of the Forest build plan is still open for this map.
- Landscape about 126 m across.
- 4 spawn points, 2 portals, 1 room director, 2 BP_BasicChest, 1 PlayerStart (rotated with a 37 degree roll).
- The Level Blueprint is not data-only (it contains nodes). The rules say no gameplay logic in the Level Blueprint;
  what it contains has not been checked.
- `Forest_2.umap` is an ObjectRedirector that points to this map.

## Open questions

Unfinished: step 1 of the Forest build plan (make Forest_Room1 a map without World Partition) is not done. World
Partition can't be switched off in place; the fix is a new map with the content moved over.


- Which test layout (or a mix) should replace this room, and whether to rebuild it without World Partition or
  start a new map and point the DT_RoomsCPP row at it.
