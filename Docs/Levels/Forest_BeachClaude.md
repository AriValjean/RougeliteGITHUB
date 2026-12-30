# Forest_BeachClaude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_BeachClaude`
**Status:** blockout, rebuilt on 2026-12-21 at the same level of detail as the Lake and the Mill ("The Wreck Cove"). First
built on 2026-12-18 from the Basic template, no World Partition. The old primitive build is kept in commit `547a07dd`.
**Type:** combat room, wide clearing with a raised area on each side and a low channel. Theme: the forest on the left
turns into sand and sea on the right.
**Landmark:** a merchant ship broken in two, lying in the surf straight past the tidal channel. Its mainmast snapped
off and washed into the arena with crates and a torn sail; that pile is cover.
**View feature:** a cove between two sandstone headlands, open sea to the horizon, islands and sea stacks.
**Preview:** the approved 3D concept is the artifact "Forest room: The Wreck Cove" (https://claude.ai/artifact/QxhehRHLd1cfAz9a7ioVyn).
Its pictures load; its 3D view does not yet (the model file was too large to upload).
**Playtest result:** playtested by the user on 2026-12-21; every open point found was fixed by hand in the editor.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_BeachClaude.png`, 16-bit grayscale, 127 x 127 |
| Size | 127 x 127 vertices, 1 component, 2x2 sections of 63x63 quads |
| Import values | Location 0, 0, 0 (center of the landscape); Rotation 0, 0, 0; Scale 100, 100, 100 |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Material | `M_Blockout_BeachGround`: one color picture (`/Game/Blockout/Beach/T_Beach_Ground`) stretched over the ground. A stand-in until real ground painting in the art pass |
| Generator | Python script (kept outside the project), checked with traces after import |

## Layout

The player enters from -X. The forest is on the left (-Y) and behind; the coast is on the right (+Y). The ground is
painted in bands across Y: forest grass, mixed grass and sand, then sand, with wet sand at the water.

| Area | Height | Where |
| --- | --- | --- |
| Main floor | -1.1 to +1.1 m, 15 degrees at most | x -31..31, y -31..31, rounded corners. Higher on the forest side, lower toward the coast |
| Entrance terrace | +2.5 m | x -45..-34.5, y -6..6. Ramp 8 m wide down to x -26, 17 degrees |
| Forest ridge (raised) | +4.2 m, about 3.6 m above the floor | x -25..-12, y -31.5..-18, against the left wall |
| Ridge ramps | 22 degrees, 7 m wide | North: x -19.5..-12.5, y -18..-6. East: x -12..-2, y -27.5..-20.5 |
| Sandstone bluff (raised) | +2.4 m, about 2.9 m above the floor | x 16..28, y 18..31, against the beach. Drop to the beach 3.6 m |
| Bluff ramps | 19 and 21 degrees, 7 m wide | West: x 6..16, y 20.5..27.5. South: x 19.5..26.5, y 10..18 |
| Tidal channel (low) | -3.2 m, about 3 m below the floor | x -24..0, y 14..31, then rises gently (10 degrees) onto the beach by y 41. Three tide pools (thin water, no collision) |
| Channel slopes | 21 degrees, 7 m wide | Both on its north side: x -20..-13 and x -8..-1, y 6..14 |
| Side pocket | -3.2 m | x -34..-24, y 19..29, at the channel's west end. No use decided (was meant for the cursed chest, dropped 2026-12-22) |
| Beach strip (playable) | -0.9 m at y 31 down to -2.6 m at y 44 | Along the whole coast side, 15 degrees at most |
| Worn path | Pale groove | Entrance to a fork at (0, -2), then to each exit |
| Exit A, shore | Doorway -0.5 m | Far side (31, 8). Passage turns toward the coast, then forward; ends at x 58 |
| Exit B, woods | Doorway +0.9 m | Left side (12, -31). Passage runs down the left side, then forward; ends at x 32 |
| Coast (behind the wall) | Sand to the waterline at y 49, sea level -3.6 m | Headland cliffs close both ends of the beach |

Exits are 43 m apart, on different sides, 1.4 m apart in height. Both passages leave facing +X.

## Shapes placed on the Landscape

Imported meshes in `/Game/Blockout/Beach/` (source files in `SourceArt/Meshes/Beach/`), all placed at 0, 0, 0.

| Part | Details |
| --- | --- |
| Wreck | SM_Beach_Wreck and _Sail: the stern half (rolled toward the beach, stern castle, standing mizzen with a torn sail, broken mainmast, hole in the side with ribs showing) and the bow half (bowsprit, snapped foremast). No collision, beyond the beach wall. Folder Blockout/Landmark |
| Cover | 3 rock outcrops 3.1 to 3.6 m tall (SM_Beach_Rock) at (-8, -12), (20, -16), (24.5, -3); 4 big pines at (-22, -7), (15.5, -6.5), (24, -23), (-1, -16.5): solid trunks (SM_Beach_PineTrunks), crowns from 6.5 m up without collision (SM_Beach_PineCrowns); the washed-up mast, yard, crates and sail at (10, 11.5), 2.7 m tall (SM_Beach_Pile, solid). Folder Blockout/Cover |
| Edge rocks | SM_Beach_Edge: rock faces on every step, foot of the woods and headlands, passage walls. Granite in the woods, banded sandstone on the coast side. Solid. Folder Blockout/Rock |
| Props | SM_Beach_Props: loose barrels and a crate by the pile, an overturned rowboat beyond the wall. No collision |
| Doorways | SM_Beach_Gates, 6 x 5 m: driftwood frame with floats (entrance), two huge ship's ribs (shore exit), pine logs (woods exit). Solid. Folder Blockout/Exits |
| Coast | SM_Beach_Coast (rocks at the beach ends and in the surf, sea stacks), SM_Beach_Sea (opaque, depth painted in), SM_Beach_Pools. No collision. Folder Blockout/Coast |
| Forest | 300 trees in four shapes (Lake tree meshes), SM_Beach_WindPines (70 windswept pines on the headlands), SM_Beach_Bushes. No collision. Folder Blockout/Trees |
| Backdrop | SM_Beach_Backdrop (headlands, far coasts, islands, hills and mountains, 760 m out) and SM_Beach_FarPines. No collision, no shadows |
| Exit symbols | BP_ExitSymbol (`ExitSymbol_A`, `ExitSymbol_B`) over each exit doorway, dark until the room is cleared. Folder Gameplay/ExitSymbols. See `Docs/Guidance.md` |
| Invisible walls | 53 BlockingVolumes, 24 m tall, traced around the playable area (beach side at y 44). Block Pawn only, so the sea stays in view. Folder Gameplay/InvisibleWalls |
| Materials | `/Game/Blockout/Materials/`: M_Blockout_VertexColor, M_Blockout_LakeWater (sea), M_Blockout_ShallowWater (pools), new M_Blockout_BeachGround |

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-41, 0) on the terrace, facing +X |
| Room director | (-41, -4) on the terrace |
| Arena trigger | BP_ArenaTrigger at (-28, 0), 6 m deep, 90 m wide: the waves start when the player walks through it |
| Spawn points (12) | Ridge top (-18, -25); edges (-25, -14), (-4, -28), (18, -24), (27, -10), (-25, 8), (14, -14), (4, 20), (8, 0); bluff top (22, 25); channel (-12, 22), (-20, 27). All face the center |
| Portal Exit A | BP_BasePortal_ExitA_Shore at (55, 15), yaw 90, Portal Index 0 |
| Portal Exit B | BP_BasePortal_ExitB_Woods at (29, -44), yaw 90, Portal Index 1 |
| Nav mesh bounds | x -47..60, y -49..46, z -6..8 |
| Lighting | Template sky, sun, fog, clouds and sky sphere in the Lighting folder |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Arena about 60 m across | 62 m; 62 x 75 m including the beach strip |
| Three height levels: low 2 to 4 m below, raised 2 to 4 m above | Channel about 3 m below; ridge 3.6 m and bluff 2.9 m above |
| Ramps at least 4 m wide, about 30 degrees at most | 7 to 8 m wide, 17 to 22 degrees |
| Main floor rolls and tilts up to about 15 degrees | 15 degrees at most, beach included (was 25 on the beach) |
| Drops inside the floor 4 m at most | Bluff to beach 3.6 m (was 4.2) |
| Rock face on every step of 1 m or more | Placed automatically wherever the ground rises more than 1.15 m within 2 m |
| Exits on different sides, at least 30 m apart; passages bend to the same direction | Far and left, 43 m apart; both passages leave facing +X |
| From the entrance: whole arena, landmark, every exit | Checked by line of sight from the spawn and the terrace edge: both exits, the wreck, ridge, bluff and channel |
| One clear 30 m sightline | 70 m |
| Solid objects at least 2.5 m tall, 4 m from each other and the walls | 2.7 m and taller; closest pair 5.1 m, closest to a wall 4.8 m |
| Nothing overhead below 6 m; no required jumping | Yes; every level reached on foot (checked by a walk test on the ground grid) |
| Spawn points 10 to 14, all sides, raised areas | 12 |
| Water walkable or blocked | Sea and wreck beyond the beach wall; pools are 5 cm deep decoration |
| Red is only for enemies | No red: hull is brown with a faded blue-green stripe |
| No World Partition; lighting grouped | Yes |

## Guesses

- Exit positions: shore exit along the far side, woods exit on the left (moved 4 m right of the first blockout so the
  ridge no longer hides it from the entrance; the ridge moved 3 m left).
- The wreck's size and place, the headland shapes and the sea level (-3.6 m).
- The washed-up pile as the only cover on the sandy side besides the bluff.

## Open points

- None from the blockout: playtested and fixed by the user on 2026-12-21.
- Later build steps, not part of the blockout: main chest and health shard spots; trees into foliage in the art pass.

**Combat test (2026-12-22):** Tested automatically on 2026-12-22 (nav mesh built, every spawn point reaches the arena, all Forest enemy types fight without getting stuck). Not yet playtested by hand.
