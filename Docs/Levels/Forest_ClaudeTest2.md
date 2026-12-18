# Forest_ClaudeTest2

**Path:** `/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2`
**Status:** test 3 (60 m baseline, three height levels, sculpted Landscape). Built on 2026-12-17/18 from the Basic
template, no World Partition. Landscape committed in `1b909412`, blockout shapes in `19eb7a35`.
**Type:** wide clearing split by a shallow stream, with a waterfall, an arched bridge and a side pocket.
**View feature and landmark:** waterfall from a 22 m cliff into a pool; giant stump at the far edge.
**Playtest result:** "looks like a good draft" (first look in the editor, not yet played with all four classes).

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_ClaudeTest2.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices (Epic recommended size), 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Extent | 126 x 126 m, from -63 to +63 m on X and Y, 1 vertex per meter |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Generator | Python script (kept outside the project); every height below comes from it and was checked with traces after import (11 points, all within 0.4 cm) |

## Height levels

| Level | Height | Where |
| --- | --- | --- |
| Low | Stream bed and pool at -3.6 m (2.8 to 3.8 m below the banks) | Stream from the pool at (-12, 38) through (-6, 21), (4, 19), (14, 20), (24, 22), leaving the room at about (30, 25). Bed 6 m wide |
| Main floor | Rolls between -0.9 and +1.3 m, steepest spot 11.7 degrees | Most of the 60 m circle; tilts up gently toward the stump side (-Y) |
| Raised | Outcrop A +3.6 m (2.4 to 3.5 m above its surroundings), Outcrop B +3.4 m (2.5 to 3.4 m above) | A: top x -20..-10, y -21..-13. B: top x 12..22, y -21..-13. Each top 10 x 8 m |
| Entrance terrace | +3.0 m | x -45..-31, y -6..6 (14 x 12 m) |
| Behind the walls | Rises to +6 m over 8 m | Outside the playable area, under the cliffs |

## Connections (ramps and slopes)

| Connection | Width | Slope |
| --- | --- | --- |
| Outcrop A east ramp (x -10 to -2) | 6 m | about 23 degrees |
| Outcrop A north ramp (y -13 to -4) | 6 m | about 24 degrees |
| Outcrop B west ramp (x 12 to 4) | 6 m | about 22 degrees |
| Outcrop B north ramp (y -13 to -5) | 6 m | about 20 degrees |
| Entrance ramp (x -31 to -22) | 8 m | about 22 degrees |
| Stream, gentle bank at x -4 (arena side) | 8 m | about 18 degrees |
| Stream, gentle bank at x 20 (arena side) | 8 m | about 17 degrees |
| Stream, gentle bank at x 18 (pocket side) | 8 m | about 14 degrees |
| Bridge (arena to side pocket) | 6 m walkway | 15 degrees (south ramp), 24 degrees (north ramp) |

## Shapes placed on the Landscape

| Part | Details |
| --- | --- |
| Rock faces | Dark boxes on every height step of 1 m or more: outcrop sides, ramp side walls, terrace front, steep stream banks, pool edge, ends of the gentle banks. Folders Blockout/Outcrops, Blockout/Entrance, Blockout/Stream |
| Bridge | Arched: solid ramps 9 m long at each end, flat top 11 m long at +3.0 m (y 14 to 25), centered on x 8 m. Walkway 6 m between railings 1 m tall (8 m wide in total). Underside 6.0 m above the stream bed (checked with a trace) |
| Side pocket | About 23 x 14 m across the stream (x -4..30, y 24..41), near 0 m. Reached by the bridge or by the gentle bank from the stream |
| Water | Blue planes 0.1 m above the stream bed and in the pool (-3.5 m). They still have collision (see open points) |
| Waterfall | Blue plane 6 m wide from +22 m down to the pool, in front of the north cliff at y 44.6 m |
| Cliffs | 12 boxes on the +6 m ground behind the walls, tops at +18 to +30 m above the main floor (12 to 24 m above their base). Open sky above. Folder Blockout/Cliffs |
| Giant stump | Cylinder 8 m across, top 6 m above the arena-side ground, at (3, -31), built into the edge |
| Entrance | Doorway 6 x 5 m at x -45 m on the terrace (closed panel), rock masses flanking the terrace and behind the door |
| Exits | Two lanes 7 m wide at y -7 and +7 m, from x 34 to 47 m, with a cliff divider and outer walls. Doorways 6 x 5 m at x 47 m. Portals at (44, -7) Index 0 and (44, 7) Index 1, on the ground, yaw 90 (height and rotation fixed 2026-12-18) |
| Invisible walls | 82 BlockingVolumes, 13 m tall, along the edge of the playable area (including across the stream outflow and the lane ends). Block Pawn only; ignore Camera, Visibility and projectiles. Folder Gameplay/InvisibleWalls |
| Materials | `/Game/Blockout/Materials/`: MI_Blockout_Rock, _Cliff, _Water, _Bridge, _Stump (children of BasicShapeMaterial) |

