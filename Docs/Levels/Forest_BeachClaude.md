# Forest_BeachClaude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_BeachClaude`
**Status:** blockout. Built on 2026-12-18 from the Basic template, no World Partition. Map and Landscape committed in
`2c519c4c`.
**Type:** combat room, wide clearing with a ledge on each side and a low channel. Theme: the forest slowly turns into
a beach and coastline. The beach and sea are a backdrop behind the walls; the player fights on forest ground and
sandy ground.
**Landmark:** a shipwreck on the beach, visible from the entrance.
**View feature:** the coastline and open sea on the player's right.
**Playtest result:** not played yet.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_BeachClaude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Extent | 126 x 126 m, from -63 to +63 m on X and Y, 1 vertex per meter |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project); checked with traces after import (16 points, all within 0.4 cm) |

## Layout

The player enters from -X. The forest is on the left (-Y) and behind; the coast is on the right (+Y). The main floor
tilts gently down toward the coast, and the ground is meant to be painted in three bands across Y (art pass):
forest soil for y < -5, mixed soil and sand for y -5..12, sand for y > 12.

| Area | Height | Where |
| --- | --- | --- |
| Main floor | -1.2 to +1.5 m, steepest spot 10.7 degrees | x -31..31, y -31..31 (62 m), rounded corners (8 m radius). About +1 m on the forest side, -1 m on the coast side, with gentle rolls |
| Entrance terrace | +2.5 m | x -44..-34, y -6..6 |
| Entrance ramp | +2.5 down to the floor, 17 degrees | x -34..-26, y -3..3 (6 m wide) |
| Forest ridge (raised) | +4.0 m, 3.5 m above the floor around it | x -22..-8, y -32..-18, against the left wall |
| Ridge ramps | 22 to 23 degrees, 6 m wide | North: x -20..-14, y -18..-8. East: x -8..0, y -27..-21 |
| Sandstone bluff (raised) | +3.0 m, 3.0 m above the floor around it | x 16..28, y 18..31, against the coast wall, overlooking the beach |
| Bluff ramps | 22 to 25 degrees, 6 m wide | West: x 8..16, y 21..27. South: x 20..26, y 10..18 |
| Hollow (low) | -3.2 m, 2.4 m below the floor around it | x -24..0, y 14..36: a dry tidal channel that opens onto the beach strip |
| Hollow dune slopes | 16 and 20 degrees, 7 m wide | Both on its north side: x -20..-13 and x -8..-1, y 6..14 |
| Side pocket | -3.2 m | x -34..-24, y 19..29, at the hollow's west end. Planned spot for a cursed chest or secret |
| Dirt path | Groove 3 m wide, 15 cm deep | Entrance (-44, 0) to the ramp foot (-26, 0) to the fork at (0, -2); then (18, 2), (30, 8) to Exit A, and (6, -18), (8, -30) to Exit B |
| Exit A alcove | -0.4 m | x 31..44, y 5..11, far side (+X), near the shore |
| Exit B alcove | +0.9 m (about 1 m higher than Exit A) | x 5..11, y -44..-31, left side (-Y), into the woods |
| Forest rim (behind walls) | Rises to +6 to +7 m | Entrance side, left side and far side |
| Beach strip (playable) | -1 m at y 31 down to -3 m by y 40; dune bumps up to about 25 degrees | y 31..44 along the whole coast side (added 2026-12-18 at the user's request). The coast wall angles in front of the wreck: (-10, 44) to (-1.5, 37.8) to (15.7, 44) |
| Coast (behind walls) | Beach at -3 m, then under the sea from y 52 | +Y side beyond y 44, between two headlands |

Exits A and B are on different sides (far and left), 45 m apart between doorways, neither on the entrance side.

## Shapes placed on the Landscape

| Part | Details |
| --- | --- |
| Rock faces | Dark boxes on every step of 1 m or more: terrace front, entrance ramp sides, ridge faces and ramp sides, bluff faces (including its seaward face) and ramp sides, hollow north and east faces, dune slope sides, pocket walls. Folder Blockout/RockFaces |
| Entrance | Doorway 6 x 5 m at x -44 on the terrace, a large rock behind it hiding the corridor. Folder Blockout/Entrance |
| Exit A | Doorway 6 x 5 m at x 31, passage walls along both sides, and two blocks at the far end as a dog-leg (the passage already points +X). Folder Blockout/Exits |
| Exit B | Doorway 6 x 5 m at y -31, passage walls along both sides, end wall at y -47.5. Folder Blockout/Exits |
| Cover | 3 rock outcrops (2.6 to 3.0 m tall) at (-8, -12), (20, -16), (24, -3); 4 tree trunks (1.8 m wide, 10 m tall) at (-22, -7), (16, -6), (24, -22), (-1, -16); 1 driftwood pile (6 x 2 m, 2.6 m tall) at (10, 7). All at least 4 m from each other and the walls. Folder Blockout/Cover |
| Forest cliffs | 22 boxes beyond the walls on the entrance, left and far sides, tops 18 to 30 m above the floor. None on the coast side. Folder Blockout/Cliffs |
| Coast | Two headland cliffs (20 x 64 m, 26 m tall) with tips closing both ends of the beach; sea plane 600 x 320 m at -3.6 m (no collision); a driftwood log on the beach. Folder Blockout/Coast |
| Shipwreck | Hull 22 x 6 x 4 m, tilted, with a bow, three ribs, a leaning 13 m mast and a mast stump, at about (10, 46) on the beach. No collision. Folder Blockout/Landmark |
| Invisible walls | 59 BlockingVolumes, 13 m tall, along the floor outline (coast side out at y 44, on the beach) plus the terrace, both exit alcoves and the pocket. Block Pawn only; ignore Camera, Visibility and projectiles, so the coast stays in view. Folder Gameplay/InvisibleWalls |
| Materials | `/Game/Blockout/Materials/`: MI_Blockout_Rock (faces, outcrops), _Cliff (cliffs, headlands, passages), _Stump (trunks, driftwood), _Bridge (wreck), _Water (sea) |

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-40, 0) on the terrace, facing +X |
| Room director | (-40, -4) on the terrace |
| Spawn points (12) | Ridge top (-15, -25); edges (-25, -12), (-4, -29), (18, -24), (27, -10), (-25, 8), (14, -14), (10, 14), (6, 26); bluff top (22, 25); hollow (-12, 22), (-20, 27). All face the center |
| Portal Exit A | BP_BasePortal_ExitA_Shore at (40, 8), on the ground, yaw 90, Portal Index 0 (height and rotation fixed 2026-12-18) |
| Portal Exit B | BP_BasePortal_ExitB_Woods at (8, -40), on the ground, yaw 0, Portal Index 1 (height and rotation fixed 2026-12-18) |
| Nav mesh bounds | x -45..45 m, y -45..46 m, z -5.5..6.5 m. Nav is not built yet |
| Lighting | Template sky, sun, fog, clouds and sky sphere grouped in the Lighting folder |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Arena about 60 m across | 62 m across; 62 x 75 m including the beach strip on the coast side |
| Three height levels: low 2 to 4 m below, raised 2 to 4 m above | Hollow 2.4 m below; ridge 3.5 m and bluff 3.0 m above |
| Ramps at least 4 m wide, no steeper than about 30 degrees | 6 to 7 m wide, 16 to 25 degrees |
| Main floor rolls and tilts up to about 15 degrees | 10.7 degrees at most on the grass and soil; **the beach strip's dune bumps reach about 25 degrees** |
| Rock face on every height step of 1 m or more | Terrace, ridge, bluff, hollow, pocket and all ramp sides |
| Exits on different sides (far, left or right; not the entrance side), user asked for at least 30 m apart | Far side and left side, 45 m apart, about 1 m apart in height |
| Dirt path from the entrance that splits toward each exit | Groove from the entrance to the fork at (0, -2), one branch to each exit. Painting comes in the art pass |
| From the entrance: whole arena, landmark, both exits | Checked with a screenshot from the terrace: floor, both exit frames, ridge, hollow, wreck and sea in view |
| One large view feature, different per room | Coastline and open sea |
| One landmark unique to the room | Shipwreck |
| Side pockets: zero to two | One pocket at the hollow's west end |
| Solid objects at least 2.5 m tall, 4 m from each other and the walls | 2.6 m and taller; spacing checked |
| Nothing overhead below 6 m; no required jumping; no deadly falls | Nothing overhead; every level reached by ramps; drops 3.5 m at most, except the bluff's seaward face, about 4.2 m down to the beach strip |
| Spawn points: 10 to 14, all sides, raised areas | 12, on all sides, both raised areas and the hollow |
| Cliffs 15 to 30 m tall beyond the edge, open sky; view past the edge blocked | Forest sides: cliffs 18 to 30 m. Coast side: the view is the sea, closed by headlands |
| Water is walkable or blocked; blue plane in blockouts | Sea behind the walls, plane without collision |
| Ground painted in bands (dirt, grass, sand, rock) | Three bands planned (soil, mixed, sand); painting comes in the art pass |
| No World Partition; lighting grouped | No World Partition; Lighting folder |

