# Sync log

Written by the daily notes sync. Newest entry first; the newest 14 are kept.

## 2026-12-29 (evening)

- Synced commit: 09cf608cc2e7ad6061de25554c1f1d0c69db7141 (no new commits since the last entry)
- Changes since the last entry, all uncommitted: "secrets" were taken out of CLAUDE.md, `Docs/Guidance.md`, `LevelDesignDecisions.md`,
  `LevelDesignSummary.md` and 11 room files (all saved 18:13 UTC). No files in Source, Config or SourceArt are newer than the last entry.
- Uncommitted: 672 changed or deleted tracked files, plus new ones (the animation, weapon and pack work of the last entry, and the notes).
- Updated: five room files (Beach, CaveRoom1 to 3, ClaudeTest2) still planned a spot for the cursed chest, which was dropped on 2026-12-22.
  Online docs: nothing to change or tick.
- Not changed, outside this sync's files: code comments in `CompassWidget.h` and `LoreSubsystem.h` still mention secrets.
- Open: no note says when or why secrets were removed, or whether it is for good.
- Open: `LevelDesignDecisions.md` still says rev 130 at the top; the live Claude Doc is at rev 176. The removal of secrets is in both.
- Still open from the last entry: the Ranger dagger's Trail FX, and the Paladin barrier (0.2% or 2%).

## 2026-12-29

- Synced commit: 09cf608cc2e7ad6061de25554c1f1d0c69db7141
- Changes since 1305d2d7: everything in the 2026-12-27 entry, then the attack animations of every class, Dark Knight chain pull and effect,
  Paladin warhammer and Radiant Strike, `Content/Electric_VFX` pack added.
- Uncommitted (657 changed or deleted tracked files, plus new ones): six changed `Items` classes and five new ones (Hover Weapons, Show Mesh,
  Weapon Size, Fold Weapon, Weapon Projectile), animation renames, two animation packs moved to `Content/Animation_Packs`, `DT_WeaponDataCPP`,
  `DT_SkillsCpp` (1 s dashes), weapon Blueprints, `BP_PlayerCharacter`, `SKM_Quinn`, CLAUDE.md, `Docs/ClassNames.md`. `Levels/Camp/deletelater` deleted.
- Updated: CLAUDE.md (new notifies and component, weapon damage outside the target, Warrior melee model, pack folder, Choker test and camera
  views are in the build; the three lines left open on 2026-12-27 were already added by another session). LevelDesignSummary.md (Stargazing).
  Google Doc: weapon numbers added; Reckoning 90 s, Volley 35 degrees and 8 s, Titan's Wrath 18 s, Arcane Bolt numbers, Sniper's Nest 60 s,
  Ranger's two shot animations, two old "Still open" lines. To-do list: nothing to tick.
- Table values were read from the text dumps in `Saved/CodeBackup_AnimNames` (2026-12-29), not from the binary tables.
- Not changed, outside this sync's files: `Docs/ClassNames.md` still says the greataxe is the Warrior's melee weapon in use. `Forest_Grove_Claude` has no
  file in `Docs/Levels`.
