> Snapshot of the Claude Doc "Level design decisions" (rev 130, Dec 23, 2026). The Claude Doc is the source of truth. Do not edit this copy.

# Level design decisions

Dec 16, 2026 · @lakin

This is the source of truth for how levels are designed in Pathfinder: Other Earth. Sections are settled one at a time, in order.

- **Decided** means agreed, and levels get built to it.
- **Proposed** means a recommendation that is waiting for a yes.
- **Open** means a question that still needs an answer.
- If work starts to drift from something marked Decided, it gets flagged first. Either the work changes back, or the decision is changed here and recorded in the decision log.

**Current scope (Dec 17, 2026):** only the Forest stage is being worked on. Pantheon, Astoria and the fourth stage wait until Forest feels right. Jungle is only a placeholder name.

## Art direction

**Decided (Dec 18, 2026):** the game is 3D stylized, with an overall anime and fantasy theme. Every room, prop and effect is built to fit that look.

- **Style:** 3D stylized, not realistic. DragonSword: Awakening and Genshin Impact are the references for the overall look.
- **Theme:** anime and fantasy, which matches the game’s isekai story and its item names.
- **Never pixel art.** All assets are 3D stylized, or 2D stylized for icons and UI.
- **Using references:** a reference image gives its shape, color palette and shading, not its rendering style. A realistic photo, such as the Malta and Cappadocia caves, or a pixel-art image still becomes a 3D stylized asset.

| Section | Status |
| --- | --- |
| 1. Level approach | Decided |
| 2. Level design philosophy | Decided |
| 3. Combat arena design | Decided |
| 4. Class-specific considerations | Decided |
| 5. Enemy encounter design | Decided |
| 6. Navigation and readability | Decided |
| 7. Exploration and rewards | Decided |
| 8. Level pacing | Decided |
| 9. Unreal systems to learn | Decided |

### Art pass process

**Guidance (2026-12-20):** the art pass replaces a room’s blockout layer by layer with real assets, without changing anything the gameplay depends on. It comes after the room’s playtests (Forest build plan step 11), because art makes layout changes slow. The start room has no fights, so it is the room to practice on.

Order of work, large to small:

1. **Lighting and atmosphere:** sky, sun, fog and post-processing. They set the colors everything else is judged against. Keep them grouped for the shared stage lighting level.
2. **Ground:** a Landscape material with paint layers (dirt, grass, sand, rock), painted in Landscape mode → Paint. The blockout’s painted color map shows where the bands go.
3. **Large shapes:** cliffs, banks and hero pieces. Art collision stays close to the blockout shapes, so walls, ramps and the nav mesh do not change.
4. **Medium scatter:** trees and boulders, placed with the Foliage tool or PCG. Both use instancing: cheap to draw, and each instance can still be edited.
5. **Small details:** bushes, grass, flowers, decals and props. Grass and bushes get no collision.
6. **Effects:** particles, light shafts, the glow at the exits.
7. **Check from the game camera** after each layer: exits stay the brightest thing near them, enemies and attack warnings read against the scenery, and the nav mesh still covers the floor.

Working habits:

- Keep the blockout until each layer is done. New art goes in its own Outliner folders (for example Art/Rocks); hide the matching blockout folder to compare, and delete a blockout piece only when its replacement is finished.
- Hero pieces (landmarks such as the Fallen Warden) are custom models, not pack assets. The blockout mesh is their size and silhouette guide and stays in as a proxy until the model exists.
- One master material plus material instances, so every asset shares the same stylized shading and palette. Mixing packs without this gives an “asset flip” look.
- Reused clusters (a rock with bushes and flowers) become Level Instances or Packed Level Actors.
- Blockout meshes merge many objects into one (all bushes of a room in one mesh): fast to build, but no per-object editing, culling or LODs. Final art uses instancing instead (Foliage tool, PCG, instanced static meshes).

Packs in the project for the art pass (contents not reviewed yet):

| Need | Pack in Content |
| --- | --- |
| Sky and clouds | FAB\_PACKS/GoodSky, FAB\_PACKS/StylizedVolClouds |
| Shading and post-processing | FAB\_PACKS/SimpleCelShading, FAB\_PACKS/PostProcess\_FX, StylizedShadersPack |
| Ground surfaces | FAB\_PACKS/StylizedSurface\_Lite |
| Rocks and cliffs | Stylized\_LowPoly\_Rocks\_JayantChakradhariAssets |
| Trees, bushes and plants | FAB\_PACKS/VRS\_LowPolyNatureEssentials, Environment/SM\_LowPolyPine\_01 |
| Effects | RPGEnvironmentVFX, FAB\_PACKS/Vefects |

## 1. Level approach

**Decided (Dec 16, 2026):** a run is a chain of handcrafted rooms joined by short passages the player walks through, with no loading screens. A full winning run takes 30 to 45 minutes.

### What the player should feel

Every choice in this section comes from these four preferences:

| Preference | What it decides |
| --- | --- |
| The best moments are not knowing the next room and choosing the next door | Connected rooms with a choice of exits, not one large map |
| On arrival, a few seconds to look, then a fight | The fight starts when the player enters the arena |
| Loading screens made Sole Salvation feel disconnected | Rooms are physically joined by passages |
| A winning run lasts 30 to 45 minutes | Short, focused rooms |

### Map structure

**Decided:** connected rooms (Approach 2). The one large Risk of Rain 2 style map (Approach 1) is dropped.

