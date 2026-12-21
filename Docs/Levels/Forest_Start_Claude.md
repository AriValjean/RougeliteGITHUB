# Forest_Start_Claude

**Path:** `/Game/Levels/Stages/Forest_1/Forest_Start_Claude`
**Status:** blockout, rebuilt on 2026-12-20. Duplicated from Forest_Shop_Claude (no World Partition). The first build
(engine primitives on the shop's old ground, with a bank across the exit) was rejected and fully replaced; a restore
point of it is in commit `d1fb3121`.
**Type:** stage start room: calm, no enemies, no chest. The camp portal drops the player here; one exit leads to the
first combat room.
**Theme:** "The Fallen Warden". The player arrives at dawn inside a ring of standing stones on a small hill. Below is a
glade where a colossal stone knight lies fallen on the right-hand bank, one arm reaching down to an open hand in the
grass. His greatsword still stands planted upright on the left. The worn path runs between the hand and the sword to a
carved stone gate. On the far horizon, straight ahead, a pale temple on a mountain hints at the next stage (Pantheon).
**Landmark:** the fallen stone giant and his sword (new; not used by any other Forest room).
**Preview:** Claude artifact "Forest start room: The Fallen Warden" (https://claude.ai/artifact/PobTpBidpEGgLRFoRPiYeB),
approved by the user on 2026-12-20 before the editor build.
**Playtest result:** not played yet.

## Ground (Landscape)

| Setting | Value |
| --- | --- |
| Heightmap | `SourceArt/Heightmaps/Forest_Start_Claude.png`, 16-bit grayscale, 127 x 127 |
| Import values | Imported by the user over the existing Landscape: Location 0, 0, 0 (center); Scale 100, 100, 100 |
| Extent | 126 x 126 m, from -63 to +63 m on X and Y, 1 vertex per meter |
| Height encoding | 32768 = 0 m; 128 units = 1 m (Z scale 100) |
| Material | `M_Blockout_StartGround`: painted color map `T_Start_Ground` (from `SourceArt/Textures/T_Start_Ground.png`) projected from world X/Y over the 127 m square |
| Check | 143 traces over the walkable ground after import, all within 6 cm of the plan |
| Generator | Python script (kept outside the project, also in the git-ignored `Saved/ClaudeBuild/start_build.py`) that writes the heightmap, color map, meshes and the preview from one source |

## Layout

| Area | Height | Where |
| --- | --- | --- |
| Arrival knoll | +2.4 m, carved stone dais on top (+2.9 m) | Circle of radius 6.5 m around (-26, 0). Seven standing stones at 6.1 m, a fallen eighth |
| Ramp | From +2.4 m down to the glade, steepest 22 degrees | x -20.5..-12.5, 9 m wide (y -4.5..4.5) |
| Glade | About 0 m, rolling up to ±0.4 m | Ellipse centered (6, 0), 44 x 30 m |
| Warden's bank | Rises at 20 degrees from y 14.6 | Right side (+Y), outside the walls; the arm and hand come down into the glade |
| Banks elsewhere | Rise 5 to 10 m within 8 m of the edge, then more | Behind the invisible walls, under the trees |
| Exit gate | 0 m | Arch at (28, 0), 6 x 5 m opening (arch top 9.5 m) |
| Passage | 0 m | x 26..38.5, y -3..3; then left: x 33.5..40.5, y -13.5..3; then forward again: x 33.5..54, y -13.5..-6.5. Leaves facing +X |
| Dirt path | Pale band, 10 cm groove | Dais → ramp → between the sword and the hand → gate → along the passage to the portal |

Walkable area about 1,470 m². Every walkable spot is reachable on foot from the dais (grid check in the generator).

## Imported meshes

All are vertex-colored, built in the generator, exported with Blender 5.2 to `SourceArt/Meshes/Start/` and imported
to `/Game/Blockout/Start/` with Vertex Color Import Option = Replace and `M_Blockout_VertexColor`. They are placed at
0, 0, 0.

| Mesh | Triangles | Collision | Details |
| --- | --- | --- | --- |
| SM_Start_Warden | 14,300 | Complex as simple | Body on the bank (head toward -X, about 46 m long): turned helm with T visor, crest and lavender brow gem, layered pauldrons, breastplate with emblem, abdomen bands, tassets, cloak. Near arm down to an open gauntlet at (17.2, 10.5) with jointed fingers and thumb. Far arm broken off (forearm in the woods), far leg broken at the knee, near foot pointing up. Rubble around it. Moss and lichen on upward faces |
| SM_Start_Sword | 2,962 | Complex as simple | Planted at (17, -9), about 22.7 m tall, leaning slightly away from the path. Diamond blade, crossguard with dropped tips, lavender emblem discs, wrapped grip, pommel, rubble at the base |
| SM_Start_Ivy | 1,120 | None | Vines from the crossguard and the gate arch |
| SM_Start_Arrival | 3,054 | Complex as simple | Dais (radius 3.4 m) with lavender inlay rings, 7 standing stones with lavender bands, 1 fallen stone |
| SM_Start_Gate | 2,220 | Complex as simple | Two pillars with plinths, carved bands and capitals; 9 voussoirs with a pale keystone; lavender discs on the keystone |
| SM_Start_Rocks | 11,008 | Complex as simple | Rock faces on the knoll flanks and beside the ramp, rocks at the foot of the woods, ravine walls along the passage (5 to 9 m), shoulders of the gate |
| SM_Start_Bushes | 45,000 | None | 150 bushes just outside the walls |
| SM_Start_Backdrop | 98,610 | None, no shadow | Ground beyond the Landscape out to 760 m: green cliff band 68 to 104 m out, wooded hills, mountains with snow; the tallest peak is straight ahead |
| SM_Start_FarPines | 108,000 | None, no shadow | 9,000 cone pines on the backdrop |
| SM_Start_Temple | 208 | None, no shadow | Pale temple on the far peak (about 567 m ahead) |

Trees: 300 instances of the Lake tree meshes (`/Game/Blockout/Lake/SM_Lake_Tree_Slim`, `_Pine`, `_A`, `_B`), no
collision, all outside the walls, two large round trees framing the view from the stones. Folder Blockout/Trees.
Exit symbol: cyan cube `BO_ExitSymbol_FirstFight` inside the arch at 3.3 m (stand-in for the floating symbol).

## Gameplay actors

| Actor | Details |
| --- | --- |
| Player start | (-25.5, 0) on the dais, facing +X |
| Room director | (-23, -3.5). No enemies, so the room clears on arrival |
| Portal | BP_BasePortal_Exit_Far at (50, -10), yaw 90, Portal Index 0, at the end of the passage |
| Invisible walls | 50 BlockingVolumes traced from the walkable outline, 20 m tall, block Pawn only. Folder Gameplay/InvisibleWalls |
| Nav mesh | NavMeshBoundsVolume centered (11.5, 0), 92 x 40 x 12 m; RecastNavMesh-Default exists |
| Lighting | Lighting folder: sky, sun, fog, clouds, sky sphere. Sun lowered for dawn (pitch -30, yaw 33.7, light from behind-left of the player) and warmed (1.0, 0.86, 0.69). ExitLight (cyan point light) at (30.5, 0, 3) |

## Comparison with the rules (Docs/LevelDesignDecisions.md)

| Rule | This map |
| --- | --- |
| Start room is low intensity, part of the ~1 min start/shop/passage budget | No enemies, no chest; about 60 m from the dais to the portal |
| One large landmark, unique per room | Fallen Warden and sword, new to the Forest |
| From the entrance: see the whole area, the landmark and every exit | From the dais: the glade, the Warden on the right, the sword on the left and the gate straight ahead (checked in viewport shots) |
| Exits show cyan, brightest thing near them | Cyan symbol and cyan light at the gate; the gate stone is the palest thing nearby |
| Exits: one to three; a single exit only where the run needs it | One exit, because the room flow code gives a Start room exactly one combat portal |
| Passage bends so the player leaves facing +X | Bends left, then forward again |
| Standard doorway size | 6 x 5 m |
| Block the view past the edge | Rock walls, thick trees, banks and the cliff band |
| Reserved colors | Cyan only at the exit; no red, gold or hot pink. Accents are a muted lavender |
| Ramps no steeper than about 30 degrees, no required jumping, no deadly falls | Ramp 22 degrees, steepest walkable spot 23 degrees; no drops |
| No World Partition, no Level Blueprint logic, lighting grouped | Yes |
| Art direction: 3D stylized, anime/fantasy | Toon-friendly flat colors and vertex colors; no pixel art |

No three-height-level rule applies: that rule is for combat arenas.

## Guesses

- The theme, the Warden's size (about 46 m long) and the sword height (about 23 m).
- Knoll height (2.4 m), glade size (44 x 30 m) and the dawn sun angle.
- The temple on the horizon as a hint of Pantheon (no Pantheon art exists yet).

## Open points

- No DT_RoomsCPP row points here, so a run keeps using whatever map the Forest start row names (presumably the
  existing `Forest_Start`; not checked). To use this one, point that row at this map (or swap names), then test that
  the camp portal lands on the dais.
- Not played yet: walk from the dais to the portal and check that the portal opens on arrival.
- The exit symbol is a plain cube until the floating symbols are built.
- The Warden and the sword are blockout meshes; the art pass replaces them with sculpted assets.
- Lighting is only adjusted (sun angle and color); exposure and post-processing still need a pass.
