# Forest_RoomClaudeTest

**Path:** `/Game/Levels/Stages/Forest_1/Forest_RoomClaudeTest`
**Status:** test 1 (40 m baseline). Built on 2026-12-16 from the Basic template, no World Partition. Committed in `1ed4cba4`.
**Type:** wide clearing. Simple shapes only, flat box floor.
**Playtest result:** felt too small and too enclosed. This led to the 60 m baseline in the design document.

## Layout

| Part | Size and position |
| --- | --- |
| Floor | Box 61 x 50 m |
| Arena wall | Ring of 16 walls, 8 m tall, inner radius 20 m (40 m arena) |
| Entrance terrace | 9 x 8 m at 2 m high, ramp 8 m long (about 16 degrees) |
| Doorways | 6 x 5 m (one standard size) |
| Exits A and B | y = -7.65 m and +7.65 m, passages to x 28.5 m, portals at (25, -7.65) and (25, 7.65) with Portal Index 0 and 1 |
| Landmark | Giant stump: cylinder 6 m across, 5 m tall, at (0, 12.5) |
| Rocks | 3 boxes, 3 x 3 x 4 m, at (-5, -12.5), (7.5, -11.5), (-9, 10) |
| Spawn points | 10, 16 m from the center |
| Player start | (-26, 0) on the terrace, 2.9 m high |
| Room director | (0, 0) |
| Nav mesh bounds | 61 x 50 x 12 m |

## Checks done

- Ramp heights run 2 m down to 0. Rays from the center escape only through the exit passages.
- Not confirmed: the nav mesh (its bounds read zero when checked).
- Play logged "InteractionManager on BP_BasePortal: no capsule/primitive root to detect overlaps" for both portals.

## Guesses

- Doorway size 6 x 5 m, terrace layout, rock positions.

## Open points

Superseded by the 60 m decision (Forest_ClaudeTest2); kept for reference. Unfinished:

- Nav mesh not confirmed (its bounds read zero when checked).
- Both portals log "InteractionManager on BP_BasePortal: no capsule/primitive root to detect overlaps". This is in
  BP_BasePortal itself, so it likely affects every room that uses it.
- DT_RoomsCPP refers to this map (seen in the table file, 2026-12-24). Its row settings were not checked. No chests.
