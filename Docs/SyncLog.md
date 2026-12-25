# Sync log

Written by the daily notes sync. Newest entry first; the newest 14 are kept.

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
