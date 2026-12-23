# Pathfinder: Other Earth (working title)

Solo-developed, fast-paced third-person action roguelite in **Unreal Engine 5.8**. C++/Blueprint hybrid:
gameplay logic and data types in C++ (module `PathfinderOtherEarth`, export macro `PATHFINDEROTHEREARTH_API`),
Blueprints/UMG for content, visuals and UI. The project folder is named `RougeLiteProject`; it is the real project
(under Git), not a backup, despite the parent folder name `testbackupfolder`.

References: Returnal and Hades (level structure: connected handcrafted rooms, choosing the next exit), Risk of Rain 2
(chests, items, camera; NOT level structure), Morbid Metal (combat feel), Hades (camp hub, NPC dialogue,
meta-progression). Art direction: 3D stylized with an overall anime and fantasy theme (references
DragonSword: Awakening and Genshin Impact). All art assets must be 3D stylized (2D stylized for icons/UI), never pixel
art. A reference image gives shape, color palette and shading, not its rendering style (realistic photos and
pixel art still become 3D stylized assets). See "Art direction" in Docs/LevelDesignDecisions.md.

## How the user works (follow this)

- Explain the root cause before the fix. Recommend the industry-standard approach, even if it's harder, and
  flag a better approach when you see one. Use official Unreal docs / best practices where possible.
- Walkthroughs: short numbered steps, about **two steps at a time**, then wait. Format: bold step title,
  italic location line (e.g. *BP_WeaponBase → Event Graph*), numbered sub-steps, and a `Comment:` line with
  Blueprint comment-box text right after the steps it covers. Light formatting, no big header walls.
- Use the exact names the UE 5.8 editor shows (menus, panels, dropdowns). Say which panel and where on
  screen. If unsure how 5.8 looks, ask for a screenshot instead of guessing.
- Don't assume what a Blueprint graph contains: ask for a screenshot before replacing its logic.
- C++: the user builds **Development Editor in JetBrains Rider with Unreal closed**. Deliver complete files,
  never "paste this snippet". Never rewrite a file you haven't read in full.
- Data tables: prefer copy-paste row text, or full-table Paste Sheet files (tab-separated, header `Name` +
  column display names). Paste Sheet replaces the whole table, so get a fresh Copy Sheet first.
- Every number shown in UI is a whole number unless told otherwise (gameplay math stays precise).
- Commit to Git before large editor changes (level building through MCP, mass renames).

## Code layout (Source/PathfinderOtherEarth)

- `Items/`: `AWeaponBase` (attacks, combo windows, attack speed = montage play rate, sockets, dual wield,
  unarmed fists, Area Burst, melee magnetism, auto-holster), `UWeaponManagerComponent` (owned weapons,
  class, equip, subclass weapon lent for the run), `AWeaponProjectile` (weapon projectiles incl. Pull Target),
  `PathfinderTypes.h` (ECharacterClass, ESubclass, EWeaponHand, EAttackDelivery, FAttackSlot, FWeaponData,
  FClassDefinition, skill types), anim notifies (Combo Window, Weapon Trail, Holster Weapon, Weapon Burst).
- `Skills/`: custom skill system (NOT GAS). `USkillComponent` (kit from DT_ClassKitsCPP + DT_SkillsCPP,
  cooldowns, subclass choice, stealth, weapon empowerment, state tags), `USkillBase` + one `USkill_*` per
  skill, `SubclassTypes.h` (DT_SubclassesCPP row: parent class, stat modifiers, Weapon Row).
- `Combat/`: Health, Status Effects (slow, stun, root, stagger, taunt, armor break, weaken, knockback/pull
  immunities), Hit Reaction (poise), Hit Feedback (hitstop, flash), camera shake, Input Buffer, damage debug.
- `RoomFlow/`: `URoomFlowSubsystem` (World → Stage → Room, seeded run), `ARoomDirector` (one per room level;
  room clears when its enemies die), `AArenaTrigger` (waves wait until the player enters the arena), `ARoomPortal`,
  settings in Project Settings.