## Gameplay actors

| Actor | Details |
| --- | --- |
| Spawn points (12) | (-18, 9), (-24, -9), (-5, -26), (11, -27), (25, -11), (28, 2), (27, 11) on the main floor; (-15, -17) and (17, -17) on the outcrop tops; (-3, 20.4) and (22, 21.6) in the stream bed; (18, 35) in the side pocket. Outcrop and stream points use Scatter Radius 1.5 m. All face the center |
| Room director | (0, -5) |
| Player start | (-40, 0) on the terrace, facing +X |
| Nav mesh bounds | x -46..48 m, y -36..45 m, z -6..12 m |
| Test enemies | 6 BP_EnemyBase in folder Test_NavCheck_DELETE (stream, pool, both outcrops, pocket, exit area). Remove after the nav test |

## Comparison with the rules (Docs/LevelDesignDecisions.md, section 3)

| Rule | This map |
| --- | --- |
| Fighting floor about 60 m across | 60 m circle, plus the side pocket and stream to about 70 m on Y |
| Main floor rolls and tilts up to about 15 degrees | Up to 11.7 degrees, height range 2.2 m |
| Three height levels: low 2 to 4 m down, raised 2 to 4 m up | Stream 2.8 to 3.8 m down; outcrops 2.4 to 3.5 m up |
| Ramps at least 4 m wide, no steeper than about 30 degrees | 6 to 8 m wide, 14 to 24 degrees |
| Every level has at least two ways in and out | Each outcrop 2 ramps; stream 3 gentle banks; pocket by bridge and bank |
| Rock face on every height step of 1 m or more | Placed; 6 steep spots remain uncovered, all behind the invisible walls |
| Bridge at least 6 m wide, railings, never the only route, 6 m above the floor it crosses | 6 m walkway, 1 m railings, second route by the bank, 6.0 m clearance |
| Waterfall falls from high ground into the low area | From a 22 m cliff into the pool that feeds the stream |
| Cliffs 15 to 30 m tall beyond the room edge, open sky | Tops +18 to +30 m above the floor, no overhangs |
| Invisible walls at the edge; no drop over 4 m inside | Walls on the whole edge; deepest drop inside is 3.8 m (into the stream) |
| 10 to 14 spawn points, spread, some on raised areas | 12, on every side, 2 on outcrops, 2 in the stream, 1 in the pocket |
| Entrance overlooks the arena; two exits; enter and leave facing +X | Terrace at +3 m; exits at +X |
| Nothing overhead below 6 m | Only the bridge passes overhead, at 6.0 m |
| No World Partition; lighting grouped | No World Partition; template lighting kept together |

## Guesses

- Stream path, outcrop positions, cliff heights and positions, rim height (+6 m).
- Bridge length (29 m) follows from the 6 m clearance rule; it is a large object near the arena center.
- Spawn point positions; the room director position.
- Doorway size 6 x 5 m (still the standard from the first test).

## Open points

Unfinished as of 2026-12-18 (nav mesh and per-level work put on hold by choice):

- **Exits break the exit rule of 2026-12-18.** Both exits are on the far side (+X), 14 m apart at the same height.
  The new rule wants different sides (far, left or right), or the same side only when about 30 m apart or at clearly
  different heights. Move one exit to the left or right side if this map is kept.
- **Test enemies still in the map.** 6 BP_EnemyBase in the Outliner folder Test_NavCheck_DELETE (committed with the
  map). Use them for the nav test, then delete the folder before the map is used for anything else.
- **Nav mesh not built.** The editor did not build navigation automatically. Run Build > Build Paths, then press P to
  check that green covers every level. Then run Play with the test enemies and check they reach the player.
- **Water collision.** The water planes still block traces and movement at 0.1 m above the bed. Fix by hand:
  select the BO_Water actors, Details > Collision > Collision Presets = NoCollision.
- Rock faces are rough boxes; some stick up 0.3 m as curbs along ramps.
- Not yet tested in play: camera near cliffs and walls, enemy pathing, all four classes.
- No chests, health shards or secrets yet (later build steps).
- No DT_RoomsCPP row, so no waves when pressing Play.