- Answered by the user: the Warrior keeps `SM_AstralRunedGreatsword`; its holster socket (still the greataxe's) gets fixed later.
- Open: the Ranger dagger's Trail FX is now `NS_Arrow_Projectile` (was `NS_Astral_Trail`), and the bow has no trail.
  The user says it was not meant for the bow. Whether the dagger should keep it was not said.
- Open: Paladin barrier is 0.002 (0.2%) in the weapon table, 2% in the Google Doc.
- Open: `LevelDesignDecisions.md` is a copy of rev 130, the live Claude Doc is at rev 152.

## 2026-12-27

- Synced commit: 1305d2d70085bcd4f4a838179b352181bb303093 (kept on purpose: CLAUDE.md was skipped. Everything else was compared up to
  5a6cb1002370c75208d26694bd0701163754f38c.)
- Changes since 1305d2d7: Gororan's fight, cinematics and sound framework; 16 accessories; own weapon models and weapon effects; cave exit
  room; dash auto-target; Returnal camera; crosshair aiming; run state in C++; leveling removed; hit bars, turn in place and Release Shot;
  Battle Mage, Warrior and Monk attack montages; Paladin sword and shield.
- Uncommitted: Assassin and Daredevil animations (scripts, .json lists, new .fbx files), `BP_Assassin_WeaponBase`, `DT_WeaponDataCPP`,
  `SK_Mannequin`, `SKM_Quinn`, CLAUDE.md. Untracked files in Content were not checked.
- Updated: To-do list: ticked "Ground telegraphs" and "Boss extras" (both built with Gororan). Google Doc: Paladin weapon, dash
  auto-target, date. Level docs: nothing to change.
- Skipped: CLAUDE.md, another session was saving it. Still to add there:
  - Run state is in C++: `UPathfinderRunSubsystem` carries accessories and health between rooms (Save Player / Restore Player), and only
    `URoomFlowSubsystem` resets run data. The line that says `GI_RogueliteGame` > `LoadRunState` restores accessories is out of date.
  - The Hit Window notify (C++ parent of `AnimNS_HitDetection`): one bar = one hit with its own Damage Multiplier, by a hand or a foot;
    bars never overlap.
  - The Secondary skill slot (E key) in C++. A kit with None there has no E skill (every class has 4 skills; the E skills are not made yet).
- Open: `LevelDesignDecisions.md` is a copy of rev 130, the live Claude Doc is at rev 151.
- Answered by the user: `Forest_Start_Claude` lost an enemy (not important); the boss bar's trailing damage bar is done (ticked in the
  to-do list); the Warrior's weapon is still undecided (Google Doc corrected).

## 2026-12-24

- Synced commit: 1305d2d70085bcd4f4a838179b352181bb303093
- Changes since 0fa37a5e: compass, exit symbols and hit arrow; room path rules and the rebuilt cave entrance; class display names;
  starseed origins (code); deletion rules (`Docs/CodeRemoval.md`); first nebula and chrome weapon materials and the Astral Dagger
  (commit says "not complete").
- Uncommitted: weapon work (Dark Knight nebula material, `DT_WeaponDataCPP`, Astral Dagger, `SK_Mannequin`, `SKM_Quinn`,
  `AnimNS_HitDetection`, `Docs/ClassNames.md`) and new, untracked files for the Astral Greatsword and two Astral Scythes.
- Updated: `Docs/Levels` (README and 15 room files still said the maps had no DT_RoomsCPP row, or that Forest_Room1, Forest_Shop,
  Forest_BOSS and Forest_Start still existed; those four were deleted in 6e7bc474), LevelDesignSummary.md (build plan step 1), CLAUDE.md
  (pointer to the weapon models). Online docs: nothing to change.
- For the DT_RoomsCPP notes, only the map names inside the table file were read. Row settings (weights, areas) were not.
- Open: `LevelDesignDecisions.md` is a copy of rev 130, the live Claude Doc is at rev 147 (hit arrow, room paths, cave rules).
- Open: `DT_RoomsCPP` still refers to the old test maps Forest_ClaudeTest1 and Forest_RoomClaudeTest. Can runs still pick them?
- Open: `AnimNS_HitDetection` changed, uncommitted, and no note says why.
- Open: `DT_OriginsCPP` is set in `Config/DefaultGame.ini` but the table is not in the project yet (import still to do).

## 2026-12-23

- Synced commit: 0fa37a5e2997928ddc0009847826c15cc5638210
- Changes since 7bcf409f: run-end screen, message log and accessory card, `Chest.Spawn` count. Uncommitted: compass, exit symbols
  and hit arrow (`Source/PathfinderOtherEarth/Guidance`, RoomDirector, RoomPortal, `Docs/Guidance.md`).
- Updated: CLAUDE.md (compass no longer listed as not built, `PathfinderGuidance.*` tests), LevelDesignSummary.md (compass is
  hidden in elite and boss rooms). Online docs: nothing to change.
- Answered by the user: the `BP_ThirdPersonPlayerController` change in 0fa37a5e is the fix for the duplicate HUD error
  (`W_MasterHUD` "already added to the screen").
- Open: `LevelDesignDecisions.md` is a copy of rev 130, the live Claude Doc is at rev 137 (hit arrow decision).
