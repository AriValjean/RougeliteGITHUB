# Level design summary

Moved here word for word from CLAUDE.md on 2026-12-23, to keep CLAUDE.md short. This is a summary plus the current build
status (what is built, what isn't, the Forest build plan). The decisions themselves live in the Claude Doc, copied in
`LevelDesignDecisions.md`. Update the build status here when level, enemy, wave, chest or room work changes.

## Level design decisions (decided 2026-12-16)

**Before any level, enemy, wave, chest or room work, read `Docs/LevelDesignDecisions.md` in full.** It is a saved copy of
the live Claude Doc "Level design decisions" (https://claude.ai/artifact/QUfErq71pvYdXoJkLUMdQ8), which is the source of
truth. Don't edit the copy. All nine sections are decided; what follows here is only a summary. If a request goes against these decisions, tell the user first.

- CURRENT SCOPE: only the Forest stage. Other stages wait until Forest feels right; stage 4 is called Eden for now (name not final; its table row and maps still say Jungle).
- Levels are chains of handcrafted rooms, not one large open map. A winning run takes 30 to 45 minutes.
- Combat room anatomy: a safe entrance (3 to 5 seconds to look) at a height that varies: above, level with or
  below the arena (decided 2026-12-25, replaces "always overlooking the arena"; the saved copy still has the old text) → one main arena → zero to two
  side pockets (20 seconds or less each) → one to three exits visible from the arena → a short passage to the next room.
- A normal combat room takes 1.5 to 2 minutes, including looking around and looting.
- Exits show the next room's type, never its layout.
- Target: five combat rooms per stage, Forest first.

Room building rules:

- One map per room, with one room director, one entrance and one to three exits (decided 2026-12-19; was always two).
  Decided: a single exit only where the run needs it (e.g. shop right before the boss); most rooms offer two or three.
  Proposed, not yet confirmed: each map has three doorway spots, the run decides how many open, unused ones stay
  sealed (rubble, roots, closed gate).
- Exits must feel like they lead somewhere different, and their placement varies from room to room. Usually they sit
  on different sides (far, left or right; not the entrance side); with three exits, usually one on each side. Same side is fine only when they are about 30 m or
  more apart, or at clearly different heights (one down toward a cave, one up toward the surface). Never close
  together at the same height. Some rooms will get specific exit requests: follow those. The passage behind each exit bends so
  the player comes out facing the same world direction, so rooms line up without being rotated. All entrances and
  exits use one standard doorway size.
- Block the view past the room's edge (walls, cliffs, trees or fog).
- No gameplay logic in the Level Blueprint. No World Partition in room maps (the Forest maps appear to have it on).
- Keep sky, sun, fog and post-processing grouped together, so a Look Director can replace them with the stage's shared day
  and night presets. Each stage starts in day, night from its 4th room, boss at night (decided 2026-12-30, look system built, Forest presets linked, no level converted; art test: `Content/Levels/ArtTest`,
  made by `SourceArt/Scripts/ArtTest`). Characters use toon shading
  (`TP_Char_Soft`; on the player mannequin). Outlines: `Core/OutlineSubsystem` (C++, built; seen on the player and an enemy dummy).

Philosophy (section 2). When two goals conflict, the higher one wins: combat (including readability) → risk and
reward → variety between runs → beauty → environmental storytelling.

- Risk: the best rewards cost gold, or health for the Blood chest. The price is always shown first, is optional and never kills.
- Height: every combat arena (not boss arenas or the shop room) has at least three levels (low 2 to 4 m below, main floor, raised 2 to 4 m above), joined by
  ramps at least 4 m wide and no steeper than about 30 degrees. Every class and melee enemy can reach every level.
  No required jumping (players can't attack in the air), no spot safe from every enemy, no deadly falls.
- Scenery stays thick and enemies stand out (outline or glowing eyes in a color the scenery never uses). Attack
  warnings and enemy projectiles must read clearly against grass and leaves.
- Grass, bushes and leaves never block movement, shots or the camera. Trunks and rocks are solid, placed on purpose as
  cover and spaced for dashing.

Combat arenas (section 3). All sizes are starting points to confirm in playtests (1 m = 100 units).

- Three arena types, as a share of all combat rooms: wide clearing 55%, rocks and trees 30%, ledge over a lower area 15%.
  Forest = three clearings, one rocks and trees, one ledge. Forest_Room1 is a wide clearing. NO narrow passes.
- Baseline arena (fighting floor) is about 60 m across (changed 2026-12-17 after a 40 m test felt small and flat).
  Only exception: Forest_Lake_Claude is about 70 m (decided 2026-12-20).
- Wide clearing: about 60 m across, open center, two to four rock outcrops near the edge, thick forest around it.
- Rocks and trees: about 60 m across, 10 to 14 solid objects, 6 m gaps (never under 4 m).
- Ledge: about 60 x 45 m, high ground 2 to 4 m high on at most a quarter of the floor, two ramps at least 4 m wide.
- Boss arenas are clearings of about 70 m and mainly flat (gentle slopes at most). They don't need the three height
  levels unless the boss fight needs height; cliffs and scenery stay outside the fighting floor.
- Scenery: each room has one large view feature (waterfall, ravine with a bridge, tall rock outcrop), different per
  Forest room. Deep ravines, cliffs and tall waterfalls sit at or beyond the edge of the fighting floor, behind invisible
  walls. Drops inside the fighting floor are 4 m at most. Water is walkable or blocked; no swimming. In blockouts,
  scenery is simple shapes and a blue plane stands in for water.
- Bridges cross ravines to side pockets, exits or raised areas: at least 6 m wide, never the only route the fight needs,
  low railings or raised edges, and at least 6 m above any fighting floor they pass over.
- Visual references: look at the images in Docs/LevelReferences (Ref1 to Ref4) before building. Layered views (near,
  middle and far backdrop at different heights, height fog). The main floor rolls and tilts up to about 15 degrees.
  Every height change of 1 m or more shows an exposed rock face. Ground is painted in bands (dirt, grass, sand, rock).
  Water falls from high ground into a stream in the low area, with a bridge across it. Cliffs 15 to 30 m tall stand
  beyond the room edge with open sky above. Bridges are arched with railings and the ground drops away beside them,
  but stay at least 6 m wide (the references' bridges are narrower).
- The room's ground is a sculpted Landscape, not flat boxes. Cliffs, raised areas, bridge, entrance and exits are
  simple shapes during the blockout.
- Every arena: at least two open directions from any spot, no dead ends or sharp corners, one clear 30 m sightline.
  Solid objects are at least 2.5 m tall so they clearly block shots. Nothing overhead below 6 m, including bridges.
- Camera: over the right shoulder, Target Arm Length 340 (3.4 m) and 0.6 m to the right (since 2026-12-26). Keep solid objects at least 4 m from each other and from the arena wall.
- Spawn points: 10 to 14 around the edge and on raised areas, spread over all sides, some on the far side of the entrance.
- Hazards: only ones the player sets off, such as exploding plants. They hurt enemies only, and enemies can't trigger them.

Class fairness (section 4). Speeds and limits are starting points.

- A room may suit one class slightly better, but every class can win it. Target: no class clears a room more than 25%
  faster or slower than the average of the four.
- Subclasses only exist from stage 3, so Forest and Pantheon are designed for the four base classes; subclass needs
  matter from Astoria on.
- Long range is kept honest by a mix of fast rushers (about 750 speed: faster than running, slower than sprinting) and
  enemies that shoot back.
- Regular melee enemies share a similar speed (about 450 to 500) so they chase in a pack. Squads spawn together.
- Playtest every room as Rogue, then Warrior (slowest, shortest reach), Ranger (longest reach), then Wizard.

Enemy encounters (section 5). All numbers are starting points.

- A solid group: 6 to 8 enemies per wave, at most 10 alive. Three waves of equal budget (about 60 credits in the
  first room, see section 8) for steady pressure;
  the next wave starts when about half of the current one is left.
- Harder stages buy tougher enemies, not bigger crowds.
- Costs: slime 5, melee 8, rusher 8, shooter 10, bomber 15, tank 18, champion = 2.5x its normal version.
- Every normal room has at least one rusher and one shooter. Alive at once: max 3 shooters, 1 tank, 1 bomber, 1 champion.
- Attack limits: max 2 shooters firing and 3 melee enemies swinging at the same time.
- Champions (placeholder name) are tougher versions of normal enemies. They appear in normal rooms from Forest's second
  combat room on. Mini-boss elites stay in their own rooms.
- Forest order: room 1 melee, slime, rusher, shooter; tank from room 2; bomber from room 3.
- Build order: rusher, shooter, tank, bomber, champions. Healers and flyers are for later stages.

Navigation and readability (section 6), for Forest:

- From the entrance (or the top of the climb, when a room starts below the arena) the player sees the whole arena, one large landmark (unique per room), every exit (usually on
  different sides), and a worn dirt path from the entrance that splits toward each exit.
- The arena is the brightest area, the surrounding forest is darker, and open exits are the brightest thing near them.
- Reserved colors, each paired with a shape: red = enemy danger (outline bright with a dark edge, for colorblind
  players), cyan = exits and interactables, gold = chests and rewards, hot pink = exploding plants.
- Exits are closed and dark during the fight, then light up with a sound. A floating symbol above each shows the room
  type (elites and bosses use their own icon); walking up also shows the name.
- Off-screen attacks (changed 2026-12-23): one red arrow at the screen edge AFTER a hit from off screen, pointing to where it came
  from. No warning before the hit.
- No map. Compass = thin white bar with tick marks at the top center. Chests (gold, until opened, dimmed in fights),
  exits (their symbol, once open), enemies (red dots, in fights). Things behind the player
  wait at the nearer end of the bar. In elite and boss rooms the enemy's large health bar replaces it until the elite or
  boss is defeated (decided 2026-12-23); champions don't change it.

Exploration and rewards (section 7). Numbers are starting points.

- About one accessory per combat room, 12 to 15 in a run.
- Chests (changed 2026-12-22, built): see "Chests, health shards, room rewards". Weights Basic 60, Enchanted 20, Choice 20,
  Blood 10, in four hand-placed spots per room. A room's gold should pay for a Basic chest with about a third left over
  (not balanced yet, the user wants to do that later).
- The Cursed chest is DROPPED. Pacts replace the idea (Pact Gates, not chests). Rules: `Docs/PactMechanic.md`. Not built yet.
- Crafting materials are otherwise left out of rooms until crafting has a purpose. No puzzles for now.
- Stargazing (in the live doc since rev 152, not in the saved copy; not marked decided or proposed there, no date): spots throughout
  the level where the player can sit down, rest and stargaze. Only after all enemies are defeated. If there is a constellation in the
  night sky, the player gets a reward based on which one they see. A constellation is not guaranteed. Rewards and odds are not set.

Pacing (section 8). Numbers are starting points.

- Forest is tough from the start, but fair: new players are expected to die to it several times.
- Forest wave budgets rise on average but overlap, so strength is unpredictable: first combat room 55 to 65 credits,
  then 60 to 75, 65 to 80, 70 to 85, 70 to 90 and 75 to 95 (six steps since 2026-12-24; later rooms use the last one). All three
  waves in one room share the same rolled budget.
- Healing: health shards (two to four spots per room, at most one shard, 10% or 25% health, interact to use, also mid-fight) and one
  shop potion per visit (40% health). Healing after a cleared room is a possible meta upgrade, NOT a default.
- Health shards are white crystals (green would disappear into the forest).
- Quiet room (new room type): a rest spot with a choice of one bonus, and a visiting character about half the time.
  Offered at most once per stage, never counts toward the rooms needed for the boss.
- Forest order (2026-12-24): start, 6 rooms, shop, boss; elite, early shop and quiet rooms are optional exits. See `Docs/RoomPaths.md`.
- Shop room (decided 2026-12-18): small safe room about 25 to 30 m, mainly flat (an exception to the three height
  levels, like boss arenas). Entrance leads straight to the merchant's camp (the landmark: wagon or tent, lanterns,
  campfire), exits just past it. Warmer light, calmer music, merchant gets the cyan symbol, nothing red. No enemies:
  the room counts as cleared on arrival, no arena trigger. Three doorway spots following the normal exit rules; before
  the boss only the boss exit opens, earlier in the stage one to three open. Map name: Forest_Shop.
- Cave system (decided 2026-12-18): optional, harder branch with better rewards. Entered from Forest_Cave_Entrance (a
  surface room in the normal random pool) through one of its exits, which sits lower and looks like a cave mouth.
  Updated 2026-12-24: the cave mouth is open 50% of the time (else blocked by fallen rocks). Three cave fights, a cave shop may
  come between; after the third, the lower exit leads to the elite cave room and the upper one out. Both ways out lead to a
  cave exit room (enemy room, `Forest_CaveExit_Claude`, built 2026-12-25, not played by hand), then at least one more Forest room. Cave rooms count toward the boss threshold.
  Look: carved dwellings of Għar il-Kbir (Malta) and Cappadocia: large carved chambers following section 3 (60 m, three
  height levels, no narrow passes; tunnels only as passages), ceilings about 12 to 15 m, rock-cut terraces joined by
  4 m ramps (no stairs/ladders), a collapsed roof opening lighting the arena center. Three cave rooms, the cave
  shop and the elite room exist. Rewards, difficulty and cave healing (shards or cave shop) are still open.

BUILT 2026-12-22 for Forest, passed automatic tests, NOT yet playtested by hand for feel and class fairness. Full
write-up: https://claude.ai/artifact/W54BmGewG3uwy1ttFxUHAX. The "not built" list in the decisions doc may still name these.

- Waves start when the player enters the arena (`BP_ArenaTrigger`). Rooms without one start when the room loads.
- Melee, rusher, tank and bomber (`Content/Characters/Enemies/Forest`), slime and shooter (`BP_Enemy_Slime` and
  `BP_Enemy_ThornSpite` in `Standard_Enemy`). All use placeholder bodies.
- Champions (any normal enemy; purple glow), limits per role, attack limits, squads.
- Compass, floating exit symbols and hit arrow (2026-12-23), see `Docs/Guidance.md`.
- Random room strength: Room Budgets and Champion Chance in `DT_StagesCPP`, row `Forest`. Enemy numbers:
  `DT_EnemyStatsCPP`, `DT_EnemyRewards`, `DT_EnemyCardsCPP`.

Decided but NOT BUILT yet (the code still opens a new map at every portal):

- Shop potion, quiet room.
- Pacts, story pieces, stargazing spots, Reward Spots placed in the Forest rooms.
- Exploding plants, enemy highlights and foliage that fades near the camera.
- The next room streams in while the player walks the passage, then the old room unloads. Portals stay only for
  leaving camp and changing stage. Fallback if streaming fails its test: portals with a short effect.

Forest build plan (finish each step before the next):

1. Forest_Room1 without World Partition. (Outdated: that map was deleted on 2026-12-21 (commit `6e7bc474`).)
2. Blockout: sculpted Landscape ground, then simple shapes for cliffs, raised areas, bridge, entrance, exits,
   landmark and spawn points.
3. Arena trigger starts the waves. (Built)
4. Rusher and shooter, plus limits on wave size and roles. (Built)
5. Playtest with all four classes until the fight is fun.
6. Second room blockout + streaming test, including enemy navigation.
7. Compass, exit symbols, hit arrow. (Built, not playtested by hand)
8. Chests with random spots and health shards (built, spots still to be placed), shop potion.
9. Other three combat rooms, with tank, bomber and champions. (Enemies and champions built)
10. Exploding plants, quiet room, pacts.
11. Art pass: foliage, ground painting, lighting, enemy highlights.

Systems: blockout (CubeGrid), Landscape (sculpting only) and nav mesh now; level streaming next; ground painting, PCG and level instances in the art pass.
Not used for rooms: World Partition, Data Layers, HLOD. Streamed room maps must be in the packaging map list.
Still open: gold per room vs chest price, champion name.
