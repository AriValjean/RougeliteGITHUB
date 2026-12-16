# Pathfinder: Other Earth (working title)

Solo-developed, fast-paced third-person action roguelite in **Unreal Engine 5.8**. C++/Blueprint hybrid:
gameplay logic and data types in C++ (module `PathfinderOtherEarth`, export macro `PATHFINDEROTHEREARTH_API`),
Blueprints/UMG for content, visuals and UI. The project folder is named `RougeLiteProject`; it is the real project
(under Git), not a backup, despite the parent folder name `testbackupfolder`.

References: Risk of Rain 2 (primary: semi-open levels, chests, items), Returnal, Morbid Metal (combat feel), Hades
(camp hub, NPC dialogue, meta-progression). Art target: stylized / cel-shaded like DragonSword: Awakening and
Genshin. All art assets must be 2D or 3D stylized, never pixel art.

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
  room clears when its enemies die), `ARoomPortal`, settings in Project Settings.
- `Waves/`: `UWaveDirectorComponent` (on the room director; credit-based overlapping waves from
  DT_EnemyCardsCPP / DT_SquadsCPP), `ASpawnPoint`.
- `Enemies/`, `EnemyAI/` (StateTree + C++ tasks), `Stats/`, `Accessory/`, `Loot/`, `Inventory/`, `Crafting/`,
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
  rooms (2 portals after each: combat or shop/elite), boss after a minimum number of cleared rooms. Rooms never
  repeat in a run. Death → camp (materials and weapons kept, gold/accessories/level reset).
- Levels: `Content/Levels/Camp`, `Content/Levels/Menu`, `Content/Levels/Stages/<Stage>/...`
  (e.g. `Astoria_3/Astoria_Start` holds the subclass NPC).

## Building room levels in the editor (Unreal MCP)

- Each room level needs exactly one **BP_RoomDirector** (`Content/Systems/RoomFlowSystem`). Its Wave Director
  component runs generated waves when the room's DT_RoomsCPP row uses Generated Waves.
- Place several **BP_SpawnPoint** actors around the arena (same folder); their Spawn Point Type must match the
  enemy cards. Spawns snap to the navmesh, so the room needs a **NavMeshBoundsVolume** covering the floor.
- Portals: **BP_BasePortal** (child of C++ `ARoomPortal`), placed where the player exits. Player start: a PlayerStart.
- Enemies must be child Blueprints of BP_EnemyBase (AI = AIC_EnemyBase + ST_EnemyMelee StateTree).
- A new room also needs a row in `DT_RoomsCPP` pointing at its level, or the run will never pick it.

## Debug console commands

`Run.StartAtStage <N>`, `Run.ReturnToCamp`, `Subclass.Reset`, `Meta.ResetSave`, `Meta.GiveMemoria`,
`Meta.GiveCurrency`, `Meta.GiveMaterial`, `Pathfinder.DebugDamage 1`, `Difficulty.Print`.
Useful log categories: LogWeaponManager, LogWeaponBase, LogEnemyTasks, LogEnemy, LogRoomFlow.
