# Forest_Marsh_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_Marsh_Claude`
**Status:** blockout, built on 2026-12-21 with the shared LevelKit. No preview artifact (user's choice). Made as a copy of
Forest_Elite_Claude (no World Partition) with all of its room content removed.
**Type:** combat room, rocks and trees (Forest's second, after Forest_Lake_Claude), "The Drowned Grove". User's request: a
forest marsh with mostly low vegetation, from three reference photos (flooded spring woodland with silver trunks; an open
marsh channel between grassy banks leading to a lake under a forested hill; a small stone cascade into a pond).
**Landmark and view feature:** an ancient weeping willow on an island in an open lake beyond the far-right wall, at (52, 15).
The backdrop cliffs and the forest ring leave a gap so it is seen across the mere from the entrance.
**Generator:** `SourceArt/Scripts/Rooms/Forest_Marsh_Claude.py` (layout data; snags, willow, plants and puddles in
`extra_meshes`), built with `SourceArt/Scripts/LevelKit/` (see `Rooms/README.md`).
**Playtest result:** not played yet.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_Marsh_Claude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices (actor `Landscape_1`) |
| Import values | Location 0, 0, 0; Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m |
| Check | Traces after import within 1 cm of the generator on dry ground. In the water the editor's `trace_world` stops on the water surface (it tests visible geometry, not collision), 0.3 m above the bed |
| Material | `M_Blockout_MarshGround` with `/Game/Blockout/Marsh/T_Marsh_Ground`: bright spring grass, olive mud shores, peat-brown paths, lilac specks |

## Layout

Angles and sides as in `Docs/Levels/README.md`: the player enters from -X, +Y is the player's right.

| Area | Height | Where |
| --- | --- | --- |
| Main floor | -0.8 to +1.0 m, low hummocks (puddle rims at most about 15 degrees) | Round hollow about 62 m across (superellipse power 2.6, "radius" 31 m) |
| Entrance terrace | +3.0 m | x -46..-30, y -6..6. Ramp 8 m wide down to x -21, 18 degrees |
| Granite knoll A (raised) | +3.4 m | Far left, x 10.5..21.5, y -20.5..-11.5. Ramps 7 m wide west (to x 3.5, 26 degrees) and north (to y -4, 24 degrees) |
| Peat knoll B (raised) | +2.8 m | Near right, x -23.5..-14.5, y 14..22. Ramps 7 m wide south (to y 7, 22 degrees) and east (to x -8, 23 degrees) |
| The mere (low) | Bed -2.4 m, water -2.1 m | Middle and right: three joined pools with wavy shores around (4, 9), (9.5, 11) and (14, 15), about 26 x 20 m of water. Gentle grassy shores (21 degrees); the deep end at (14, 15) has a steep peat bank with rock |
| Channel (low) | Bed -2.4 m | From the deep end past the far-right wall into the lake. A ford with gentle banks at x 22; steep banks with rock elsewhere |
| Reed pond (low) | Bed -2.4 m | Near left, (-14.5, -19), about 10 m of water, gentle shore |
| Willow lake | Bed -3.6 m | Beyond the far-right wall (kit key `OPEN_WATER`); inside the walls it only makes walkable shallows |
| Side pocket (secret) | 0 m | Spring nook behind peat knoll B, (-22, 29), 10 x 8 m, reached between the knoll and the right wall |

About 4,300 m2 playable: 15% low (12% under water), 10% raised. Water everywhere in the room is 0.3 m deep and walkable;
deep water is only beyond the walls. Largest drop inside the walls 3.8 m. Walk check: PASS, 98.9% of the playable area
reachable from the player start with a 30 degree limit; all exits, portals, knolls, mere, ford, reed pond and pocket reached.

**Exits:** three, all with the standard 6 x 5 m doorway. Each passage bends so the player leaves facing +X.

| Exit | Doorway | Style | Portal |
| --- | --- | --- | --- |
| A, far | (30.5, -6), left of the channel mouth | Root arch | BP_BasePortal_ExitA_Far at (56, -12), Portal Index 0 |
| B, left | (-6, -30.5), between the reed pond and the granite boulder | Stone arch | BP_BasePortal_ExitB_Left at (28, -43), Portal Index 1 |
| C, right | (6, 30.5), past the mere | Root arch | BP_BasePortal_ExitC_Right at (31, 43), Portal Index 2 |

**Paths:** desire lines that pass the kit's path check. The main trail drifts off the entrance ramp, bulges round the near
trunk, follows the south shore of the mere, crosses the foot of the granite knoll's ramp and S-bends to exit A (2 m wide,
narrowing to 1.3 m). Exit C forks off right at (-17, -1.5) along the west shore of the mere and past the peat knoll; exit B
forks off left 10 m later at (-7, -4.6) and weaves between trunks and the boulder. Faint trails climb both knolls (the
granite knoll is the view over the mere to the willow). Longest straight stretch inside the arena: 10.9 m; four junctions,
all Y-forks of 35 to 64 degrees.

**Cover (solid), 13 objects:** nine tall drowned trunks (silver-grey bark, lichen streaks, dark water stain, bare
branches with a few small spring tufts, all branches above 8 m), three of them standing in the mere and two twin trunks:
(-1, 3.5), (7, 12), (11, 2.5) twin, (17, 6), (-13, -8), (2, -10), (-1.5, -15.5) twin, (2, 16.5), (21.5, 1) twin. Four mossy
granite boulders, 2.9 to 3 m tall: (-20, -10), (-1, -24), (24, 8), (8.5, 22.5). Gaps between solid objects 4.1 m or more,
and every one is at least 4.3 m from the arena wall.

## Imported models

Models are in `/Game/Blockout/Marsh`; source files in `SourceArt/Meshes/Marsh/*.fbx`. All are placed at 0, 0, 0 and use
`M_Blockout_VertexColor`.

| Model | What it is | Collision |
| --- | --- | --- |
| SM_Marsh_Edge, _Rocks, _Gates, _Cliffs | Kit pieces: rock faces on height steps, cover boulders, doorways, backdrop cliffs | Exact shape (Cliffs: none) |
| SM_Marsh_Snags | Trunks of the nine drowned trees in the arena | Exact shape |
| SM_Marsh_SnagCrowns | Their roots, branches, twigs and spring tufts | None |
| SM_Marsh_Willow | The landmark: island, split gnarled trunk, six arching limbs, roots in the water, a 26 m dome of leaves and 620 hanging curtains | None (outside the walls) |
| SM_Marsh_MarshForest | 50 tall silver trunks between the trees of the forest ring (kept out of the view to the willow) | None |
| SM_Marsh_MarshPlants | Reeds and cattails at every waterline, sedge tussocks on damp ground, lily pads with cream flowers, lilac flowers along the edge, half-sunk logs beyond the walls, the spring trickle over mossy rocks | None |
| SM_Marsh_Puddles | Flat water in three floor dips and the spring pond | None |
| SM_Marsh_Water | One flat water level at -2.1 m for the mere, channel, reed pond and lake, and open water out to the backdrop hills (kit key `WATER_LEVEL`) | None |
| SM_Marsh_Bushes, _Backdrop, _FarPines, _Walls | Kit pieces | None (Walls: Pawn only, hidden) |

Soft meshes also have their component set to NoCollision. Trees: Lake trees (`/Game/Blockout/Lake/SM_Lake_*`) from
`Rooms/Forest_Marsh_Claude/trees.json`, none in the water or in the view to the willow.

**Colors:** greens, silver-grey, olive, teal water and lilac. The room uses no red (enemy danger), hot pink (exploding
plants), gold (rewards), cyan (exits) or glowing white (health shards). Lily flowers are cream, not white.

## Gameplay actors

| Part | Details |
| --- | --- |
| Player start | (-32.5, 0) on the entrance terrace, facing +X |
| Room director | (-41, -4) |
| Arena trigger | BP_ArenaTrigger at (-22, 0), 6 m deep, 90 m wide: the waves start when the player walks through it |
| Spawn points (12) | Both knoll tops, (-23, -15), (-10, -26), (5, -22), (26, -18), (27, 3), (21, 23), (2, 25), in the mere (6, 8), (-11, 13), (13, -8) |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A` to `ExitSymbol_C`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Nav mesh bounds | Center (6.7, 0, 3.5) m, size 107 x 96 x 17 m. The nav mesh must be rebuilt in the editor (Build → Build Paths) |
| Lighting | Unchanged from Forest_Elite_Claude (sun, sky, fog, cloud in the Lighting folder) |

## Sightlines from the entrance (traced from the player start eye, walls off)

Exits A and B, both knoll tops and the mere are clear. Exit C: the trace to the symbol point hits the root arch 1 m short
of it, as in the Spore Hollow. The willow is checked by eye in the entrance capture (`trace_world` hits leaves and
branches too, so it reports the line as blocked by the near trunks' crowns).

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Rocks and trees: about 60 m, 10 to 14 solid objects, 6 m gaps (never under 4) | 62 m, 13 solid objects, gaps 4.1 m and up (most 5 to 10 m) |
| Solid objects at least 2.5 m tall and 4 m from walls | Trunks 14.5 to 18 m, boulders 2.9 to 3 m; all at least 4.3 m from the wall |
| Three height levels, ramps at least 4 m wide and at most about 30 degrees | Low (water), main, raised (two knolls); ramps 7 to 8 m wide, steepest 26 degrees |
| Every level has two ways in and out | Knolls: two ramps each. Mere and pond: gentle shores all round; channel: ford plus the mere |
| Drops inside the floor 4 m at most | 3.8 m |
| Nothing overhead below 6 m | Lowest branches above 8 m |
| One clear 30 m sightline | Entrance to exit A along the main trail, about 63 m |
| One to three exits, usually on different sides | Three: far, left, right |
| Unique landmark and view feature | The willow on its island in the lake (no other Forest room uses a willow or an open lake view to the side) |
| Water walkable or blocked | All water inside the walls is 0.3 m deep; the lake beyond is blocked by the walls |
| Grass and plants never block movement, shots or the camera | Reeds, sedge, lilies and flowers have no collision; reeds stay at the waterline |
| Paths are desire lines (user rule 2026-12-21) | Path check PASS |
| 10 to 14 spawn points on every side and on raised areas | 12, including both knolls and the mere |
| No World Partition, no Level Blueprint logic | Yes (copy of a non-WP map) |

## Guesses

- How much water a marsh room should have: 12% of the floor is water, more on the right than the left.
- Bare drowned trunks with small tufts as the cover, after the first build had full leafy crowns that made the arena feel
  like woodland rather than marsh.
- That wading in 0.3 m of water has no effect on movement (no slow); if water should slow the player, that is new code.
- The spring nook behind the peat knoll as the secret spot; two more candidate spots for later: the willow-facing shore
  at the channel ford and the reed pond.

## Open points

- Rebuild and check the nav mesh (P in the viewport), then playtest with all four classes, especially the mere (enemies
  must path through the water) and the ford.
- Listed in DT_RoomsCPP since 2026-12-24 (commit `00bc8282`), so runs can pick it.
- No chests, health shard spots or exploding plants yet (systems not built).
- Water is opaque vertex color: reflections and a wading splash are for the art pass.

**Combat test (2026-12-22):** Tested automatically on 2026-12-22 (nav mesh built, every spawn point reaches the arena, all Forest enemy types fight without getting stuck). Not yet playtested by hand.