## Guesses

- Exit positions (user said they can change later): Exit A along the shore, Exit B into the woods.
- The hollow as an open channel toward the beach, with the sea visible through the invisible wall.
- Ridge, bluff and hollow sizes; where the cover objects stand.
- Sea height (-3.6 m), headland size and wreck size.

## Open points

Unfinished as of 2026-12-18 (nav mesh and per-level work put on hold by choice):

- Nav mesh not built (Build > Build Paths); enemy pathing onto the ridge, bluff and into the hollow is untested.
- No DT_RoomsCPP row points here, so a run never picks this room and Play spawns no waves.
- Passage bends: Exit B's passage runs straight -Y and ends in a wall; the turn toward +X isn't built, because the
  Landscape corridor only goes straight. Exit A's dog-leg is only two blocks. Both wait for the walk-through passages.
- Ground bands (soil, mixed, sand) and the dirt path are not painted yet (art pass).
- The coast view only works while the walls on the coast side stay invisible. The camera can pass through them.
- Beach strip (added after the first blockout): dune bumps reach about 25 degrees (rule: about 15) and the bluff's
  seaward face is about 4.2 m (rule: 4 m at most). Fix by smoothing the beach profile in the heightmap and
  reimporting, if playtests show it matters. No spawn points or cover on the strip yet.
- The side pocket is empty (planned cursed chest or secret spot).
- Rock faces are rough boxes; some steep Landscape edges may still show.
- Not yet played with any class.