- Returnal and Hades are now the references for level structure. Risk of Rain 2 stays a reference for chests, items and camera.
- Returnal works the same way. Housemarque describes it as [handcrafted spaces connected procedurally](https://www.unrealengine.com/developer-interviews/deciphering-the-narrative-driven-procedural-horror-of-returnal). Morbid Metal’s developer also describes [hand-crafted rooms stitched together procedurally](https://gamingbolt.com/morbid-metal-interview-shapeshifting-level-design-combat-and-more).
- A designed arena can be tuned for every class. An open map cannot guarantee where a fight happens.
- The existing World → Stage → Room flow, waves, shops, elites and bosses all carry over.

### Anatomy of a combat room

1. **Entrance:** a short, safe spot that overlooks the arena. The player gets about 3 to 5 seconds to read the space.
2. **Arena:** one main fighting space. Crossing into it starts the waves.
3. **Side pockets:** zero to two small detours for a secret. Each takes 20 seconds or less.
4. **One to three exits:** visible from the arena, closed during the fight, and open once the room is cleared. Each exit should feel like it leads somewhere different, and where they sit changes from room to room. Usually they are on different sides, and with three exits there is usually one on each side (left, far and right). Two exits on the same side are fine when they are far apart (about 30 meters or more) or at clearly different heights, such as one heading down toward a cave and one climbing toward the surface. They are never close together at the same height.
5. **Passage:** a short walk to the next room.

Each exit shows what type of room is behind it, such as combat, elite or shop. It never shows the layout, so the player makes a choice and still gets a surprise.

**Number of exits (decided Dec 19, 2026):** a cleared room can offer one, two or three exits, not always two. A single exit gives the player no choice, so it is used only where the run needs it, such as the shop right before the boss. Most rooms offer two or three.

**Proposed:** each room map is built with three doorway spots, and the run decides how many open. Unused doorways stay sealed, for example by rubble, roots or a closed gate, so they look like part of the room.

### Run and room length

This budget assumes four stages with three combat rooms each:

| Part of a stage | Short run | Long run |
| --- | --- | --- |
| Three combat rooms | 4.5 min (1.5 each) | 6 min (2 each) |
| Boss | 2 min | 3 min |
| Start room, shop and passages | 1 min | 2 min |
| **One stage** | **7.5 min** | **11 min** |
| **Four stages** | **30 min** | **44 min** |

**Decided:** a normal combat room takes 1.5 to 2 minutes, including looking around and looting. Choosing an elite fight or an extra shop pushes a run toward the long end.

### Loading between rooms

**Decided:** stream the next room in while the player walks through the passage.

Loading screens come from how rooms are loaded, not mainly from budget. Opening a new map destroys the current world and then loads the next one. Epic’s documentation calls this kind of travel [a blocking operation](https://dev.epicgames.com/documentation/en-us/unreal-engine/travelling-in-multiplayer-in-unreal-engine). Level streaming keeps one permanent level running and [loads and unloads other levels around it](https://dev.epicgames.com/documentation/unreal-engine/level-streaming-overview-in-unreal-engine). The project currently opens a new map at every portal.

How the swap works:

1. The player clears the room and its exits open.
2. The player picks an exit, and the chosen room starts loading.
3. The player walks the passage, which bends so the next room is never seen popping in.
4. The far door opens once the next room is ready.
5. The near door closes, and the old room unloads.

Only the current room and the chosen room ever exist together, so no full map layout has to be generated.

Portals stay in two places: leaving camp, and moving to the next stage after a boss. A new stage is a new place, so a portal makes sense there.

**Fallback:** if the test below fails, rooms keep streaming but connect by portal with a short effect.

### Technical changes needed

- The room director must only track enemies in its own room. It currently searches the whole world.
- Exits must only react to their own room being cleared. Every portal currently listens to the same event.
- Waves must start from an arena trigger, not on load.
- Enemies must be able to navigate in a room that was streamed in. This is the biggest technical risk, so it gets tested first.
- Saving and restoring run state at each portal must be revisited, because the player is no longer destroyed between rooms.
- Sky and lighting must come from one shared place per stage.

### Rules for building rooms

- Every room is its own map, with one room director, one entrance and one to three exits. A shop right before the boss opens only the boss exit.
- Exits can sit on any side of the room except the entrance side. The passage behind each exit bends so the player comes out facing the same world direction every time. Rooms can then be lined up without being rotated.
- Entrances and exits all use one standard doorway size.
- Walls, cliffs, trees or fog block the view past the edge of a room.
- No gameplay logic goes in the Level Blueprint.
- Sky, sun, fog and post-processing stay grouped together, so they can move to a shared stage lighting level.
- No World Partition in rooms. It is meant for very large maps.

### Number of rooms

**Decided:** five combat rooms per stage is the target, and Forest gets there first. Each stage has three today. Since rooms never repeat in a run, three rooms means the player sees almost all of them every time, which removes the surprise.

### Build order

1. Block out Forest\_Room1 with simple shapes, following the room anatomy and rules above.
2. Playtest it until the fight is fun.
3. Block out a second Forest room and test streaming between the two, including enemy navigation.
4. Build the remaining rooms only after that test passes.

All eight playable Forest maps, including Forest\_Room1, appear to have World Partition turned on. That needs fixing before step 1. The Pantheon, Astoria and Jungle maps do not have it.

## 2. Level design philosophy

**Decided (Dec 16, 2026):** combat comes first, and secrets come second. When two goals conflict, the one higher on this list wins.

1. **Combat:** the fight is fun, fair and easy to read for every class.
2. **Secrets and risk:** there is always something worth looking for.
3. **Variety between runs:** the same room can still surprise the player.
4. **Beauty and atmosphere:** rooms look lush and alive.
5. **Environmental storytelling:** the world hints at the story without stopping the player.

### What each goal means

| Goal | Rule |
| --- | --- |
| Combat encounters | If a prop, slope or effect makes a fight worse, it moves or goes. |
| Navigation and readability | The player can always see enemies, attacks and exits. This counts as part of combat. |
| Exploration | Secrets are small and close by, never a long detour. |
| Risk and reward | The best rewards ask for a price. |
| Verticality | Every arena has several height levels. High ground helps but is never required. |
| Roguelite progression | Rooms stay the same shape, while secrets, enemies and rewards change. |
| Environmental storytelling | Told through scenery and secrets. Full conversations stay with NPCs. |

### Secrets

A secret in a fixed place is only a surprise once, and players will see the same rooms over many runs.

- Each combat room has three or four hand-placed secret spots.
- Each run activates zero to two of them, which matches the side pocket limit in section 1.
- Every active secret has a visible clue, such as a gap in the trees, an odd light or a strange landmark.
- Skipping every secret never makes a run unwinnable.

### Risk

- The price is gold, or health for the Blood chest (section 7). A pact, still an idea, would cost a temporary handicap.
- The player always sees the price before paying, and can always walk away.
- Paying a price can never kill the player.

### Height

- Every combat arena has at least three height levels: low ground, the main floor and raised areas (section 3). Boss arenas and the shop room are the exceptions and are mainly flat (shop room: section 8). High ground helps but is never required.
- Nothing in a fight requires jumping, because the player currently cannot attack while in the air.
- Melee classes and melee enemies can reach every level. No spot is safe from every enemy.
- Falling never kills the player. Drops inside the fighting floor are 4 meters at most.
- Deep ravines and tall waterfalls are scenery at the edge of the fight, not part of it.

### Thick scenery

**Decided:** forests stay thick, and enemies are made to stand out against them.

- Enemies get a highlight, such as an outline or glowing eyes, in a color the scenery never uses.
- Attack warnings on the ground and enemy projectiles must also show up clearly against grass and leaves.
- Grass, bushes and leaves are soft. They never block movement, shots or the camera, and they fade when they come between the camera and the player.
- Tree trunks and rocks are solid, so they are placed on purpose as cover and spaced for dashing.

**Check:** if playtests of Forest\_Room1 show enemies are still hard to see, the arena floor gets thinned out first and the edges stay thick.

## 3. Combat arena design

**Decided (Dec 16, 2026, updated Dec 17):** arenas are about 60 meters across, with several height levels and room for large scenery. Most fights happen in wide clearings.

All sizes below are starting points to confirm in playtests. One meter is 100 Unreal units.

### Arena types

| Type | Share of rooms | Out of 20 rooms | Forest (5 rooms) | Best for |
| --- | --- | --- | --- | --- |
| Wide clearing | 55% | 11 | 3 | Dashing, long shots, clear view of enemies |
| Rocks and trees | 30% | 6 | 1 | Flanking, blocking shots, splitting groups |
| Ledge over a lower area | 15% | 3 | 1 | Shooting from above or dropping in |

- Twenty rooms means four stages with five combat rooms each.
- Narrow passes are not used. They leave no room to dash away, and they can become the best answer to every fight.
- Forest\_Room1 is a wide clearing, because it is the most common type and the simplest to test.
- Boss arenas are also clearings, but larger and mainly flat (see Height and scenery).

### Sizes

**Updated Dec 17, 2026:** the first test room was 40 meters across and felt small, enclosed and flat. The baseline is now 60 meters.

**Exception (Dec 20, 2026):** the Mountain Lake room (`Forest_Lake_Claude`) is about 70 meters across. The baseline for every other combat room stays 60 meters.

At 10 meters a second, a sprinting player crosses a 60 meter arena in about 6 seconds.

| Arena | Fighting floor | Solid objects |
| --- | --- | --- |
| Wide clearing | About 60 m across | Two to four rock outcrops, near the edge |
| Rocks and trees | About 60 m across | Ten to fourteen, spread out |
| Ledge over a lower area | About 60 by 45 m | Two to four in the lower area |
| Boss | About 70 m across | Few or none, depending on the boss |

- The fighting floor is the area players and enemies can walk on. Ravines, cliffs and waterfalls around it make the whole room larger.
- Dodges travel about 6 to 8 meters, and the longest blink is 15 meters.
- Most ranged skills reach 25 meters, and the Deadeye reaches 35 meters.
- Enemies never spawn within 8 meters of the player, and at most 10 are alive at once (section 5).
- **Check:** melee enemies need about 12 seconds to cross 60 meters. If fights run past 90 seconds or the Warrior spends too long chasing, move spawn points closer or add rushers before shrinking the arena.

### Height and scenery

**Decided (Dec 17, 2026):** every combat arena has at least three height levels, and every room has one large piece of scenery.

**Boss arenas (Dec 18, 2026):** the fighting floor is mainly flat, with gentle slopes at most. The low, main and raised levels are not required, though a boss can add height if its fight needs it. Cliffs, waterfalls and layered backdrops still surround the arena, outside the fighting floor.

| Level | Height compared with the main floor | Examples |
| --- | --- | --- |
| Low | 2 to 4 m below | Stream bed, shallow ravine, sunken hollow |
| Main floor | 0 m | Most of the fighting, on ground that rolls and tilts by up to about 15 degrees |
| Raised | 2 to 4 m above | Rock outcrop, ruined platform, root mound |

- Levels connect by ramps or slopes at least 4 meters wide and no steeper than about 30 degrees. Every level has at least two ways in and out.
- Players and melee enemies can walk to every level, with no jumping needed.
- Inside the fighting floor, no drop is deeper than 4 meters, so falling only costs time.
- Deep ravines, cliffs and tall waterfalls sit at the edge of the fighting floor or beyond it. Invisible walls keep players out, so falling never kills.

**Bridges**

- A bridge crosses a ravine to another part of the room, such as a side pocket, an exit or a raised area.
- It is at least 6 meters wide, so it never becomes a narrow pass.
- It is never the only way to an area the fight needs.
- Where it passes over the fighting floor, it is at least 6 meters above it, so the camera stays clear.
- It has low railings or raised edges, so a dash cannot throw the player off.

**Scenery**

- Each room has one large view feature, such as a waterfall, a ravine with a bridge, or a tall rock outcrop. It can also be the room’s landmark.
- No two Forest rooms use the same view feature.
- Water is shallow enough to walk through, or it is blocked off. There is no swimming.
- During the blockout, scenery is simple shapes. A blue plane stands in for water.

### Visual references

**Decided (Dec 17, 2026):** Forest rooms aim for the layered, rolling look of these four references. The images are saved in the project at `Docs/LevelReferences`.

| Reference | What it shows | What the game takes from it |
| --- | --- | --- |
| 1. Bridge view | An arched bridge with railings, seen from behind the character, with trees beside it on lower ground | A bridge feels raised because the ground drops away beside it and treetops reach the bridge |
| 2. Sloped hill | The character runs up a broad grass slope toward rock outcrops and trees on a ridge | The fighting floor itself rolls and tilts, instead of being flat with separate platforms |
| 3. Terraces | Plateaus with rock edges, a river cutting through low ground, cliffs in the distance | Height steps are easy to read because of exposed rock faces and changes in ground color |
| 4. Waterfall and bridge | A waterfall drops from a cliff into a stream, and a stone bridge crosses the stream | Water follows the height: it falls from high ground and runs through low ground, where a bridge crosses it |

### What the references teach

- **Layers:** every view has a near layer, a middle layer and a far backdrop, each at a different height. Height fog makes the far layers lighter, which adds depth.
- **Rolling ground:** the main floor tilts and rolls by up to about 15 degrees. Steeper changes use the ramps and raised areas above.
- **Readable steps:** every height change of 1 meter or more shows an exposed rock face, so it never looks like a flat change of color.
- **Ground colors:** dirt paths, grass, sand and rock are painted in bands. This makes ground look layered even where it is nearly flat. Reference 3 uses both real height and color.
- **Water logic:** a waterfall starts on high ground, the stream runs through the low area, and a bridge crosses the stream.
- **Tall backdrop:** cliffs 15 to 30 meters tall rise beyond the edge of the room, with open sky above them. This answers the enclosed feeling of the first test.
- **Bridges:** arched, with railings, and with the ground dropping away beside them. The bridges in the references are about 3 meters wide, but this game’s stay at 6 meters or more, so they never become a narrow pass.
- **Framing:** trees and cliffs frame the view toward the exits, and the dirt path leads the eye there.

### Keeping clearings interesting

Most rooms are clearings, so each one needs its own identity. No two clearings in a stage share the same combination of these:

- **Shape:** round, long, crescent or split by a shallow stream.
- **Ground:** a raised outcrop, a sunken stream bed, a shallow bowl or a ravine edge with a bridge.
- **Landmark:** one large feature, such as a giant stump, a ruin or a fallen statue.
- **Twist:** exploding plants, a low mound or a few rocks near the edge.

### Layout rules

- From any spot, the player can dash in at least two open directions. There are no dead ends or sharp corners.
- Gaps between solid objects are about 6 meters, and never less than 4.
- Solid objects are at least 2.5 meters tall, so it is always clear that they block shots.
- Every arena has one clear sightline of at least 30 meters for long-range classes.
- Raised areas are 2 to 4 meters high, and in a ledge arena the high ground takes up a quarter of the floor at most. Every raised area has two ramps, each at least 4 meters wide.
- The center of a clearing stays open. Thick forest surrounds it, which keeps the scenery lush without hiding enemies.

### Camera rules

- Nothing hangs lower than 6 meters over the arena floor, including bridges.
- Solid objects keep their spacing near the arena edge, so the camera is not squeezed between a rock and the wall.
- Every arena is checked by playing it with the real camera, not from the editor’s top view.
- **Check:** the camera sits 3.4 meters behind the player and 0.6 meters to the right (over the shoulder, Target Arm Length 340, since Dec 26, 2026). Test walls on the player's right side too. Solid objects stay at least 4 meters from each other and from the arena wall, so it fits behind the player. If the player can zoom out further, test the gaps at the furthest zoom.

### Spawn points and enemy movement

- Each arena has 10 to 14 spawn points around its edge and on its raised areas, spread over every side.
- Enemies arrive from several directions, but the player always has an open way out.
- The whole arena floor, every ramp and every ledge is walkable for enemies.

### Hazards

**Decided:** the arena is only dangerous when the player makes it dangerous.

- Exploding plants are the first hazard. The player sets one off by hitting it.
- Explosions hurt enemies only, and enemies cannot set them off.
- About half of the rooms have them, with two to four plants in each.
- Each blast reaches about 4 meters, and the plant glows so it is easy to spot.

## 4. Class-specific considerations

**Decided (Dec 16, 2026):** a room may suit one class a little better, but every class can win every room. Speeds and limits below are starting points to confirm in playtests.

### Fairness target

- In the same room, no class clears more than 25% faster or slower than the average of all four.
- Players see a room’s type before entering but not its layout. They cannot pick a room to suit their class, so the advantage has to stay small.

### Which rooms help which class

| Arena | Slight edge | What keeps it fair |
| --- | --- | --- |
| Wide clearing | None intended | Packs give Warrior and Wizard big hits, while open space gives Ranger long shots |
| Rocks and trees | Rogue | Every class can use cover, and one long sightline stays open |
| Ledge | Ranger | Two ramps let enemies climb up, and melee classes can drop in |

Clearings are more than half of all rooms. If they favored Ranger, the whole game would, so they get tested the most.

### What each base class needs

Subclasses are only chosen at the start of stage 3. Forest and Pantheon are therefore designed for these four classes.

| Class | How it fights | What the room gives it |
| --- | --- | --- |
| Rogue | Pistol, sword and a 6 m dash | Open lanes to dash through, and stragglers to pick off |
| Ranger | Bow, and a dodge that steps backward | Open space behind it, and clear sightlines |
| Wizard | Piercing beam, and a blink of up to 15 m | Enemies that line up, and open landing spots |
| Warrior | Slowest, with short reach and a long charge | Packs of enemies, and long open lanes |

### What each subclass needs

These matter from Astoria onward.

| Subclass | What the room gives it |
| --- | --- |
| Assassin | A worthwhile single target, with open space behind it to teleport into |
| Daredevil | Enemies within 8 m of each other, for bouncing shots |
| Crossbowman | Enemies chasing in a line, for traps and piercing bolts |
| Deadeye | A 30 m sightline, but never a spot that is completely safe |
| Battle Mage | Loose groups to pull together, and a 20 m lane for the ultimate |
| Monk | Weak enemies to chain melee kills on |
| Paladin | Enemies that come to it, and nothing overhead when leaping |
| Dark Knight | Packs to heal from, and a clear line for the chain pull |

### Keeping long range honest

Staying far away is a good plan, but never a free win. Every normal fight mixes two threats:

- **Rushers** close the gap. They move at about 750, which is faster than any class runs and slower than any class sprints. Sprinting puts weapons away, so the player can escape a rusher or shoot it, but not both.
- **Shooters** fire back from a distance. Their shots are visible and can be dodged in the open.

### Grouping enemies for melee

Enemies form packs by chasing the player, with no special skill or terrain needed.

- Regular melee enemies share a similar speed of about 450 to 500. This is slower than every class runs, so they bunch up behind a moving player.
- Squads spawn together from the same spawn point.
- Enemies keep a small gap between each other, so a pack is easy to hit but does not stack into one spot.

### Testing every room

Most testing so far happens with Rogue, which is the fastest class. A room that feels right for Rogue can be too big for Warrior. Each room is checked in this order:

1. **Rogue:** does the room feel good?
2. **Warrior:** can the slowest class reach enemies without long chases?
3. **Ranger:** can the player stand far away and never be threatened?
4. **Wizard:** do enemies line up, and does blinking always land somewhere safe?

From Astoria onward, Deadeye and one Warrior subclass are added, because they are the two extremes of range.

## 5. Enemy encounter design

**Decided (Dec 16, 2026):** a normal fight is a solid group of 6 to 8 enemies per wave with steady pressure. Difficulty comes from which enemies show up together, not from bigger crowds or bigger health bars.

All numbers below are starting points to confirm in playtests.

### Enemy roles

| Role | What it does | How to beat it | Cost |
| --- | --- | --- | --- |
| Slime | Weak and comes in numbers | Any attack | 5 |
| Melee | Chases in a pack | Hit the whole group | 8 |
| Rusher | Closes the gap fast, then strikes | Shoot it early, or dodge and punish | 8 |
| Shooter | Stays 12 to 18 m away and fires visible shots | Close in, or shoot back | 10 |
| Bomber | Marks the ground from up to 25 m away, then hits that spot | Keep moving, then hunt it down | 15 |
| Tank | Slow, with a front shield that protects enemies behind it | Circle around it, or break the shield | 18 |
| Champion | A tougher version of any enemy above | Make it the priority target | 2.5 times the normal cost |

Champion is a placeholder name. Healers and flyers are saved for later stages.

### Crowd and pacing

- A normal room has three waves, each with the same budget. It averages 60 credits in the first room and rises from there (section 8). This keeps the pressure steady.
- Each wave is 6 to 8 enemies, with at most 10 alive at once.
- The next wave starts when about half of the current one is left, so there is never an empty arena mid-fight.
- The whole fight takes about 60 to 90 seconds, which fits the room time in section 1.

### Rules for a fair mix

- Every normal room has at least one rusher and one shooter.
- Alive at the same time: at most three shooters, one tank, one bomber and one champion.
- Attacking at the same time: at most two shooters firing and three melee enemies swinging. The others move into position.
- All enemies know where the player is as soon as the fight starts.

### Example squads

| Squad | Enemies | Cost | What it asks of the player |
| --- | --- | --- | --- |
| Pack | 3 melee, 1 shooter | 34 | Group them up while dodging shots |
| Hunt | 2 rushers, 1 shooter | 26 | React quickly, then close in |
| Shield wall | 1 tank, 2 shooters | 38 | Get around the shield |
| Bombardment | 1 bomber, 2 rushers | 31 | Keep moving while being chased |
| Slime rush | 5 slimes | 25 | Clear a crowd |

A Pack and a Hunt together cost 60 credits, which is one full wave of seven enemies.

### The two new enemies

**Bomber**

- It marks a 3 m circle on the ground for 1.5 seconds, then hits it. The mark shows up clearly on grass.
- It has low health and moves away slowly, so melee classes can catch it.
- It waits about 4 seconds between attacks.

**Tank**

- Its shield blocks normal shots from the front and protects enemies standing behind it.
- It turns slowly, so a dash gets any class around it.
- Heavy hits break the shield for a short time. Piercing skills go through it.

### Champions

- A champion has about 2.5 times the health and 1.25 times the damage. It is larger and has its own glow color.
- Champions can appear from Forest’s second combat room, in about one room in four. Forest has one per room at most, and later stages can have two, one after the other.
- They always drop extra gold.
- Mini-boss elites are different enemies, and they stay in their own rooms.

### How Forest introduces enemies

| Combat room | New enemies |
| --- | --- |
| First | Slime, melee, rusher, shooter |
| Second | Tank, champions |
| Third | Bomber |

Later stages reuse the same roles with a new look and one new twist each. This keeps the work manageable while each stage still feels new.

### Scaling through the run

- Enemy health and damage already rise with each stage and room.
- The wave budget also rises. It must buy tougher enemies and champions, not more bodies.
- A wave stays at 6 to 8 enemies for the whole run.

### Changes needed to the wave system

Built (Dec 22, 2026) and not yet playtested by hand. The list below is what was needed.

The budget, squads, overlapping waves, spawn warnings and stage scaling already work. These parts are missing:

- The system buys at random until the budget is spent, so a bigger budget means a bigger crowd. It needs a limit on enemies per wave and a preference for tougher ones.
- It has no minimum or maximum for each role.
- Rusher and Bomber need to be added as roles.
- The limit on enemies alive goes from 20 to 10, and the next wave starts at 50% left instead of 30%.
- Attack limits need to be added to the enemy AI.
- Champions need a way to upgrade a normal enemy when it spawns.

### Build order

All built (Dec 22, 2026), with placeholder bodies.

1. Rusher and shooter, before judging Forest\_Room1.
2. Tank.
3. Bomber.
4. Champions.

## 6. Navigation and readability

**Decided (Dec 17, 2026):** players read a room from its shape, light and color. There is no map, and a compass points to chests and exits.

This section covers Forest. Later stages get their own look once Forest works.

### What the player sees on arrival

The entrance overlooks the arena, and from there the player can see four things:

1. The whole arena floor.
2. One large landmark.
3. Every exit, closed, usually on different sides of the room (far, left or right).
4. A worn dirt path from the entrance that splits toward each exit.

Each room has one landmark that no other Forest room uses, such as a giant stump, a fallen statue or a broken arch.

### Light

- The arena is the brightest area, and the forest around it is darker.
- Open exits are brighter than anything near them.
- A secret’s clue is a small light or shape that looks slightly out of place.

### Color language

Each meaning has one color and one shape. Forest scenery stays in greens, browns and soft sunlight, so these colors stand out.

| Meaning | Color | Shape or effect |
| --- | --- | --- |
| Danger from enemies | Red | Outline, glowing eyes, ground marks |
| Exits and things to interact with | Cyan | Floating symbol |
| Chests and rewards | Gold | Glow around the object |
| Exploding plants | Hot pink | Pulsing bulb |
| Health shards | White | Glowing crystal |

- Red and green are the hardest pair for colorblind players. Enemy outlines are therefore bright with a dark edge, and every color comes with a shape.
- Rarity colors stay on items and menus, so they do not compete with this list.

### Exits

- Exits stay closed and dark during the fight. They light up with a sound when the room is cleared.
- A floating symbol above each exit shows the room type. It is large enough to read from the middle of the arena.
- Combat and shop use one symbol each. Elites and bosses use their own icon.
- Walking up to an exit also shows its name as text.

### Attacks from off screen

- A red arrow appears at the screen edge when an enemy the player cannot see is about to attack. It points toward that enemy.
- It shows about one second before the hit, or as soon as the attack starts if that is shorter.
- It only appears for attacks, not for every enemy nearby. At most three show at once.

### Compass

**Decided:** a thin bar at the top center of the screen shows which way to turn for chests, exits and enemies. The goal is that the player never wanders around looking for things, which is the part of Risk of Rain 2 to avoid.

| Marker | Look | When it shows |
| --- | --- | --- |
| Chest | Gold chest icon | From arrival until it is opened, dimmed during the fight |
| Exit | The same symbol that floats above the exit | Once the room is cleared |
| Enemy | Small red dot | During the fight |
| Secret | No marker | Never, the player finds it from its clue in the world |

- The bar is a thin white line with small tick marks. Icons slide along it as the camera turns.
- The middle of the bar is straight ahead. Anything behind the player waits at the nearer end of the bar, which shows the shorter way to turn.
- Icons grow slightly as the player gets closer. There are no distance numbers.
- Enemy dots also make the last enemy of a fight easy to find.
- The red screen-edge arrow is separate. The compass shows where enemies are, and the arrow warns that one is about to hit.

**Elite and boss rooms (decided Dec 23, 2026):** the compass is hidden, and the enemy’s large health bar takes its place at the top center. The compass comes back when the elite or boss is defeated. Champions in normal rooms don’t change the compass.

**Chests and secrets are different things.** A normal chest is always on the compass. A secret is never on it, so finding one still feels like a discovery.

### Camera check for every room

Each of these is checked by playing the room with the real camera:

- Standing with the back to any wall, the player can still see the fight.
- No leaf, branch or rock hides the player for more than a moment.
- The landmark is visible from most of the arena.
- Every exit symbol is visible from the middle of the arena.
- Enemies are visible from the entrance before the fight reaches the player.

## 7. Exploration and rewards

**Decided (Dec 17, 2026):** the player gets about one new accessory per combat room, always knows where the chests are, and finds secrets by paying attention.

All numbers below are starting points to confirm in playtests.

### What a run gives

| Source | How often | Accessories per run |
| --- | --- | --- |
| Main chest | One or two in most combat rooms, rarely none | About 12 |
| Strange accessory from a secret | About once per run | 0 to 1 |
| Shop | Guaranteed before each boss | Depends on gold left over |

Chests and secrets together give about 12 to 15 accessories in a run.

### Chest types

| Chest | What it does | Price | Share of main chests | Status |
| --- | --- | --- | --- | --- |
| Basic | One random accessory | Gold | 60% | Built |
| Enchanted | One random accessory, never Common | More gold | 20% | Built |
| Choice | Shows three accessories, and the player takes one | 1.5 times a Basic chest | 20% | New |
| Cursed | Rare or better | A curse, no gold | None | Dropped, becomes a pact |
| Blood | Rare or better. With less health than the price, the player can still open it: that leaves 1 health and gives Unique or better | 25% of max health, never kills | About 10% | New |

- Every chest shows its price before it is opened, and the player can always walk away.
- Chests stay locked until the room is cleared, so looting is a calm moment.
- A cleared room should earn enough gold for a Basic chest with about a third left over. The real choice is what to spend on: this chest, or saving for the shop.

### Where chests appear

- Each room has four hand-placed chest spots. The run rolls one or two chests, never two of the same type, and picks a spot for each.
- Main chests sit at the edge of the arena, never in the middle of the fight.
- Only combat rooms have chests. Shops, bosses and elites do not.

### Curses

**Changed (Dec 22, 2026):** there is no Cursed chest. The idea continues as a pact, like Chaos in Hades: a handicap for three combats, then a reward. How the player gets one is still open. The rules below were written for the chest.

- A curse lasts for the next three fights, including elites and bosses.
- The player sees the exact curse before opening the chest.
- Only one curse can be active at a time. Another cursed chest cannot be opened until it ends.
- An icon on screen shows the curse and how many fights are left.

First three curses:

| Curse | Effect |
| --- | --- |
| Frail | 25% less maximum health |
| Heavy | Dash takes 50% longer to recharge |
| Hunted | Every normal fight includes a champion |

### Secrets

- About every second combat room has one active secret, so a run has about six.
- Most secrets hold a short piece of the story and a little gold. It can be read in about five seconds. Until story pieces are made, these secrets hold only gold.
- About one secret per run holds a strange accessory that chests and the shop never offer. It changes how the player fights, instead of just raising a stat.
- A secret can also hold crafting materials. It can only be picked up after the room is cleared.
- Story pieces are kept after death and never repeat until all of them have been found.
- Forest starts with ten story pieces and three strange accessories.

### Left out for now

- **Crafting materials** are not placed openly in rooms until crafting has a purpose. Secrets can hold them. Boss material drops are not changed by this.
- **Puzzles** are not planned for Forest.
- **Optional bosses** are already covered by elite rooms.
- **Blood chest rules** are decided and built (Dec 22, 2026). Still to playtest: whether it gives a random accessory or a choice of three.

### What needs to be built

- Built (Dec 22, 2026): the Basic, Enchanted, Choice and Blood chests, random chest spots, and locking until the room is cleared. Not playtested yet.
- Chest and health shard spots placed by hand in every combat room, and real models for the new chests.
- Pacts, once it is decided how the player gets one.
- A separate accessory pool for secrets.
- Story pieces, and a place at camp to read them again.
- **To check:** real gold per room compared with the current Basic chest price.

## 8. Level pacing

**Decided (Dec 17, 2026):** Forest is tough from the start. Rooms get harder on average, but the player never knows exactly how hard the next one is.

All numbers below are starting points to confirm in playtests.

### Rhythm inside a combat room

| Moment | Intensity | Time |
| --- | --- | --- |
| Arrive and look | Low | 3 to 5 seconds |
| Fight | High and steady | 60 to 90 seconds |
| Loot and choose an exit | Low | 20 to 30 seconds |
| Walk the passage | Low | 5 to 10 seconds |

### A run through Forest

| Step | Room | Intensity |
| --- | --- | --- |
| 1 | Start room | Low |
| 2 | First combat room | High |
| 3 | Second combat room | High |
| 4 | Third combat room | Higher |
| 5 | Shop, offered next to the boss exit | Low |
| 6 | Forest boss | Peak |

Elite rooms and the quiet room are optional exits along the way. An elite adds a spike, and the quiet room adds a break.

### Room strength

Each room rolls its strength as a wave budget. All three waves in the room use the same budget, so pressure stays steady.

| Combat room in Forest | Budget per wave | Average |
| --- | --- | --- |
| First | 55 to 65 | 60 |
| Second | 60 to 80 | 70 |
| Third | 70 to 90 | 80 |

- The ranges overlap, so a second room can be harder than a third one. The average still climbs.
- A higher budget buys tougher enemies, not more of them (section 5).
- The player gets no warning about strength. Exits show only the room type.
- These ranges replace the current small budget increase per cleared room, so the two do not stack.

### Tough, but fair

- New players are expected to die in Forest several times. Waking up again fits the death loop in the story.
- Forest uses rushers and shooters from the very first fight.
- Every death should have a clear cause. Attacks are always warned, on screen or at the screen edge.
- Getting from death back into a Forest fight takes under 30 seconds, not counting time spent at camp by choice.

### Healing

| Source | Amount | Where |
| --- | --- | --- |
| Health shards | 10% of maximum health (small) or 25% (large) | Two to four spots per room, at most one shard |
| Shop potion | 40% of maximum health | One per shop visit, for gold |
| Rest spot | 40% of maximum health, if chosen as the bonus | Quiet room |
| After clearing a room | A small amount | Possible meta upgrade later, not part of the base game |

- A room has at most one shard. It is used with the interact key, also during the fight, and heals at once without slowing the player. Walking into it does nothing. They sit away from the center, so grabbing one is a decision.
- Shards stay where they are if the player is at full health.
- Shards are not on the compass. They glow white, because green would disappear into the forest.

### Quiet moments

- **The shop** is always offered before the boss, and sometimes earlier.
- **The quiet room** is a new room type with a rest spot. Forest needs only one map for it.
- **A character** visits the quiet room about half the time, with something to say about the run or the story.
- **Story pieces** are found through secrets. They will be added later.

The quiet room is offered at most once per stage, as one of the exits. It does not count toward the rooms needed to reach the boss, so it is a break and not a shortcut.

At the rest spot, the player picks one:

- Recover 40% health.
- Remove a curse.
- Gain a small bonus for the rest of the run, such as more attack damage.

### Shop room

**Decided (Dec 18, 2026):** the shop room is a small, safe break. Within a second of arriving, the player should know that nothing will attack.

- **Size:** about 25 to 30 meters across. There is no fight, so the 60 meter arena size does not apply.
- **Ground:** mainly flat, with gentle slopes at most. Like boss arenas, it is an exception to the three height levels. Height can stay in the scenery around the edge.
- **Path:** the entrance leads straight to the merchant, and the exits sit just past the merchant, so the player cannot walk by without seeing the shop.
- **Landmark:** the merchant’s camp, with a wagon or tent, lanterns and a campfire. It is visible from the entrance.
- **Light and sound:** warmer and softer than combat rooms, with the merchant’s camp as the brightest spot. A calmer music track plays.
- **Colors:** the merchant gets the cyan floating symbol. Nothing in the room is red.
- **No enemies:** the room counts as cleared on arrival, so the exits open right away. No arena trigger is placed.
- **Healing:** the potion is sold in the shop window, so the room needs nothing extra for it.
- **Exits:** the map has three doorway spots that follow the same exit rules as combat rooms. When the shop comes right before the boss, only the boss exit opens. When the shop appears earlier in the stage, one to three open, like any room.
- **Everything else** follows the rules for building rooms in section 1: the standard doorway size, bending passages, grouped sky and lighting, no World Partition and no gameplay logic in the Level Blueprint.
- Forest’s shop map is named Forest\_Shop.

### Cave system

**Decided (Dec 18, 2026):** Forest has an optional branch of underground cave rooms with harder fights and better rewards. The player always knows when they are choosing it.

**How it is reached**

- Forest\_Cave\_Entrance is a surface combat room in the normal random pool, so it does not appear in every run.
- One of its exits is the cave entrance. It sits lower than the other exits and looks like a cave mouth, so the player can tell it apart before choosing. The other exits lead to normal surface rooms.
- The passage behind the cave exit warns that the caves are harder.

**Inside the caves**

- Cave levels 1 to 3 are random cave rooms that never repeat in a run. All of their exits lead deeper into the caves.
- Cave level 4 is also a fight. Once it is cleared, one exit leads back to the surface Forest and the other leads to the elite cave room.
- The elite cave room leads back to the surface once it is cleared.
- There is no way back to the surface before level 4.
- Cave rooms count toward the rooms needed to reach the boss, so taking the caves does not make a run longer.
- Exits inside the caves show the room type as usual: combat, a treasure chamber, a rest spot or a shop. Sometimes every exit is combat, as in Hades.
- Caves get extra healing: more health shards, or a cave shop room. Which one is still open.

**Look**

The references are the cave dwellings of Għar il-Kbir in Malta and the carved rock dwellings of Cappadocia in Turkey: rooms cut into soft, rounded rock, with niches, doorways and terraces stacked on top of each other.

- Fights happen in large carved chambers that follow section 3: about 60 meters across, three height levels and no narrow passes. Tunnels are used only for the passages between rooms.
- The ceiling over the fighting floor is about 12 to 15 meters high, and never lower than 6 meters anywhere over it.
- Raised areas are rock-cut terraces and balconies, joined by ramps at least 4 meters wide. There are no stairs or ladders that need jumping.
- Each chamber has a collapsed opening in the roof above its center, like Għar il-Kbir. A shaft of sunlight makes the arena the brightest area, while the carved dwellings around the edge stay darker and can hold secrets.
- Each cave room has its own landmark, like every Forest room.

**Number of maps**

Rooms never repeat in a run, and one visit uses four cave rooms plus the elite. The first build is three cave rooms, a level 4 room and the elite room, to prove the loop works. Five or six cave rooms are the target after that, so the caves can still surprise the player.

**Still open:** what the better rewards are, how much harder cave fights are, and whether extra healing comes from shards or a cave shop.

### What needs to be built

- Health shards: built (Dec 22, 2026), but no room has spots for them yet.
- The shop potion.
- The quiet room type, its map and the rest spot choice.
- A random strength roll for each combat room (built, Dec 22, 2026).
- The Forest\_Shop map, and a room director setting that clears the shop room on arrival and opens the right exits.

## 9. Unreal systems to learn

**Decided (Dec 17, 2026):** learn each system only when Forest needs it. Three are needed for Forest\_Room1, one comes right after, and two wait until the rooms are fun. Landscape moved up on Dec 17, 2026, because rolling ground cannot be built well from simple shapes.

### Now: for Forest\_Room1

| System | What it is | Learn just this | Official guide |
| --- | --- | --- | --- |
| Blockout | A rough, playable room made from simple shapes | Build a 40 m clearing, an entrance, three exit spots and a few rocks with the CubeGrid tool | [Level blockout](https://dev.epicgames.com/documentation/unreal-engine/designer-01-project-setup-and-level-blockout-in-unreal-engine), [CubeGrid](https://dev.epicgames.com/documentation/en-us/unreal-engine/cubegrid-tool-in-unreal-engine) |
| Nav mesh | The map of where enemies can walk | Add a Nav Mesh Bounds Volume that covers the arena, then press P to see the walkable area | [Basic navigation](https://dev.epicgames.com/documentation/en-us/unreal-engine/basic-navigation-in-unreal-engine) |
| Landscape | Sculpted ground with real slopes | Make a small Landscape for one room, then shape it with Sculpt, Smooth, Flatten and Ramp. Painting waits for the art pass. | [Landscape quick start](https://dev.epicgames.com/documentation/unreal-engine/landscape-quick-start-guide-in-unreal-engine?lang=en-US) |

### Next: once Forest\_Room1 is fun

| System | What it is | Learn just this | Official guide |
| --- | --- | --- | --- |
| Level streaming | Loading the next room while the player is still playing | What the permanent level does, and how one room loads beside another. The loading code is C++. | [Level streaming overview](https://dev.epicgames.com/documentation/unreal-engine/level-streaming-overview-in-unreal-engine) |

Rooms loaded by streaming must also be added to the list of maps in the project’s packaging settings. Otherwise they work in the editor but are missing from the finished game ([Load Level Instance](https://dev.epicgames.com/documentation/en-us/unreal-engine/BlueprintAPI/LevelStreaming/LoadLevelInstance_byName)).

### Later: making Forest look good

| System | What it is | Learn just this | Official guide |
| --- | --- | --- | --- |
| PCG framework | Scatters trees, bushes and grass by rules | Fill the ring of forest around a clearing while leaving the arena empty | [PCG overview](https://dev.epicgames.com/documentation/unreal-engine/procedural-content-generation-overview-for-unreal-engine) |
| Level instances | A group of objects saved and reused | Save one ruin or rock group and place it in several rooms | [Level instancing](https://dev.epicgames.com/documentation/en-us/unreal-engine/level-instancing-in-unreal-engine) |

### Not needed for this game’s rooms

| System | Why it is skipped |
| --- | --- |
| World Partition | It is for very large maps. Epic notes it can [add performance costs to small levels](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine) that do not need it. |
| Data layers | They organize content inside World Partition maps. |
| HLOD | It simplifies distant scenery in [large open worlds](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition---hierarchical-level-of-detail-in-unreal-engine). A room is only about 40 m across. |

## Forest build plan

This puts the work from every section into one order. Each step is finished before the next one starts.

1. **Clean map:** make Forest\_Room1 a map without World Partition. Commit to Git first.
2. **Blockout:** sculpt the ground as a Landscape, then build the cliffs, raised areas, bridge, entrance, exits, landmark and spawn points from simple shapes.
3. **Arena trigger:** waves start when the player enters the arena.
4. **First enemies:** rusher and shooter, plus the new limits on wave size and enemy roles.
5. **Playtest:** play it with all four classes until the fight is fun. Adjust the sizes and numbers in this document.
6. **Streaming test:** block out a second room, then walk between the two with enemies navigating correctly.
7. **Finding your way:** compass, exit symbols and the screen-edge attack arrow.
8. **Basic rewards:** chest and health shard spots in every combat room (the chests and shards are built), and the shop potion.
9. **The rest of Forest:** the other three combat rooms, with the tank, bomber and champions.
10. **Extras:** exploding plants, the quiet room, secrets and pacts.
11. **Art pass:** foliage, ground painting, lighting and enemy highlights across all Forest rooms.

The enemy highlight can move earlier if enemies are hard to see in step 5.

### Still open

- [ ] Whether the Blood chest gives a random accessory or a choice of three, and how the player gets a pact
- [ ] Whether a cleared room earns enough gold for a Basic chest at current prices
- [ ] Whether streaming works with enemy navigation, or the portal fallback is needed
- [ ] Final name for champions
- [ ] Cave system: what the better rewards are, how much harder cave fights are, and shards or a cave shop for healing

## Room drafts by Claude Code

Every map with Claude in its name is a blockout made by Claude Code. Each map also has a description file in the project at `Docs/Levels/<map name>.md`. Seven of them have a review page, and every map has an editor picture under Reference pictures. Updated Dec 20, 2026.

| Map | What it is | Review page |
| --- | --- | --- |
| `Forest_RoomClaudeTest` | Test 1: 40 m blockout. Playtested: too small and enclosed | None yet (picture below) |
| `Forest_ClaudeTest1` | Test 2: 50 m size test with a sloped bank | None yet (picture below) |
| `Forest_ClaudeTest2` | Test 3: 60 m sculpted Landscape with three height levels. Draft approved | None yet (picture below) |
| `Forest_BeachClaude` | Combat room where the forest turns into a beach | None yet (picture below) |
| `Forest_Shop_Claude` | Shop room with the merchant’s camp | None yet (picture below) |
| `Forest_Boss_Claude` | 70 m boss arena, mainly flat | None yet (picture below) |
| `Forest_CaveEntrance_Claude` | Combat room with one exit into the caves, carved cliff landmark | [Forest cave entrance](https://claude.ai/artifact/9gM8JJRYC7y8FxFGcGUMM3) |
| `Forest_CaveRoom1_Claude` | Cave room 1, the Sunken Village | [Sunken Village](https://claude.ai/artifact/1d2Ueqei9MdgmWKF4BguDM) |
| `Forest_CaveRoom2_Claude` | Cave room 2, the Mirror Cavern | [Mirror Cavern](https://claude.ai/artifact/BSQgEDwn8gcFJ8c7Po6wgg) |
| `Forest_CaveRoom3_Claude` | Cave room 3, the Sunken Shrine | [Sunken Shrine](https://claude.ai/artifact/P1Sutn8Nk7CihcLsDE8TJ4) |
| `Forest_CaveShop_Claude` | Cave shop, the Last Hearth | [The Last Hearth](https://claude.ai/artifact/TwGq7zdfmc2s1FcqduEN7V) |
| `Forest_CaveElite_Claude` | Elite cave room, the Empty Cistern | None yet (picture below) |
| `Forest_Mill_Claude` | Combat room on a rocky plain under shallow water, with a ruined mill to fight in and three exits | [Ruined Mill](https://claude.ai/artifact/VGyrjfhi3oTh6T75kJbxjr) |
| `Forest_Lake_Claude` | Rocks and trees combat room, about 70 m: a grassy hillside above a lake with snowy mountains as a backdrop, two forest exits | [Mountain Lake](https://claude.ai/artifact/WSJ3sZoibjiCFvpLQENDMp) |
| `Forest_Start_Claude` | Start room, the Fallen Warden: stone ring on a knoll at dawn, a fallen stone giant and his planted sword, one carved gate. No enemies | [The Fallen Warden](https://claude.ai/artifact/PobTpBidpEGgLRFoRPiYeB) |
| `Forest_Elite_Claude` | Elite room, the Spore Hollow: round 60 m clearing in a mushroom forest, murky bog bowl, two root mounds, the Mother Cap (a 30 m giant mushroom) as landmark, three exits. Replaces Forest\_EliteRoom1 once approved | None (no preview, picture below) |
| `Forest_Marsh_Claude` | Combat room (rocks and trees), the Drowned Grove: 62 m marsh hollow with a shallow walkable mere, nine drowned silver trunks and four boulders as cover, a granite and a peat knoll, an ancient weeping willow on a lake island as landmark, three exits. Mostly low vegetation: reeds, sedge, lily pads, lilac | None (no preview, picture below) |

None of these maps has a row in DT\_RoomsCPP yet, so a run never picks them, and pressing Play in them spawns no waves.

### Reference pictures

Editor screenshots from Dec 19 and 20, 2026. The left half is the view from the entrance; the right half is a second view of the same room.

#### Test 1: `Forest_RoomClaudeTest`

*Image: Test 1: flat 40 m blockout with a stump, three rocks and two exits side by side*

#### Test 2: `Forest_ClaudeTest1`

*Image: Test 2: 50 m arena with a sloped bank and tree trunks around it*

#### Test 3: `Forest_ClaudeTest2`

*Image: Test 3: 60 m sculpted arena with raised outcrops, a stream, a bridge and a waterfall*

#### Beach: `Forest_BeachClaude`

*Image: Beach room: forest ground with a shipwreck and the sea on the right*

#### The Wreck Cove: `Forest_BeachClaude`, rebuilt Dec 21, 2026 (replaces the picture above)

*Image: The Wreck Cove from the entrance: a path through grass toward the shore exit, a sandstone bluff with windswept pines on the right, and a broken ship with a torn sail in the turquoise surf*

#### Forest shop: `Forest_Shop_Claude`

*Image: Forest shop: covered wagon, lanterns and campfire among trees*

#### Boss arena: `Forest_Boss_Claude`

*Image: Boss arena: wide flat clearing with a giant broken trunk behind the exit*

#### Forest cave entrance: `Forest_CaveEntrance_Claude`

*Image: Forest cave entrance: tall carved cliff with windows and a lit cave mouth*

#### Cave room 1, Sunken Village: `Forest_CaveRoom1_Claude`

*Image: Sunken Village: carved homes, a fig tree and an open roof*

#### Cave room 2, Mirror Cavern: `Forest_CaveRoom2_Claude`

*Image: Mirror Cavern: blue cave with a huge daylight opening and water*

#### Cave room 3, Sunken Shrine: `Forest_CaveRoom3_Claude`

*Image: Sunken Shrine: carved hall with a sacred pool, pillars and the statue of a god*

#### Cave shop, The Last Hearth: `Forest_CaveShop_Claude`

*Image: The Last Hearth: dark hall with violet crystals and a cooking fire by the old woman's home*

#### Elite cave room, Empty Cistern: `Forest_CaveElite_Claude`

*Image: Empty Cistern: drained basin lit from above, with a great root hanging over the last puddle*

#### Ruined Mill: `Forest_Mill_Claude`

*Image: Ruined Mill: rocky plain under shallow water, with a roofless brick mill and its arch exit*

#### Mountain Lake: `Forest_Lake_Claude`

*Image: Mountain Lake: grassy hillside with pines and boulders above a blue lake, a snowy peak, and a path down to a small beach*

#### The Fallen Warden: `Forest_Start_Claude`

*Image: The Fallen Warden: view from the standing stones at dawn over a glade, with a giant sword planted on the left, a fallen stone giant on the right and a carved stone gate ahead*

#### The Spore Hollow: `Forest_Elite_Claude`

*Image: Forest\_Elite\_Claude overview from behind the entrance: mushroom forest, winding dirt paths splitting in two Y-forks, bog on the right, root mounds on the left, the Mother Cap beyond the far-left wall*

#### The Drowned Grove: `Forest_Marsh_Claude`

*Image: Forest\_Marsh\_Claude overview from behind the entrance: drowned silver trunks around a shallow mere, forked dirt paths, granite knoll on the left, peat knoll on the right, the weeping willow on its island beyond the far wall*

## Future ideas

Ideas here are not scheduled. They are recorded so that current work does not block them.

### Random events

A room that looks like a normal combat room sometimes turns into an event, like a Blood Moon, Solar Eclipse or Goblin Army in Terraria.

**How it fits section 1:** the game rolls for an event when the player picks an exit. The passage then builds it up with changing light and music before the next room opens.

| Type | What changes | Cost to build |
| --- | --- | --- |
| Changed room (start here) | A normal room loads with different sky, enemies, music and rewards | Low: one event can work in every combat room |
| Special event room | A map made only for that event | High: a full extra room each, so kept for one or two rare events |

Fairness rules:

- Only combat exits can turn into events. A shop is always a shop.
- Events are harder than a normal room and always reward better.
- The passage always warns the player before the fight.
- Events stay rare. A starting chance of 10% per combat room gives about one event per run, based on 12 combat rooms.

**What keeps this possible:** shared sky and lighting per stage, and waves that start at the arena. The main new piece would be an event table listing each event’s enemies, lighting, music and rewards.

## Decision log

Newest decisions come first. A replaced decision stays in the table and says what replaced it.

| Date | Decision |
| --- | --- |
| Dec 23, 2026 | In elite and boss rooms, the enemy’s large health bar replaces the compass until the elite or boss is defeated |
| Dec 22, 2026 | The Blood chest costs part of max health for Rare or better. It never kills: with too little health it leaves the player at 1 and gives Unique or better |
| Dec 22, 2026 | The Cursed chest is dropped. Its idea becomes a pact: a handicap for three combats, then a reward |
| Dec 22, 2026 | Every number that may need tuning is editable in a data table |
| Dec 22, 2026 | Combat rooms get one or two chests, never two of the same type, in four possible spots. Rarely a room has none. Shops, bosses and elites never have chests |
| Dec 22, 2026 | A room has at most one health shard, small or large. The player uses it with the interact key, and it heals at once without slowing them |
| Dec 22, 2026 | Secrets can hold special accessories, lore items and crafting materials, are hinted at by the room, and can only be picked up after it is cleared |
| Dec 22, 2026 | A sound plays when a room is cleared |
| Dec 20, 2026 | The Mountain Lake room is about 70 meters across, as an exception. The 60 meter baseline for combat rooms does not change |
| Dec 19, 2026 | A cleared room can offer one to three exits, not always two, and a single exit is used only where the run needs it. Proposed: every room map has three doorway spots, and unused ones stay sealed |
| Dec 18, 2026 | Art direction: 3D stylized with an overall anime and fantasy theme, never pixel art. References give shape, color palette and shading, not their rendering style |
| Dec 18, 2026 | Forest gets an optional cave branch, entered from the Forest\_Cave\_Entrance room: four harder cave rooms that count toward the boss, then a choice between the surface and an elite cave room. Caves look like the carved dwellings of Għar il-Kbir and Cappadocia, with large chambers lit from a roof opening |
| Dec 18, 2026 | The shop room is a small (about 25 to 30 meters), mainly flat safe room with no enemies, and is an exception to the three height levels. Its map has two exits, and only the boss exit opens when it comes right before the boss |
| Dec 18, 2026 | The two exits must feel like different directions: usually on different sides; on the same side only when far apart or at clearly different heights (one down toward a cave, one up toward the surface). Passages bend so rooms still line up without rotating |
| Dec 18, 2026 | Boss arenas are mainly flat and do not need the three height levels; scenery height stays outside the fighting floor |
| Dec 17, 2026 | Four visual references set the Forest look: layered views, rolling ground, rock faces on height steps, and water that follows the height |
| Dec 17, 2026 | Landscape is learned now, for the room’s ground, instead of waiting for the art pass |
| Dec 17, 2026 | Arenas are about 60 meters across, and boss arenas about 70, after the 40 meter test felt small and flat |
| Dec 17, 2026 | Every arena has at least three height levels, with drops of 4 meters at most inside the fight |
| Dec 17, 2026 | Rooms get large scenery such as waterfalls, ravines and rock outcrops. Bridges are at least 6 meters wide and never the only route. |
| Dec 17, 2026 | Unreal systems are learned only when Forest needs them, starting with blockout and nav mesh |
| Dec 17, 2026 | Forest is tough from the start, and new players are expected to die there several times |
| Dec 17, 2026 | Room strength is random within a range, and the average rises toward the boss |
| Dec 17, 2026 | Healing comes from health shards, the shop and the rest spot. Healing after each room may become a meta upgrade. |
| Dec 17, 2026 | A new quiet room offers a rest spot and sometimes a visiting character |
| Dec 17, 2026 | A Blood chest joins the chest types, with its rules left open for now |
| Dec 17, 2026 | Replaced: every combat room has one main chest, for 12 to 15 accessories in a run. Combat rooms now get one or two chests |
| Dec 17, 2026 | Replaced in part: new chests are the Choice chest (pick one of three) and the Cursed chest (great loot for a temporary curse). The Cursed chest is dropped |
| Dec 17, 2026 | Secrets hold story pieces, and about once per run a strange accessory found nowhere else |
| Dec 17, 2026 | Replaced in part: crafting materials stay out of rooms until crafting has a purpose. Secrets can now hold them |
| Dec 17, 2026 | Only Forest is being worked on until it feels right |
| Dec 17, 2026 | There is no map. A compass at the top of the screen points to chests, exits and enemies, but never to secrets. |
| Dec 17, 2026 | A floating symbol above each exit shows the room type |
| Dec 17, 2026 | Red arrows at the screen edge warn about attacks from off screen |
| Dec 16, 2026 | Waves have 6 to 8 enemies with at most 10 alive, for the whole run |
| Dec 16, 2026 | Pressure stays steady: three equal waves, with the next starting at about half left |
| Dec 16, 2026 | New enemies are built in this order: rusher, shooter, tank, bomber, champions |
| Dec 16, 2026 | Champions (tougher normal enemies) appear in normal rooms from Forest onward, while elites keep their own rooms |
| Dec 16, 2026 | Rooms may suit a class slightly, but no class clears more than 25% faster or slower than average |
| Dec 16, 2026 | Every normal fight mixes fast rushers with enemies that shoot back |
| Dec 16, 2026 | Regular melee enemies share a similar speed, so they chase in a pack |
| Dec 16, 2026 | Every room is playtested with all four base classes |
| Dec 16, 2026 | Arenas are 55% wide clearings, 30% rocks and trees, and 15% ledges, with no narrow passes |
| Dec 16, 2026 | Replaced: normal arenas are about 35 to 40 meters across. They are now about 60 meters, and boss arenas about 70 |
| Dec 16, 2026 | Hazards are only set off by the player and hurt enemies only, starting with exploding plants |
| Dec 16, 2026 | Forest\_Room1 is a wide clearing |
| Dec 16, 2026 | Priority order is combat, secrets and risk, variety, beauty, then storytelling |
| Dec 16, 2026 | Each combat room has three or four secret spots, with zero to two active per run |
| Dec 16, 2026 | The best rewards cost gold or a curse, and the price is always shown first |
| Dec 16, 2026 | Replaced in part: arenas use ramps and low ledges. Every arena now has three height levels, still with no required jumping and no deadly falls |
| Dec 16, 2026 | Scenery stays thick, and enemies are highlighted so they stand out |
| Dec 16, 2026 | Levels are connected handcrafted rooms, not one large map |
| Dec 16, 2026 | Rooms are joined by walk-through passages with streaming. Portals remain for leaving camp and changing stage. |
| Dec 16, 2026 | Waves start when the player enters the arena |
| Dec 16, 2026 | A winning run takes 30 to 45 minutes, and a combat room takes 1.5 to 2 minutes |
| Dec 16, 2026 | The target is five combat rooms per stage, starting with Forest |
| Dec 16, 2026 | World 1 runs Forest → Pantheon → Astoria → Jungle |
| Dec 16, 2026 | The first arena draft is built in Forest\_Room1 |
| Nov 2026 | Replaced: waves begin as soon as the room loads. They now start at the arena. |
| Nov 2026 | Replaced in part: a cleared room offers two portals. It now offers two passage exits. |
| Nov 2026 | A shop is guaranteed before the boss |
| Nov 2026 | Each elite and each boss gets its own handcrafted map |
| Nov 2026 | Combat rooms use generated, overlapping waves by default |
| Nov 2026 | Combat rooms never repeat within a run |
