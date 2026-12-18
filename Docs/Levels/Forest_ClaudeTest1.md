# Forest_ClaudeTest1

**Path:** `/Game/Levels/Stages/Forest_1/Forest_ClaudeTest1`
**Status:** test 2 (50 m size test, overriding the 40 m rule of the time). Built on 2026-12-17 from the Basic template,
no World Partition. Committed in `108789bf`.
**Type:** wide clearing. Simple shapes only, flat box floor, 8 m walls replaced by a 2 m sloped bank and tree trunks.

## Layout

| Part | Size and position |
| --- | --- |
| Floor | Box 90 x 90 m |
| Walkable area | About 80 m long (entrance door to exit ends) x 58 m wide (top of the bank) |
| Arena | Flat, 50 m across (25 m from the center) |
| Bank | 2 m high, rising from 25 to 29 m from the center (about 27 degrees), 24 sloped blocks |
| Flat strip behind the bank | 2 m high, from 29 to about 45 m out |
| Trees | 95 trunks, 8 to 12 m tall, 1 to 1.5 m thick, 3 staggered rows at about 33, 36.5 and 40 m, about 6 m apart |
| Invisible walls | 30 volumes, 12 m tall, at the top of the bank (29.5 m) and around the entrance and exit lanes. Block Pawn only, ignore Camera and Visibility |
| Landmark | Giant stump: 8 m across, 6 m tall, center at (0, 27), set into the bank. Arena-side face 23 m from the center |
| Rocks | 2, each 3 x 3 x 4 m, at 240 and 300 degrees. Centers 19.5 m out, inner faces 18.0 m out |
| Entrance | Terrace 9 x 8 m at 2 m, ramp 8 m wide and 7 m long (about 16 degrees), doorway 6 x 5 m at x -38 m |
| Exits | Ramps 7 m wide, 7 m long (about 16 degrees) at +/-15 degrees. Doorways 6 x 5 m. Portals at (35, -7) and (35, 7). Exit centers 14 m apart |
| Spawn points | 10, all 20 m from the center |
| Player start | (-34, 0) on the terrace, facing +X |
| Nav mesh bounds | 81 x 62 x 14 m |

## Checks done

- Nothing solid within 18.0 m of the center (180 traces).
- Bank profile even all the way round. Ramps measured end to end.

## Guesses and open points

Superseded by the 60 m decision (Forest_ClaudeTest2); kept for reference. Unfinished, and only worth doing if this
layout is reused:

- Bank slope (27 degrees), strip depth and tree spacing.
- The first tree row is 3.5 to 4 m behind the invisible wall, slightly under the 4 m camera rule.
- Not tested in play: whether walls stop pawns and let the camera through; enemy pathing (no waves).
- No chests placed.
