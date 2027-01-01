# Pathfinder: Other Earth (working title)

Solo-developed, fast-paced third-person action roguelite in **Unreal Engine 5.8**. C++/Blueprint hybrid:
gameplay logic and data types in C++ (module `PathfinderOtherEarth`, export macro `PATHFINDEROTHEREARTH_API`),
Blueprints/UMG for content, visuals and UI. The project folder is named `RougeLiteProject`; it is the real project
(under Git), not a backup, despite the parent folder name `testbackupfolder`.

References: Returnal and Hades (level structure: connected handcrafted rooms, choosing the next exit), Risk of Rain 2
(chests, items, camera; NOT level structure), Morbid Metal (combat feel), Hades (camp hub, NPC dialogue,
meta-progression). Art direction: 3D stylized with an overall anime and cosmic fantasy theme (references
DragonSword: Awakening and Genshin Impact), highly saturated color. Characters: toon shading (`TP_Char_Soft`; setting its values through MCP does
not refresh the GPU copy, run `r.Substrate.ToonProfile.ForceUpdate 1`, look, then set it back to 0) and thin outlines. No outlines on foliage or scenery.
Every look setting (toon, outlines, materials, textures, level lighting) is explained in the Claude Doc "Aesthetic guide": https://claude.ai/artifact/JhQ5jgu7CDSidg7x2EwHBL. Update it when one changes.
Outlines (built 2026-12-30, seen working in Play on the player and an enemy dummy; real enemies, weapons and chests in a combat room not checked yet): `Core/OutlineSubsystem.h` turns the effect on in every level and marks objects; colors and widths in `MI_PP_Outline_Thin` (enemies use the same dark line as the player; chests and health shards gold),
Project Settings → Game → Outlines. The player is marked in `BP_PlayerCharacter`. New outlined objects call `UOutlineSubsystem::MarkActor` in Begin Play.
Every stage starts in day, turns to night at its 4th room, boss always at night (user, 2026-12-30). Code: `Source/.../Look`: `ULookPreset` (one asset per mood),
`ALookDirector` (one per level), stage looks in `DT_StagesCPP`; `Rooms.ForceTime 1|2` for testing. Built and proven 2026-12-30 in a temporary copy of the art test map. Forest is linked: `DA_Look_Forest_Day/Night/Cave` and `MPC_Look` in `/Game/Materials/Looks`, one set of materials with day and `_Night` colors in `/Game/Materials/Environment/Forest` (`MI_Forest_*`). No level has a Look Director yet (user: no level edits for now), so runs look the same as before. Stage 4 is called Eden for now (user; not final), its table row and maps still say Jungle. All art assets must be 3D stylized (2D stylized for icons/UI), never pixel
art. A reference image gives shape, color palette and shading, not its rendering style (realistic photos and
pixel art still become 3D stylized assets). See "Art direction" in Docs/LevelDesignDecisions.md.

## Plan first, then wait for a yes (user rule, 2026-12-24)

**Before you implement anything, explain your plan first:** what you're going to do, how, and why that way. Short and in plain words.
Then wait for the user's yes.

**Never create, edit, rename or delete C++ code or config files (.h, .cpp, .cs, .ini, .uproject) without the user's approval.**

The plan must include:
1. What will change in the game, in plain words.
2. How it will work, and any better or simpler option.
3. Every file you would create or edit, and what changes in each one.
4. Anything that could break, and what the user has to do in Unreal.

Then ask "Can I make these changes?"

- Only the user's own chat message saying yes counts. Describing a feature, a design decision or a list of wanted changes is NOT approval.
- A yes covers only what was in the plan. If the plan has to change, stop, say so and ask again.
- Reading files to check something is fine without asking.
- This applies even if the change is small or you are sure it's right.

## How the user works (follow this)

- Explain the root cause before the fix. Recommend the industry-standard approach, even if it's harder, and
  flag a better approach when you see one. Use official Unreal docs / best practices where possible.
- Walkthroughs: short numbered steps, about **two steps at a time**, then wait. Format: bold step title,
  italic location line (e.g. *BP_WeaponBase → Event Graph*), numbered sub-steps, and a `Comment:` line with
  Blueprint comment-box text right after the steps it covers. Light formatting, no big header walls.
- **Never wait silently (user rule, 2026-12-25):** if you are waiting on the user for more than 5 minutes (an answer, closing Unreal, stopping
  Play In Editor), send them a message saying exactly what you need. They may not know you are waiting.
- Use the exact names the UE 5.8 editor shows (menus, panels, dropdowns). Say which panel and where on
  screen. If unsure how 5.8 looks, ask for a screenshot instead of guessing.
- Don't assume what a Blueprint graph contains: ask for a screenshot before replacing its logic.
- C++: the user builds **Development Editor in JetBrains Rider with Unreal closed**. Deliver complete files,
  never "paste this snippet". Never rewrite a file you haven't read in full.
- Data tables: prefer copy-paste row text, or full-table Paste Sheet files (tab-separated, header `Name` +
  column display names). Paste Sheet replaces the whole table, so get a fresh Copy Sheet first.
- Every number shown in UI is a whole number unless told otherwise (gameplay math stays precise).
- Commit to Git before large editor changes (level building through MCP, mass renames).

## Keeping the notes in sync (do this before you finish)

The user works on this project from Claude Code, the Claude desktop app and Unreal MCP. This file and `Docs/` are the shared
record, so any session must be able to pick up from them.

- **Start of a session:** check `git status` and the last few commits. If they don't match these notes, trust the
  project and fix the notes.
- **Before the last reply of any session that changed something:** update the notes without being asked. Record what was
  built or changed, decisions and why, what is unfinished or untested, and new user rules. Skip it for questions only.
- **Where it goes:** this file for short facts every session needs; `Docs/LevelDesignSummary.md` for level, enemy, wave,
  chest and room status; `Docs/Levels/<MapName>.md` for one room; a new file in `Docs/` for anything long, with a one-line
  pointer here. Correct the old line instead of adding a second one. Keep this file near 200 lines.