- `Waves/`: `UWaveDirectorComponent` (on the room director; credit-based overlapping waves from
  DT_EnemyCardsCPP / DT_SquadsCPP), `WavePlanner` (what one wave is made of; plain C++), `ASpawnPoint`.
- `EnemyAI/`: StateTree + C++ tasks, melee / projectile / ground mark attacks (`AEnemyProjectile`,
  `AEnemyGroundStrike`), `UEnemyShieldComponent` (tank), `UEnemyAttackLimitSubsystem` (turns to attack). Attack limits
  and champion strength: Project Settings → Game → Enemy Combat.
- `Story/`: NPC dialogue, lore items and run history (see "Dialogue and lore").
- `Tests/`: `Pathfinder.*` = rule tests, run in the editor. `PathfinderStory.*` = real conversations, game mode only.
- `Enemies/`, `Stats/`, `Accessory/`, `Loot/`, `Inventory/`, `Crafting/`,
  `Currency/`, `Meta/` (save, Memoria meta-progression), `Difficulty/`, `Shop/`, `UI/` (CommonUI layers),
  `Core/` (run subsystem, game mode, debug console commands), `Balance/`.

## Key rules of the codebase

- Data-driven: data table **row names are IDs** (renames don't propagate; saves keep old names). New tables
  use C++ row structs (`*CPP` tables), not Blueprint structs.
- Every weapon hit goes through **Apply Weapon Hit** (or AWeaponProjectile), so damage, crit, impact FX,
  poise and on-hit effects run in one place. Abilities never crit unless the player has `Skill.CanCrit`.
- Soft references must be loaded before use (Set Attack Slots preloads weapon assets on equip).
- Blueprint child overrides must call Parent unless replacing on purpose.
- Socket names in DT_WeaponDataCPP are plain text: renaming a skeleton socket does not update the table.
  The Output Log warns "socket '...' doesn't exist".
- Imported weapon meshes are often 100x too big: fix with Static Mesh → LOD0 → Build Settings → Build Scale +
  Apply Changes, then re-place mesh sockets (HiltSocket + BladeTipSocket for melee, Muzzle for ranged).
- Moving Fab/itch animation packs in File Explorer breaks them (assets expect `/Game/<PackName>/...`).
  Move content only inside the Content Browser.

## Game structure

- Classes: Rogue (Daredevil, Assassin), Ranger (Crossbowman, Deadeye), Wizard (Battle Mage, Monk),
  Warrior (Paladin, Dark Knight). M1 = ranged slot (left click, full auto), M2 = melee slot (right click),
  Shift = Dash, Q = Basic, R = Ultimate. Subclass is picked from the mentor NPC at the start of stage 3 and
  lasts one run: replaces Basic + Ultimate, tweaks the dash, swaps the weapon, adds stat modifiers.
- Full skill/weapon reference: Google Doc "Class and Subclass Skills" in the user's Drive.
- Rarity: Common, Uncommon, Rare, Unique, Legendary. Currencies: gold (lost on death), Memoria (meta).
- Run flow: Camp → World 1 stages Forest → Pantheon → Astoria → (stage 4) ; each stage = Start room, combat
  rooms (1 to 3 exits after each: combat or shop/elite; portals today, walk-through passages planned), boss after a minimum number of cleared rooms. Rooms never
  repeat in a run. Death → camp (materials and weapons kept, gold/accessories/level reset).
- Levels: `Content/Levels/Camp`, `Content/Levels/Menu`, `Content/Levels/Stages/<Stage>/...`
  (e.g. `Astoria_3/Astoria_Start` holds the subclass NPC).

## Chests, health shards, room rewards (built 2026-12-22)

Full write-up: https://claude.ai/artifact/3FuLRN8iWkC4X9RF8wE2Km (also secrets rules and the pact idea).

- **Every number that may need tweaking belongs in a data table** (user rule). `DT_ChestsCPP` (a row per chest type: weight,
  gold cost, health cost, accessories shown, low health deal, Blueprint), `DT_RoomRewardsCPP` (row `Default`, plus an optional
  row named like a stage), both in `DataTables/Loot`; rarity odds in `DT_RarityWeightCPP`. Assets and sounds: Project
  Settings → Game → Room Rewards.
- Code in `Loot/`: `ARewardSpot` (placed by hand, Spot Type Chest or Health Shard), `URoomRewardsComponent` (on the room
  director; seeded rolls), `APathfinderChest`, `UPathfinderChestChoiceWidget`, `AHealthShard`. Combat rooms only.
- Chests: usually one, sometimes two (never the same type), rarely none. Locked until the room is cleared.
- Health shard: at most ONE per room, used with the interact key and never by touch (accessories may scale with missing
  health). Instant, no montage, the player keeps their speed.
- Blood chest: costs part of max health, Rare or better. With less health than the cost it leaves the player at 1 health and
  uses the `Blood_LowHealth` odds (Unique or better). `AccessoriesShown` (normal price)
  and `LowHealthAccessoriesShown` (1 health deal): 1 = random accessory, 3 = the player chooses. Which one is to be playtested.
- Miser's Tooth (`Acc_Relic_MisersTooth`): secret-only accessory, damage from unspent gold.
- Room cleared sound: Project Settings → Game → Room Flow → Sounds (no sound chosen yet).
- `BP_BasicChest` is the old chest, only in old Forest maps. Not built: real chest models, secrets, compass.

## Dialogue and lore (built 2026-12-22)

Full write-up: https://claude.ai/artifact/2R8xiS339bL4wPnRWb9J2h. Story so far: https://claude.ai/artifact/7kn9cb9A3ujtmgumh7tsvV.

- User rules: listening only, NEVER player choices; the player character talks back. Player portrait on the left with
  the box to its right, NPC portrait on the right with the box to its left. Whoever isn't speaking has no portrait.
- Tables in `Content/Systems/Dialogue`: `DT_DialogueCPP` (one row per conversation: NPC, conditions, priority, repeat
  rule, lines), `DT_DialogueSpeakersCPP` (name, title, portrait), `DT_LoreItemsCPP`. Settings: Project Settings → Game → Story.
- Interact on an actor with a **Dialogue** component (`BP_NPCBASE` has one; set its Speaker) plays the conversation first, then
  its normal Event Interact (the menu). Highest priority wins. One new conversation per NPC per level visit; only
  reactions to lore from the latest run don't wait. Skipping counts as heard.
- Priorities: 100 first meeting, 80 lore, 60 to 70 last run, 40 milestones, 20 other, 0 small talk (off by default).
- Lore items are kept for good, also after death. Give one with **Grant Lore Item** (Lore Subsystem). NPCs react on the
  first return to camp: conditions At Camp + Lore Item Found In Latest Run.
- Run history, heard conversations and lore are in the meta save (`FStoryProgress`). Giving up or closing the game
  mid-run counts as Abandoned, not as a death.
- Placeholders: all lines, names and portraits. Not built: real lore items and pickups, collection menu, "lore found" popup.
  Gamepad buttons are untested.

## Level design decisions (decided 2026-12-16)

**Before any level, enemy, wave, chest or room work, read `Docs/LevelDesignDecisions.md` in full.** It is a saved copy of
the live Claude Doc "Level design decisions" (https://claude.ai/artifact/QUfErq71pvYdXoJkLUMdQ8), which is the source of
truth. Don't edit the copy. All nine sections are decided; what follows here is only a summary. If a request goes against these decisions, tell the user first.

- CURRENT SCOPE: only the Forest stage. Other stages wait until Forest feels right; "Jungle" is a placeholder name.
- Levels are chains of handcrafted rooms, not one large open map. A winning run takes 30 to 45 minutes.
- Combat room anatomy: a safe entrance overlooking the arena (3 to 5 seconds to look) → one main arena → zero to two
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
- Keep sky, sun, fog and post-processing grouped together, so they can move to a shared stage lighting level.

Philosophy (section 2). When two goals conflict, the higher one wins: combat (including readability) → secrets and
risk → variety between runs → beauty → environmental storytelling.

- Secrets: three or four hand-placed spots per combat room, zero to two active per run, each with a visible clue.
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
- Camera: Target Arm Length 350 (3.5 m). Keep solid objects at least 4 m from each other and from the arena wall.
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

- From the entrance the player sees the whole arena, one large landmark (unique per room), every exit (usually on
  different sides), and a worn dirt path from the entrance that splits toward each exit.
- The arena is the brightest area, the surrounding forest is darker, and open exits are the brightest thing near them.
- Reserved colors, each paired with a shape: red = enemy danger (outline bright with a dark edge, for colorblind
  players), cyan = exits and interactables, gold = chests and rewards, hot pink = exploding plants.
- Exits are closed and dark during the fight, then light up with a sound. A floating symbol above each shows the room
  type (elites and bosses use their own icon); walking up also shows the name.
- Off-screen attacks: red arrow at the screen edge about 1 second before the hit, attacks only, max three.
- No map. Compass = thin white bar with tick marks at the top center. Chests (gold, until opened, dimmed in fights),
  exits (their symbol, once open), enemies (red dots, in fights). Secrets are NEVER on it. Things behind the player
  wait at the nearer end of the bar.

Exploration and rewards (section 7). Numbers are starting points.

- About one accessory per combat room, 12 to 15 in a run.
- Chests (changed 2026-12-22, built): see "Chests, health shards, room rewards". Weights Basic 60, Enchanted 20, Choice 20,
  Blood 10, in four hand-placed spots per room. A room's gold should pay for a Basic chest with about a third left over
  (not balanced yet, the user wants to do that later).
- The Cursed chest is DROPPED. Its idea becomes a "pact" like Chaos in Hades: a handicap for three combats (e.g. one skill
  silenced), then a reward (e.g. shorter cooldowns). Not a chest; how the player gets one is undecided. Don't build it yet.
- Secrets: about every second combat room has one. Usually a short story piece; about once per run a strange accessory
  that chests and the shop never offer.
- Secrets can also hold lore items and crafting materials, are hinted at by the room, and can only be picked up after it is
  cleared (2026-12-22). What exactly they hold is still to be defined.
- Crafting materials are otherwise left out of rooms until crafting has a purpose. No puzzles for now.

Pacing (section 8). Numbers are starting points.

- Forest is tough from the start, but fair: new players are expected to die to it several times.
- Forest wave budgets rise on average but overlap, so strength is unpredictable: first combat room 55 to 65 credits,
  second 60 to 80, third 70 to 90. All three waves in one room share the same rolled budget.
- Healing: health shards (two to four spots per room, at most one shard, 10% or 25% health, interact to use, also mid-fight) and one
  shop potion per visit (40% health). Healing after a cleared room is a possible meta upgrade, NOT a default.
- Health shards are white crystals (green would disappear into the forest).
- Quiet room (new room type): a rest spot with a choice of one bonus, and a visiting character about half the time.
  Offered at most once per stage, never counts toward the rooms needed for the boss.
- Forest order: start, combat, combat, combat, guaranteed shop offer, boss; elite and quiet rooms are optional exits.
- Shop room (decided 2026-12-18): small safe room about 25 to 30 m, mainly flat (an exception to the three height
  levels, like boss arenas). Entrance leads straight to the merchant's camp (the landmark: wagon or tent, lanterns,
  campfire), exits just past it. Warmer light, calmer music, merchant gets the cyan symbol, nothing red. No enemies:
  the room counts as cleared on arrival, no arena trigger. Three doorway spots following the normal exit rules; before
  the boss only the boss exit opens, earlier in the stage one to three open. Map name: Forest_Shop.
- Cave system (decided 2026-12-18): optional, harder branch with better rewards. Entered from Forest_Cave_Entrance (a
  surface room in the normal random pool) through one of its exits, which sits lower and looks like a cave mouth.
  Cave levels 1 to 3 are random cave rooms (all exits go deeper; types can be combat, treasure, rest spot or shop;
  sometimes both combat). Level 4 is a fight; after it, one exit returns to the surface, the other leads to the elite
  cave room, which also returns to the surface. No way out before level 4. Cave rooms count toward the boss threshold.
  Look: carved dwellings of Għar il-Kbir (Malta) and Cappadocia: large carved chambers following section 3 (60 m, three
  height levels, no narrow passes; tunnels only as passages), ceilings about 12 to 15 m, rock-cut terraces joined by
  4 m ramps (no stairs/ladders), a collapsed roof opening lighting the arena center. First build: three cave rooms, a
  level 4 room, the elite room. Rewards, difficulty and cave healing (shards or cave shop) are still open.

BUILT 2026-12-22 for Forest, passed automatic tests, NOT yet playtested by hand for feel and class fairness. Full
write-up: https://claude.ai/artifact/W54BmGewG3uwy1ttFxUHAX. The "not built" list in the decisions doc may still name these.

- Waves start when the player enters the arena (`BP_ArenaTrigger`). Rooms without one start when the room loads.
- Melee, rusher, tank and bomber (`Content/Characters/Enemies/Forest`), slime and shooter (`BP_Enemy_Slime` and
  `BP_Enemy_ThornSpite` in `Standard_Enemy`). All use placeholder bodies.
- Champions (any normal enemy; purple glow), limits per role, attack limits, squads.
- Random room strength: Room Budgets and Champion Chance in `DT_StagesCPP`, row `Forest`. Enemy numbers:
  `DT_EnemyStatsCPP`, `DT_EnemyRewards`, `DT_EnemyCardsCPP`.

Decided but NOT BUILT yet (the code still opens a new map at every portal):

- Compass, off-screen attack arrows, floating exit symbols.
- Shop potion, quiet room.
- Pacts, secrets and what they hold, story pieces, Reward Spots placed in the Forest rooms.
- Exploding plants, secret spot activation, enemy highlights and foliage that fades near the camera.
- The next room streams in while the player walks the passage, then the old room unloads. Portals stay only for
  leaving camp and changing stage. Fallback if streaming fails its test: portals with a short effect.

Forest build plan (finish each step before the next):

1. Forest_Room1 without World Partition (commit to Git first).
2. Blockout: sculpted Landscape ground, then simple shapes for cliffs, raised areas, bridge, entrance, exits,
   landmark and spawn points.
3. Arena trigger starts the waves. (Built)
4. Rusher and shooter, plus limits on wave size and roles. (Built)
5. Playtest with all four classes until the fight is fun.
6. Second room blockout + streaming test, including enemy navigation.
7. Compass, exit symbols, screen-edge attack arrow.
8. Chests with random spots and health shards (built, spots still to be placed), shop potion.
9. Other three combat rooms, with tank, bomber and champions. (Enemies and champions built)
10. Exploding plants, quiet room, secrets, pacts.
11. Art pass: foliage, ground painting, lighting, enemy highlights.

Systems: blockout (CubeGrid), Landscape (sculpting only) and nav mesh now; level streaming next; ground painting, PCG and level instances in the art pass.
Not used for rooms: World Partition, Data Layers, HLOD. Streamed room maps must be in the packaging map list.
Still open: gold per room vs chest price, champion name, pact rules.

## Building room levels in the editor (Unreal MCP)

- Each room level needs exactly one **BP_RoomDirector** (`Content/Systems/RoomFlowSystem`). Its Wave Director
  component runs generated waves when the room's DT_RoomsCPP row uses Generated Waves.
- Place several **BP_SpawnPoint** actors around the arena (same folder); their Spawn Point Type must match the
  enemy cards. Spawns snap to the navmesh, so the room needs a **NavMeshBoundsVolume** covering the floor.
- Combat rooms need a **BP_ArenaTrigger** (same folder) across the whole way into the arena, right after the safe
  entrance. Never in Shop, Start or Boss rooms.
- Portals: **BP_BasePortal** (child of C++ `ARoomPortal`), placed where the player exits (still used until
  passages are built). Player start: a PlayerStart.
- Enemies must be child Blueprints of BP_EnemyBase (AI = AIC_EnemyBase + ST_EnemyMelee StateTree).
- A new room also needs a row in `DT_RoomsCPP` pointing at its level, or the run will never pick it.
- Every level of every stage is generated with the shared **LevelKit** (`SourceArt/Scripts/LevelKit/`): one data file
  per room in `SourceArt/Scripts/Rooms/<Map>.py` (read `Rooms/README.md` first), `build.py` for ground, checks and
  meshes, and `editor_build.py` (sent to the MCP ProgrammaticToolset) for the Unreal side. Don't write a separate
  generator per room: extend the kit (new stage palettes, door or landmark styles) and keep ClaudeTest2 reproducing.
- Dirt paths are desire lines, never a simple cross (user rule, 2026-12-21): they bend around cover, height and water,
  split in staggered Y-forks (25 to 60 degrees, at most three arms, never one junction for every exit, never a T), vary
  in width (wider near the entrance, narrower toward exits, faint trails to viewpoints), and leave the arena center as
  grass rather than cutting it into quadrants. `build.py <Map> check` runs a PATH CHECK (no straight run over 12 m inside
  the arena, junction shapes, no crossings): fix the PATHS until it passes. Existing rooms with a cross (e.g.
  ClaudeTest2) fail it and get new paths when they are next touched.
- Every room map has a description in `Docs/Levels/<MapName>.md` (index: `Docs/Levels/README.md`). Read it before
  changing a room; update it (layout, rules comparison, guesses, playtest notes) and commit it with the map.

## Debug console commands

`Run.StartAtStage <N>`, `Run.ReturnToCamp`, `Subclass.Reset`, `Meta.ResetSave`, `Meta.GiveMemoria`,
`Meta.GiveCurrency`, `Meta.GiveMaterial`, `Pathfinder.DebugDamage 1`, `Difficulty.Print`.
Fights: `Waves.ForceCombatRoom <N>` (next room fights like the stage's Nth combat room), `Waves.ForceChampion 1` (both:
0 = normal), `Room.KillEnemies`.
Rewards: `Chest.Spawn [Basic|Enchanted|Choice|Blood]`, `Shard.Spawn [Large]`, `Player.Hurt [Percent]`, `Accessory.Give <name>`.
Story: `Dialogue.List [NPC]`, `Dialogue.Play <row>`, `Dialogue.Reset`, `Dialogue.SetLastRun <Died|Won|Abandoned> [enemy ID]
[stage]` (camp only), `Lore.Give <row>`, `Lore.Reset`.
Room playtest stats (`RoomFlow/URoomPlaytestSubsystem`, debug builds only): every combat room played appends a row to
`Saved/Playtest/RoomPlaytest.csv` (map, class, fight time, kills, hits taken/avoided, damage, lowest health, result).
`Playtest.Stats` prints the current room, `Playtest.Label <tag>` tags rows for A/B tests, `Playtest.Enabled 0/1`.
Log category: LogRoomPlaytest.
Useful log categories: LogWeaponManager, LogWeaponBase, LogEnemyTasks, LogEnemy, LogRoomFlow,
LogWaveDirector, LogArenaTrigger, LogDialogue, LogLore, LogChest,
LogRoomRewards, LogHealthShard.