- **Online docs too (user rule, 2026-12-29):** when a feature is added, changed or removed, search every online doc for it (Claude Docs, Sheets and the
  Google Docs) and fix each mention in the same session, not only the files here. Start with the Google Doc "Roguelite Game Design Document"
  (https://docs.google.com/document/d/1CtkhzdSmFtVl2vwVULcDuN6dL3ipT4Xefa7Ha50xV9s/edit), Run rules and the To-Do list. Why: leveling was removed
  on 2026-12-26 but stayed in seven docs. No access to the online docs in this session? Tell the user which docs still need the change.
- **Commits:** when the user asks for a commit, write a message that says what changed, naming the Blueprints and
  maps. Binary assets can't be read from Git, so the message is the only record.
- **One session at a time per asset:** if a `.uasset` or `.umap` you need has uncommitted changes you didn't make, ask first.
- A daily scheduled task compares these notes with Git and logs its result in `Docs/SyncLog.md`.

## Deleting anything from the game (read first)

**C++ code (anything in Rider) is never deleted without following `Docs/CodeRemoval.md`** (renaming C++ too). User rule, corrected
2026-12-25: this is for C++ ONLY. **Things held in Unreal (Blueprints, tables, art, effects, maps) need no double yes and no 24 hours:**
one yes from the user is enough. Before deleting one, check what uses it and that it's committed in Git.
C++: two yeses in chat, at least 24 hours apart, tracked in the Claude Doc "Deletion list" (https://claude.ai/artifact/25gx8efiwQYaH7zo7MYZQs):
the user asks to add it to "Delete candidates" (= first yes) → 24 hours → the user confirms the removal (= second yes) → "Approved for deletion" → plan → delete.
Rider can't see Blueprints, maps, montages or tables, so a clean build proves nothing. Check with
`python SourceArt/Scripts/CodeCleanup/code_users.py check <names>` before, and `... broken` after (must be 0).

## Code layout (Source/PathfinderOtherEarth)

- `Items/`: `AWeaponBase` (attacks, combo windows, attack speed = montage play rate, sockets, dual wield,
  unarmed fists, Area Burst, melee magnetism, auto-holster), `UWeaponManagerComponent` (owned weapons,
  class, equip, subclass weapon lent for the run), `AWeaponProjectile` (weapon projectiles incl. Pull Target),
  `PathfinderTypes.h` (ECharacterClass, ESubclass, EWeaponHand, EAttackDelivery, FAttackSlot, FWeaponData,
  FClassDefinition, skill types), `UHoverWeaponsComponent` (weapons floating behind the character, thrown one by one: the Warrior's blades), anim notifies (Hit Window, Combo Window, Weapon Trail,
  Holster Weapon (can glide to the holster), Fold Weapon, Weapon Burst, Release Shot, Weapon Projectile = a melee slot's spell leaves, Weapon Size = the melee weapon grows for part of an attack, Show Mesh = a model shown only during an animation).
- `Skills/`: custom skill system (NOT GAS). `USkillComponent` (kit from DT_ClassKitsCPP + DT_SkillsCPP,
  cooldowns, subclass choice, stealth, weapon empowerment, state tags), `USkillBase` + one `USkill_*` per
  skill, `SubclassTypes.h` (DT_SubclassesCPP row: parent class, stat modifiers, Weapon Row).
- `Combat/`: Health, Status Effects (slow, stun, root, stagger, taunt, armor break, weaken, knockback/pull
  immunities), Knockdown, Hit Reaction (poise), Hit Feedback (hitstop, flash), camera shake, Input Buffer, damage debug.
- `RoomFlow/`: `URoomFlowSubsystem` (World → Stage → Room, seeded run), `RoomPathPlanner` (which rooms may follow which; plain
  C++, tested with thousands of simulated runs), `ARoomDirector` (one per room level;
  room clears when its enemies die), `AArenaTrigger` (waves wait until the player enters the arena), `ARoomPortal`,
  settings in Project Settings.
- `Waves/`: `UWaveDirectorComponent` (on the room director; credit-based overlapping waves from
  DT_EnemyCardsCPP / DT_SquadsCPP), `WavePlanner` (what one wave is made of; plain C++), `ASpawnPoint`.
- `EnemyAI/`: StateTree + C++ tasks, melee / projectile / ground mark attacks (`AEnemyProjectile`,
  `AEnemyGroundStrike`), `UEnemyShieldComponent` (tank), `UEnemyAttackLimitSubsystem` (turns to attack). Attack limits
  and champion strength: Project Settings → Game → Enemy Combat. Bosses: `UBossFightComponent` (patterns, openings, phases, pressure meter; replaces the
  Attacks list), `ABossStrike` (ground shapes and hits), `BossPatternPicker` (rules, plain C++); `ABossGate` in `RoomFlow/` locks the player in.
- `Classes/`: class names on screen (`UPathfinderClassNameLibrary`) and starseed origins (`UOriginSubsystem`).
- `Story/`: NPC dialogue, lore items and run history (see "Dialogue and lore").
- `Guidance/`: compass, exit symbols, hit arrow (see `Docs/Guidance.md`).
- `Tests/`: `Pathfinder.*` = rule tests, run in the editor. `PathfinderStory.*`, `PathfinderRewards.*`,
  `PathfinderRooms.*`, `PathfinderRun.*` and `PathfinderGuidance.*` play the real game, game mode only (they write to the save file: back it up).
- `Enemies/`, `Stats/`, `Accessory/`, `Loot/`, `Inventory/`, `Crafting/`,
  `Currency/`, `Meta/` (save, Memoria meta-progression), `Difficulty/`, `Shop/`, `UI/` (CommonUI layers),
  `Core/` (run subsystem, game mode, debug console commands), `Balance/`.

## Key rules of the codebase

- Data-driven: data table **row names are IDs** (renames don't propagate; saves keep old names). New tables
  use C++ row structs (`*CPP` tables), not Blueprint structs.
- **Where combat numbers live (user decision, 2026-12-25):** crit rate and crit damage come ONLY from the class (`DT_ClassStatsCPP`), subclass (Stat
  Modifiers in `DT_SubclassesCPP`), accessories and upgrades; Crit Rate and Crit damage modifier in `DT_WeaponDataCPP` stay 0. The weapon row holds what one attack
  does: Damage and Attack Speed. Damage = weapon Damage x Attack Damage stat x 0.9 to 1.1, x Crit Damage on a crit. `DT_WeaponBalanceCPP` was
  deleted (it silently overwrote the weapon table); the C++ in `Balance/` and its Project Settings line still exist, and with no table the game uses `DT_WeaponDataCPP`.
- **Numbers (user, 2026-12-28): don't raise damage, speed or other values outside a balancing session.** Odd values are often for testing (the Warrior's 400 is, to kill enemies faster).
- **Weapon damage target (user, 2026-12-25):** every weapon kills a basic enemy (250 to 300 health, stage 1, first room) in 3 to 4 attacks: light hits 80, heavy ones
  105 to 130; weapons differ by speed, area and crit. All 12 rows were set that way on 2026-12-25, NOT playtested. Outside the target in the table of 2026-12-29: Warrior greatsword 400 (testing) and flying blades 55, Crossbowman's chakrams 55 (can hit twice), Wizard's crescents 60, Daredevil's pistols 40 (3 per second). All values: Google Doc "Classes and Subclass Info". Ranged Attack Speed must never be 0: it then fires every frame.
  Still open: skill damage (many 20 to 60) is now low next to weapons. The Assassin's melee (2026-12-27): 4 attacks, base 80, slashes 1 to 3 hit twice for 0.4 each, the dash finisher once for 1.0; approved in play. The Dark Knight's melee (2026-12-27): 4 attacks, base 120, hits 1.0 / 1.0 / 0.5 + 0.5 / 0.5 + 1.0; approved in play.
- Every weapon hit goes through **Apply Weapon Hit** (or AWeaponProjectile), so damage, crit, impact FX,
  poise and on-hit effects run in one place. Abilities never crit unless the player has `Skill.CanCrit`.
- **Aiming (2026-12-26, works in play; the chest fallback for skills and Ricochet's cover check are built, not confirmed in play yet):** weapons and skills aim through `AWeaponBase::FindCrosshairAimPoint` (starts level with the
  character, stops on living enemies and scenery); shots are checked with `AWeaponBase::TraceShot` (same rules as projectiles, finds enemy shields). Don't
  trace from the camera with Visibility: enemies ignore it. Cover stops guns too (user decision). `Is Ranged Shot Blocked` turns the crosshair red
  (`Blocked Texture` in `W_Crosshair` = `crosshair-063`, the default one, size 48; user's pick). It checks from the chest, as thick as the projectile's Hit Radius; if the muzzle is behind cover but
  the chest isn't, the shot starts at the chest (`AWeaponBase::GetClearShotStart`; weapons and Volley, Breaching Bolt, Marksman's Shot, Marked Dagger, Open Season). Melee also sweeps the space the blade crossed since the last frame. Ricochet's first shot stops at cover the same way.
- **Turning and shots (2026-12-27, seen working on the Monk; other classes not confirmed in play):** `Combat/AimStanceComponent` (BPC_AimStance on the player) faces the camera while shooting and spins the body fast
  when a shot starts 45 degrees or more off. `Core/PlayerAnimInstance` (parent of ABP_PlayerCharacter) keeps the feet planted, then steps them. Turn clips per class: `Turn Clips` in each layers Blueprint
  (`Core/ClassLayersAnimInstance`); they must match that class's idle stance and be on a skeleton SK_Mannequin lists as compatible (Archer and Mage packs are, Gun_and_Sword isn't). `Fire` only plays the montage;
  `Release Shot` makes the shot, at the montage's Release Shot notify or right away without one, and never before the body faces the aim.
- **Class animation names (user rule, 2026-12-29):** `AM_<Class>_Melee_##`, `AM_<Class>_Ranged_##`, `AM_<Class>_Holster` (`_Holster_Melee` / `_Holster_Ranged` when split); clip and FBX the same with `AS_`. What each number is: `Docs/ClassNames.md`, "Animation names".
- **Hit bars:** `AnimNS_HitDetection` (C++ parent `Items/AnimNotifyState_HitWindow`): one bar = one hit with its own Damage Multiplier, by a weapon hand or a foot. Bars never overlap.
- **Animations from code:** poses in `SourceArt/Scripts/Animations` (`palm_anim.py` with `poses=monk_palms`, `daredevil_pistols`, `daredevil_holsters`, `assassin_holster` or `darkknight_holster` (its hand pose is worked out from the holster socket: move the socket and the pose needs new numbers) or `darkknight_chain` (with `legs=1`: a full-body stance); melee combos with `combo_anim.py`, `combo=darkknight_scythe`, `wizard_staff` (`flat` = plants a foot that dangles in the pack; her staff shots are `poses=wizard_cast`) or `paladin_warhammer` (both hands kept on the handle, slam laid flat on the floor; `UE4 = True` for the Great Sword pack, which is on the older skeleton): keeps a pack combo's upper body and builds new footwork, because pack feet often slide; `assassin_daggers.py` is the older version made only for her), then `anim_setup.py` inside Unreal (FBX to clip, montage, notifies; lists in the .json files).
- **Chain pull (Dark Knight, 2026-12-27, approved in play):** `WeaponProjectile` with Pull Target stays hooked in the enemy, plays Catch Montage (the yank), waits Pull Delay, then drags it in; the next shot waits (`AWeaponBase::DelayNextShot`).
  Target Radius = hit size for enemies only, walls keep Hit Radius. Chain FX = `NS_Astral_Chain`, from hand to blade, user parameters BeamStart, BeamEnd, Color (wind-up: `NS_Astral_ChainWindup` on the throw montage; how it's made: Docs/ClassNames.md). It stays a projectile, and elites / bosses are staggered, never pulled (user decisions).
- **Strike weapons (Paladin's Radiant Strike) need a target (user, 2026-12-28; built and in the build, the user played it but gave no verdict yet):** no red dot = left click does nothing, not even draw, aim or stop a sprint. `AWeaponBase::HasRangedTarget`,
  asked first by `InputBufferComponent`. Range 12 m (Trace Range 1200), like the Dark Knight's chain, so both play up close. Effects and sounds: Docs/ClassNames.md.
- **Attack sounds:** `BP_WeaponBase` > `WeaponFireSound` plays the ranged slot's Attack Sound on the gun mesh (volume 0.05), or on the character when the weapon has no gun mesh (volume 0.5). Too loud: change Volume in the sound asset itself.
- **Weapon effects** live in `Content/VFX/Weapons/<class>`, `Shared` or `Old_Versions` (sorted 2026-12-28). Move them only inside Unreal, then update `SourceArt/Textures/VFX/fx_paths.py` and `notifies.json`.
- **Full Body Stance:** an UpperBody montage with this metadata (`"legs": true` in notifies.json) also drives the legs while the player stands still (`Standing Legs` in `Core/PlayerAnimInstance`, blended in ABP_PlayerCharacter). Moving, the legs keep running.
- Soft references must be loaded before use (Set Attack Slots preloads weapon assets on equip).
- Blueprint child overrides must call Parent unless replacing on purpose.
- Socket names in DT_WeaponDataCPP are plain text: renaming a skeleton socket does not update the table.
  The Output Log warns "socket '...' doesn't exist".
- Imported weapon meshes are often 100x too big: fix with Static Mesh → LOD0 → Build Settings → Build Scale +
  Apply Changes, then re-place mesh sockets (HiltSocket + BladeTipSocket for melee, Muzzle for ranged).
- Moving Fab/itch animation packs in File Explorer breaks them (assets expect `/Game/<PackName>/...`).
  Move content only inside the Content Browser. The packs (Archer, Dual_Sword, Fighter_Animations, Great_Sword, Gun_and_Sword, Mage, Scythe, Spear) are in `Content/Animation_Packs`.

## Game structure

- Classes: Rogue (Daredevil, Assassin), Ranger (Crossbowman, Deadeye), Wizard (Battle Mage, Monk),
  Warrior (Paladin, Dark Knight). M1 = ranged slot (left click, full auto), M2 = melee slot (right click),
  Shift = Dash, Q = Basic, E = Secondary (a second Basic: Q and E are both basic skills), R = Ultimate. **Every class has 4 skills** (Dash, Basic, Secondary, Ultimate). All 12 Secondary (E) slots are assigned in DT_ClassKitsCPP. Subclass is picked from the mentor NPC at the start of stage 3 and
  lasts one run: replaces Basic + Secondary + Ultimate (every class and subclass has its own E, 12 in all), tweaks the dash, swaps the weapon. Each class and subclass now has a passive. The subclass passive replaces the base passive. Legacy subclass stat modifiers are no longer applied.
- **Secondary skills, 2026-12-31.** Paladin retains Guardian Leap. Skill_Secondary uses the Secondary_ row name to choose behavior. Rogue has Phantom Sweep, Assassin Soul Tie, Daredevil Dissonance, Wayfarer Stellar Precision, Nataraja Lunar Crescent, Zephyr Equinox, Wizard Gravity Well, Battle Mage Prismatic Rift, Monk Five Strikes (working name), Warrior War Cry and Void Walker Void Rend. Tune DT_SkillsCpp. Values are provisional. Each new E row references its own BP_Skill asset in its class Basic folder. The Blueprint children share Skill_Secondary as their native parent. Fan Stance also has a Blueprint child in Deadeye Basic.
- Zephyr Q uses Basic_FanStance, starts open and changes the fan mesh and Equinox. Basic_Deadeye remains available. Fan Rhythm grants attack speed on opening and movement speed on closing. Monk uses two punches and three kicks, one per cast. Magnitude controls the 8 s reset. Four hits on one target apply ArmorBreak (Weakened). War Cry counts shots and swings. Stellar Precision applies to the next damaging weapon or skill hit. Execution, Reckoning and the Final Verse earring include E. Lens of the Lethal Art has no live row.
- Run Pathfinder.Secondary.Data for assignment checks only. Leave all player testing to the user. Check cooldowns, collisions, per-target hits, changing kits, fan visuals and buff timing in the user playtest.
- **Dash update, 2026-12-31.** All 12 dash rows have a 1 s base cooldown. Warrior, Paladin, DarkKnight (Void Walker), Crossbowman (Nataraja) and Deadeye (Zephyr) reuse the Rogue dash Blueprint with code-driven forward or side movement, 600 cm in 0.2 s. These five rows have Montage set to None by user choice. The old Rogue slide references a missing FreeAnimationLibrary skeleton and logged errors when Rogue was tested. The user chose to leave that skeleton out.
- **Dash effects.** Charge deals 20 and knocks back. Blood Rush costs 5% current HP, hits for 30 and heals 3% max HP per enemy damaged. Aegis Step adds 5% max HP to the shared barrier with normal decay. Guardian Leap now occupies Secondary_Paladin (E). Eclipse Step grants 10% attack speed per distinct enemy crossed per dash up to 50%, refreshing for 3 s. Air Current grants 25% movement speed for 2 s. Ranger retains backward Evade on escape input and gains code-driven forward assist on a centered enemy. Wizard, Battle Mage and Monk retain Blink (800 cm tap, 1499 cm aimed); tap Blink now follows camera aim and may stop in front of a centered enemy.
- **Dash assist, updated 2027-01-01.** All 12 DT_SkillsCpp dash rows use camera-centered assist (900 cm range, 12-degree cone, 40 cm stop gap, 250 cm minimum edge distance). Backward or side input bypasses the assist. Pass-through and class effects remain. The previous Rogue and Warrior-only 900 / 25 rule was superseded. See SkillBase, Skill_Dash, Skill_Blink and DashAssistTests. The Development Editor build and the non-player-controlled Rules and Table tests passed. Player movement and feel checks remain for the user.
- **Class names on screen come only from Display Name in the two class tables**, never from the enum. Internal names never change.
  Internal-to-display list, weapon looks, weapon models and widgets still to switch: `Docs/ClassNames.md`.
- **Class weapons and attack animations, where it stands (2026-12-29):** every class has its attack animations. Playtested: Monk, Dark Knight, Ranger, Crossbowman, Deadeye, Wizard (spells: bolt on left click, star crescents on right click, playtested 2026-12-28: "good"; the staff combo before it was rejected: the Wizard never hits with the staff, user). Paladin (Radiant Strike) and Daredevil (greatsword hits, put-aways) tested by the user 2026-12-28, no complaints. Battle Mage done and playtested (own casts, book put-away). Warrior flying blades (left click) playtested 2026-12-28 ("it works"). Rogue put-away built 2026-12-28, playtest not confirmed yet. **Remind the user (asked 2026-12-28): when the weapons and animations are finished, do a material / FX pass on ALL weapons, the look is too distracting** (in the clip the auras hide the blades; `NS_Astral_Aura` is shared by all weapons). Assassin knife throw built 2026-12-29 (playtest pending). All class animations renamed 2026-12-29 (saved, not tested in game yet). Next: those two playtests, then the material / FX pass, starting with `NS_Astral_Aura`.
  Warrior melee model: the table has `SM_AstralRunedGreatsword` since 2026-12-29 (was `SM_AstralGreataxe`; Gororan carries the same sword), but its Holster Socket is still `Warrior_Holster_Greataxe` (the sword's own is `Warrior_Holster_RunedGreatsword`). The sword stays (user, 2026-12-29); the holster socket is to be fixed later.
  Crossbowman: chakrams built and playtested 2026-12-28 ("feels good"). Deadeye: war fan built and playtested 2026-12-28 ("look and feels good for now"); closed fan on the thigh tested too; put-away animation playtested ("looks and feels good"). Chakram put-away playtested 2026-12-28. Details and order: Claude Doc "Class animation plan" (https://claude.ai/artifact/Xoj3zzfNbxbPqtPpvLtNDj). Per weapon: preview video, plan, yes, then build.
- Full skill/weapon reference: Google Doc "Classes and Subclass Info" in the user's Drive.
- Rarity: Common, Uncommon, Rare, Unique, Legendary. Currencies: gold (lost on death), Memoria (meta).
- **Run rules (baseline for rooms, encounters, rewards, progression; user rule 2026-12-24):** https://claude.ai/artifact/KUCMgHa3k6V6LPLtEvWCqY.
  Check every new room, enemy, reward or system against it, and update it when a rule changes. Build status: `Docs/RoomPaths.md`.
- **Bosses and elites (rules, moves, numbers, tuning log):** https://claude.ai/artifact/PvL57Az3B7qmr6hE59vx8s. Read it before boss or elite work and
  keep it updated. User rules (2026-12-24): fits the starseed theme, aggressive, cinematic, clear predictable patterns, medium margin for error, a damaging push attack
  against button mashing, ground indicators for ranged or far-reaching attacks. The player is locked in once a boss fight starts. Gororan part 1 (the fight) is built (2026-12-25) and
  passes its automatic tests (`PathfinderBoss.Fight`); playtested twice on 2026-12-25, with fixes in between (Halo fills and pushes, pushes reach full distance, the blade lands with the damage); the user says it feels good, debug text and moving on to the next stage work. The fight's assets: `BP_Boss_Gororan` in `Forest_Boss_Claude`, tables, strike, gate and
  materials in `Content/Systems/BossSystem` (sources `SourceArt/Tables/DT_Boss*.csv`). Placeholder body and effects.
- **Gororan part 2, built 2026-12-25, playtested once by the user** (only note: a longer intro, now 7 instead of 5 s; `PathfinderBoss.Fight` passes): Star Pulse knocks the player down for 2.5 s in total
  (`Combat/KnockdownComponent` on `BP_PlayerCharacter`), avoiding it gives a 2.5 s opening. Intro, phase change, final blow: `EnemyAI/BossCinematicComponent` on `BP_Boss_Gororan`; the sequences in
  `BossSystem/Cinematics` hold cameras and the boss stand-in, filmed around the boss's feet; times are in DT_BossesCPP. Night sky and mandala shader code: `SourceArt/Shaders`. He falls on his back, not on his knees: no kneeling animation yet.
- **Boss sound, effect and music framework (built 2026-12-25; fight, boss and story tests pass; not playtested by the user):** `EnemyAI/BossCueComponent` (component `BossCue` on the boss) plays
  `DT_BossCuesCPP` (row = one sound, effect, shake or montage at a moment; 13 placeholder test rows) and the music columns of DT_BossesCPP (no music chosen). Each move has a montage
  `AM_Gororan_*` (five hold placeholder animations). Volume groups, distance and limits: `/Game/Systems/Audio`. Only sounds that use these groups follow the settings sliders; a default for the
  whole game would be Project Settings → Audio → Default Sound Class = SC_SFX (not done, needs the user's yes). How-to for the user: boss doc, "How to change a boss".
- **Animating a boss in a cinematic:** the three `LS_Gororan_*` hold a stand-in (binding tag `Boss`, never remove it) that the real boss replaces at runtime. Intro and final blow also need
  "... Sequence Moves Body" on the Boss Cinematic component. Tested with a temporary animation in the intro and the phase change, then removed.
- **Placed boss copies keep old values.** After changing a component on `BP_Boss_Gororan`, compare the copy in `Forest_Boss_Claude`. Through MCP, set one property (one axis) per call: each change rebuilds the component.
- **Debug text for every boss and elite (user rule, 2026-12-25):** while playing, the screen must show which attack is being cast and when. Any new boss
  or elite needs it. Written in `EnemyAI/BossDebugText` (console `Boss.DebugText 0/1`, on by default, log LogBossText); works in a playtest (2026-12-25). Automatic for the tiers Elite and Boss.
- **Enemy walk speed** comes from Max Walk Speed on the Character Movement component. For Gororan, neither the stats row nor the Blueprint's `walk Speed`
  changed it, and a placed copy can keep its old value: check that too.
- Run flow: Camp → World 1 stages Forest → Pantheon → Astoria → (stage 4) ; each stage = Start room, rooms with 1 to 3 exits (a fight
  first, then elite, shop or more fights; portals today, walk-through passages planned), a shop whose only exit is the boss, boss.
  Cave rooms ONLY after the cave mouth of the cave entrance room. Rooms never repeat in a run.
  Both ways out of the cave lead to `Forest_CaveExit_Claude` (built 2026-12-25, automatic fight passes, not played by hand; the player starts inside a dark cave, brightness: `Docs/Levels/Forest_CaveExit_Claude.md`).
  Death → camp (materials and weapons kept, gold/accessories reset; there is no leveling or XP).
- Levels: `Content/Levels/Camp`, `Content/Levels/Menu`, `Content/Levels/Stages/<Stage>/...`
  (e.g. `Astoria_3/Astoria_Start` holds the subclass NPC).

## Chests, health shards, room rewards (built 2026-12-22)

Full write-up: https://claude.ai/artifact/3FuLRN8iWkC4X9RF8wE2Km.
Pacts (not built): rules in `Docs/PactMechanic.md` (Claude Doc https://claude.ai/artifact/FWrPCMWjkLXmatKtzYL2Mp).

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
- Miser's Tooth (`Acc_Relic_MisersTooth`): accessory, damage from unspent gold. Chests and the shop don't offer it, so only the console command gives it; where it drops is not decided.
- Room cleared sound: Project Settings → Game → Room Flow → Sounds (no sound chosen yet).
- Accessory table fixed 2026-12-25: a row that adds to Crit Rate, Crit Damage or Cooldown Reduction must use **Flat** (Percent multiplies the base, and base Cooldown Reduction is 0).
  The stats page shows accessory bonuses correctly (checked in a hidden game run); its Accessories column also counts subclass bonuses and temporary buffs. User rule (2026-12-25): percentages may show decimals, health, damage and other plain numbers are rounded (stats page `w_statrow`, checked in game 2026-12-25; damage on `W_WeaponCard`, not checked in game). Kaelith's Charm and Heartwood Totem are out of chests until their effects exist. Two accessory documents (user rule, 2026-12-25): ideas in "Accessories Brainstorm" (https://claude.ai/artifact/96E9RbSypdjUeU3GkD2E9v), everything built in "Established Accessories" (https://claude.ai/artifact/HnpzkKWcu3ubJcNkcop4Xx: effects, numbers, status). When one is built, mark it "built" in the first and add it to the second.
- **Accessories that react to hits, kills and dashes (16, built 2026-12-25, in the table and in chests; automatic tests pass except the Choker step of `PathfinderAccessories.Effects`, a mistake in the test that is fixed in the code and in the build of 2026-12-29, no rerun noted yet; Choker itself was checked in a hidden game; not playtested; numbers are first guesses, no icons yet, placeholder effects):** `Accessory/AccessoryEffects_Damage`, `_Kill`, `_Dash`, `_Hit`; every number is a table column.
  `UHealthComponent::TakeDamage` asks the attacker's accessories before a hit and reports hits and kills afterwards. "+X% damage" bonuses add up; only Glass Pact multiplies. Each hit has a Source (melee, ranged, skill, accessory);
  accessory damage never sets off other accessories' hit effects. Timed stat buffs wait for a dash to end, because Charge restores the walk speed it started with. Tests: `Pathfinder.Accessories.*`, `PathfinderAccessories.Effects` (game mode). `PathfinderRewards`, `PathfinderRun` and `PathfinderStory` need `-RenderOffscreen`: with `-nullrhi` screens never finish fading and they fail.
- `BP_BasicChest` is the old chest, only in old Forest maps. Not built: real chest models.

## Run-end screen (built 2026-12-23)

- Shown when the player is killed (Defeated) or uses the last boss's exit (Victory). Giving up goes straight to camp.
  Every run ends at camp: the only button is Continue. User rules: no records, no rank, no points, no "New Run" button.
- `URunSummarySubsystem` (RoomFlow) counts the run: time without pauses and loading, kills per tier, damage dealt / taken,
  biggest hit, gold and Memoria earned, materials. Accessories are read from the player at the end. The numbers freeze at
  the moment of death. `URoomFlowSubsystem::EndRun` opens the screen, so BP_PlayerCharacter's death logic is unchanged.
- Look: `UPathfinderRunSummaryWidget`, built in C++. Own design: a Widget Blueprint child, picked in Project Settings → Game →
  Room Flow → Run End Screen (also the delay before Continue works).
- To do once real lore items exist: show the ones found in the run in their own section under Materials Found. Players see
  lore items labeled "Artifacts" (user decision, 2026-12-23).

## Message log and accessory card (built 2026-12-23)

- `w_messageLog` (parent `UPathfinderMessageLog`) shows "You obtained <name>" lines (`W_LogLine`) for accessories, materials, lore and
  Memoria. It sets itself up: never call an Initialize on it. The same item again raises the count on its line.
  Never for gold, it has its counter (user rule, 2026-12-24).
- `W_AccessoryAcquired` (parent `UPathfinderAccessoryPopup`) is the card a chest shows. Both chest types call its C++ `SetUp`.
- Run state is in C++: `UPathfinderRunSubsystem` (Save Player / Restore Player) carries accessories and health between rooms; only `URoomFlowSubsystem` resets run data. Restored accessories aren't listed again in the next room.
- After changing Class Defaults of a widget placed in `W_MasterHUD`, check the placed copy too: it can keep its old value
  (Line Class stayed None there and no lines showed, although everything compiled).
- Tested in Play In Editor through console commands. Not tested: lines for materials and Memoria.

## Compass, exit symbols, hit arrow (built 2026-12-23)

Status, rules and what is left: `Docs/Guidance.md`. Numbers: `DT_GuidanceCPP`; pictures and colors: Project Settings → Game → Guidance.
User rules: ONE red arrow, only after a hit from off screen, pointing to where it came from.

## Starseed origins (built 2026-12-24; table active and automatic tests pass 2026-12-25, not playtested)

- Story direction (user decision 2026-12-24): the player is a starseed. Write the story as if there is ONE protagonist; the origin is an
  extra layer. Different character models per origin: decided later, nothing may depend on them.
- One origin per life: picked on waking up at camp, fixed for the whole run, a new one after dying or winning. **Giving up keeps the
  origin** (user rule, like Hades: it undoes the night); closing the game mid-run counts as giving up. Never the same one twice in a
  row. Later the **Astral Origin** upgrade lets the player choose at camp while it is equipped (`Set Origin`; Memoria price,
  capacity cost, rank count and unlock artifact TBD).
- An origin = look and story + one small perk, no downside. Class base stats stay. The perk gently nudges the player to try
  other classes. Class affinities are guidance only; any class can use any origin. Tuning values are open.
- **Perks (user's updated Origin mechanic doc, 2026-12-30; NOT built, the code and table still give the old stat bonuses):**
  Pleiadian (Warrior, Wizard) Second Breath: at 20% health, a decaying shield of 80% max health, cooldown 10 rooms (provisional).
  Sirian (Warrior, Ranger) Iron Resolve: after dashing or gaining a barrier, bonus attack damage for a few seconds.
  Arcturian (Wizard, Rogue) Astral Echo: after the Ultimate, both Basic cooldowns are reduced.
  Lyran (Rogue, Ranger) Phantom Step: a perfect dash makes the next attack deal bonus damage.
  Andromedan (Ranger, Wizard) Astral Ingenuity: two different skills on one enemy in a window = more damage against it.
  Orion (Rogue, Warrior) Astral Focus: after some non-crit hits in a row, the next hit crits.
- Data: `DT_OriginsCPP` (row struct OriginRow; in `Content/Systems/MetaProgression_System`, imported 2026-12-25 from `SourceArt/Tables/DT_OriginsCPP.csv`). Active: `Config/DefaultGame.ini` points to it.
  Settings: Project Settings → Game → Classes and Origins. The perk counts in the Meta column of the Stats tab (it was a fixed 0 until 2026-12-25; fixed in `w_statrow` → Refresh Row, checked for all six origins).
- Dialogue: condition **Origin Is** and `{Origin}` in lines. Not built: showing the origin on screen, the meta upgrade.

**Enchantress upgrades (user's Established Meta Progression doc, 2026-12-30; NOT built):** ranks bought with Memoria, equipped at camp within
capacity points (like Arcana Cards), capacity bought with Memoria, fixed during a run, free full refunds. Death Defiance and Free Reroll are
starters; artifacts found in levels unlock more. Planned: Restful Stars, Gold Fortune, Blessed Chest, Divine Insight, Astral Origin, Perfect Step,
Astral Might, Astral Patience, Astral Freedom. Swift Step is off the planned list (still in the build). Perfect dash comes later (all classes).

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

## Level design (read before level work)

**Before any level, enemy, wave, chest or room work, read both files in full:**

1. `Docs/LevelDesignDecisions.md`: the decisions. A saved copy of the live Claude Doc "Level design decisions"
   (https://claude.ai/artifact/QUfErq71pvYdXoJkLUMdQ8), which is the source of truth. Don't edit the copy.
2. `Docs/LevelDesignSummary.md`: the short version, plus what is built, what isn't, and the Forest build plan.

If a request goes against these decisions, tell the user first. CURRENT SCOPE: only the Forest stage.

## Building room levels in the editor (Unreal MCP)

- Each room level needs exactly one **BP_RoomDirector** (`Content/Systems/RoomFlowSystem`). Its Wave Director
  component runs generated waves when the room's DT_RoomsCPP row uses Generated Waves.
- Place several **BP_SpawnPoint** actors around the arena (same folder); their Spawn Point Type must match the
  enemy cards. Spawns snap to the navmesh, so the room needs a **NavMeshBoundsVolume** covering the floor.
- Combat rooms need a **BP_ArenaTrigger** (same folder) across the whole way into the arena, right after the safe
  entrance. Never in Shop or Start rooms. In a boss room it wakes the boss and closes the Boss Gate.
- Portals: **BP_BasePortal** (child of C++ `ARoomPortal`), placed where the player exits (still used until
  passages are built). Player start: a PlayerStart.
- Enemies must be child Blueprints of BP_EnemyBase (AI = AIC_EnemyBase + ST_EnemyMelee StateTree).
- A new room also needs a row in `DT_RoomsCPP` pointing at its level, or the run will never pick it. Set its **Area** (Surface, Cave
  Entrance, Cave, Cave Exit). No portals or room director yet = Weight 0. `Pathfinder.RoomPath.Tables` checks all of this.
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
- **Starting height varies (user rule, 2026-12-25):** never start every room on a raised terrace. The player can start above, level with or below the arena
  (then they walk up). Raised areas inside the room stay. In the LevelKit, leave out `TERRACE` for a start that isn't raised.
- Every room map has a description in `Docs/Levels/<MapName>.md` (index: `Docs/Levels/README.md`). Read it before
  changing a room; update it (layout, rules comparison, guesses, playtest notes) and commit it with the map.

## Debug console commands

User's guide to the common ones (Claude Doc "Console commands"): https://claude.ai/artifact/JqjhmhTdBpQMDggP1FDHmr. Update it when a command in it changes.

`Run.StartAtStage <N>`, `Run.ReturnToCamp` (counts as giving up: no run-end screen), `Run.ShowSummary [Won]` (sample numbers), `Subclass.Set <name>` (any subclass, anywhere, also in camp; sets the base class too; tested by the user 2026-12-27), `Subclass.Reset`, `Meta.ResetSave`, `Meta.GiveMemoria`,
`Meta.GiveCurrency`, `Meta.GiveMaterial`, `Pathfinder.DebugDamage 1`, `Difficulty.Print`.
Dash: `Dash.DebugAssist 1` draws the enemy a dash bends toward.
Camera: the main camera is the Returnal view (user's pick, 2026-12-26), set on `CameraBoom` / `FollowCamera` in `BP_PlayerCharacter`: Distance 340, Side 60 (right), Height 85 above the capsule's middle, FOV 90. Test views in `Core/CameraViewSubsystem` stay in the project (user wants to compare as the game grows): `Camera.View.<Current|Original|ROR2|Returnal|GodOfWar|EldenRing|Wide|High>` (Current = main camera, Original = the old centered one: 410 / 0 / 112 / 90), `Camera.Swap`, `Camera.Set <Distance|Side|Height|FOV> <n>`, `Camera.Print`. Views tested in play; `Original` and Swap on Current are in the build of 2026-12-29, no test noted yet.
Cave: `Rooms.ForceCave <1 open|2 blocked|0 normal>` (before entering the cave entrance room).
Fights: `Waves.ForceCombatRoom <N>` (next room fights like the stage's Nth combat room), `Waves.ForceChampion 1` (both:
0 = normal), `Room.KillEnemies`.
Bosses: `Boss.Start`, `Boss.Phase2`, `Boss.Move <row in DT_BossMovesCPP>`, `Boss.Print`, `Boss.DebugText <0|1>`, `Boss.Cues <0|1>`, `Boss.Moment <Intro|PhaseChange|FinalBlow>`; logs LogBoss, LogBossText, LogBossCue.
Rewards: `Chest.Spawn [Basic|Enchanted|Choice|Blood] [Count]`, `Shard.Spawn [Large]`, `Player.Hurt [Percent]`, `Accessory.Give <name>`.
Stats (`Stats/StatsDebugSubsystem`, built; Stats.Add used in play 2026-12-27): `Stats.Add <damage|attackspeed|movespeed|crit|critdamage|cooldown|health|defense> <Amount>`
(50 = +50%, or +50 points for health/defense; stacks), `Stats.Show`, `Stats.Clear [Stat]`. Stay on through rooms, death and class changes until cleared. Boosted fights still go into the playtest CSV.
Origins: `Origin.Print`, `Origin.Set <row>`, `Origin.Reroll`.
Story: `Dialogue.List [NPC]`, `Dialogue.Play <row>`, `Dialogue.Reset`, `Dialogue.SetLastRun <Died|Won|Abandoned> [enemy ID]
[stage]` (camp only), `Lore.Give <row>`, `Lore.Reset`.
Room playtest stats (`RoomFlow/URoomPlaytestSubsystem`, debug builds only): every combat room played appends a row to
`Saved/Playtest/RoomPlaytest.csv` (map, class, fight time, kills, hits taken/avoided, damage, lowest health, result).
`Playtest.Stats` prints the current room, `Playtest.Label <tag>` tags rows for A/B tests, `Playtest.Enabled 0/1`.
Log category: LogRoomPlaytest.
Useful log categories: LogWeaponManager, LogWeaponBase, LogEnemyTasks, LogEnemy, LogRoomFlow,
LogWaveDirector, LogArenaTrigger, LogDialogue, LogLore, LogChest,
LogRoomRewards, LogHealthShard, LogRunSummary.

## Sprint after attacks (2026-12-31)

In BP_PlayerCharacter, Perform Buffered Action now branches on TrySwing's return value. Accepted M2 calls FireStopSprint. M1 already called it after TryFire. Walking resumes until a fresh sprint press. A dash alone and untargeted Paladin M1 preserve sprint. Other skill behavior remains undecided.

Forest_Start_Claude PIE with injected input reproduced M2 on Ranger and verified both attacks after the fix (1035.4 to 620), movement restart, sprint re-entry, dash, a late dash attack and Paladin (951.9 to 570 on M2). Early M2 during dash did not cancel sprint. The input queue itself was not instrumented. Transient ABP_PlayerCharacter preview references warned during reinstancing before and after the edit. See the design workspace change log for backups and validation details.

## Player testing rule effective 2026-12-31

The user personally runs every Unreal test that involves controlling the player in any capacity. This applies to live and simulated projects, Play In Editor, standalone sessions, and automated or headless tests. Never control the player directly or indirectly through inputs, console commands, scripts, tools, or delegated tests. Check what a test does before running it. Leave player-controlled checks pending for the user and record their results when reported.

## HUD health bar and dash approval, 2026-12-31

The user confirmed the dash work complete. In Content/UI/HUD/HUD_Art/M_HUD_NebulaFill.uasset, the tip now blends mint into the green fill and coral into the red fill. The tint peaks at 62% and narrows with low health. This shared material also feeds W_BossBar. Shader compiled and saved. The user approved the appearance in play.

## Instant E skill presentation

The eleven new E skills activate immediately. Assign the cast montage in DT_SkillsCpp. In the skill Blueprint's Class Defaults, set Montage Start Seconds to the release or contact pose. Use On Cast FX for the caster effect and On Hit FX for a confirmed damaging hit. Monk exposes the strike number and Equinox exposes the fan stance. Attach Lunar Crescent trails in On Chakram Launched. Place a field at the ground location from On Field Created and release it on On Skill Ended. For Stellar Precision and War Cry, keep the aura from On Buff Started to On Buff Ended. Monk uses its existing punch and kick clips when the assigned montage cannot play.

## Class passives

Every DT_ClassKitsCPP row has a Passive Class pointing to a BP_Passive asset in its class Passive folder. ClassPassive contains the native parents. Edit tuning in Blueprint Class Defaults. The subclass choice card reads the title and description from that passive. Transient stacks, timers and modifiers belong to the equipped kit. The passive source is cleared on replacement, death and teardown. See the class guide for the twelve effects and first-pass values. Pathfinder.Passives.Data checks each saved kit and native parent. Player testing belongs to the user.

## Nebula dash effect (2027-01-01, built and added to the player, NOT seen in game yet)

Same look for every class, only the color changes (user). `Skills/DashNebulaComponent` listens to On Skill Activated for the Dash slot, so dash Blueprints need no nodes. On cast a nebula climbs the character's mesh (overlay material), and after images (frozen poses, placed by distance, so Blink works too) are left along the path. Color = the equipped weapon's FX Color in `DT_WeaponDataCPP` (melee slot, then ranged). Weapons and the Monk's wraps are not in the after images.
Material: `/Game/VFX/Skills/Dash/M_NebulaDash`, built by `SourceArt/Textures/VFX/build_nebula_dash.py` (run inside Unreal).
Done: C++ built, material made, `BPC_DashNebula` added to `BP_PlayerCharacter`. Still to do: the user playtests (brightness, spacing). Preview: https://claude.ai/artifact/GRKfYCSL6oZjaxTVubtbHr


### Enemy hit reactions (2027-01-01)

Three Quinn hit reaction montages are under Content/Animations/Enemies/HitReactions: AM_Enemy_Flinch_Front, AM_Enemy_Flinch_Back and AM_Enemy_Stagger_Front. BP_EnemyBase and BP_EliteEnemyBase saved their Hit Reaction and Status Effect montage references. BP_BossEnemyBase resolves inherited references in a fresh editor load; its file did not save directly because Windows Error 32 reported it in use. Light flinches use UpperBody and do not interrupt attacks. Poise-break stagger uses DefaultSlot and cancels the current attack. Left and right flinches fall back to front. Player-controlled feel validation remains with the user.



Enemy reactions during attacks (2027-01-01). The approved change lets enemies recoil during a swing without cancelling it. Only additive UpperBody flinches without root motion can overlap an attack. Poise breaks still interrupt. Use LogHitReaction Verbose to check playback and slot weight. The previous playtest showed damage without visible recoil. This update supersedes the earlier rule that skipped flinches during attacks. The editor build passed. A Forest melee preview confirmed front and back recoil while an attack continued, and visible pose changes from stagger. All six Forest types and the elite and boss bases inherited the setting on reload. The player Blueprint, animation Blueprint, Quinn mesh and skeleton were unchanged. The user will check combat feel in play.
