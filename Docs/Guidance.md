# Compass, exit symbols and hit arrow

Started 2026-12-23. The decisions are in "Level design decisions", section 6. This file is the build status.

## User decisions (2026-12-23)

- Secrets never show on the compass. Idea for later: an upgrade that shows them when the player is close.
- Attack arrow: at most ONE, only after the player was hit by an attack from off screen, pointing to where the last such attack
  came from. It replaces the older plan (up to three arrows, one second before the hit).
- Symbols are simple one-color shapes, not painted like the item icons. The looks are not final.

## How it works (`Source/PathfinderOtherEarth/Guidance`)

- `UPathfinderCompassWidget`: drawn in code. Shows only during a run, and not while an elite or boss has the big health bar.
  Chests come from the Room Rewards component, enemies from the Room Director, exits from the Exit Symbols.
- `AExitSymbol`: goes over a DOORWAY, not over the portal (portals sit at the end of bending passages, out of sight). Same Portal Index
  as the portal; its arrow must point OUT of the arena, because that is how the compass knows the player is in the passage and
  switches from the doorway to the portal. Lights up when the room is cleared. `Fixed Symbol` = always on, for the merchant.
- A portal without an Exit Symbol in its room spawns one above itself, so old rooms work without changes.
- `UPathfinderHitArrowWidget`: listens to the player's Health component. Fades out once the attacker's place is on screen.
- `ARoomDirector::IsFightActive` / `GetAliveEnemies`, `ARoomPortal::GetOptionName` were added for this.
- Pictures: `Content/UI/HUD/HUD_Guidance/T_Guide_*`, drawn by `SourceArt/Scripts/Icons/guidance.py`.
- The room-cleared sound (Project Settings → Game → Room Flow → Sounds) is the sound for exits opening. None is chosen yet.
- Tests: `Pathfinder.Guidance.*` (editor), `PathfinderGuidance.Room` (game mode, plays Forest_ClaudeTest2).

## Status (2026-12-23)

- [x] C++, pictures, tests. Built by the user in Rider; `Pathfinder.Guidance.*` passes 4 of 4 in the real project
- [x] `DT_GuidanceCPP` (row `Default`), `W_Compass` and `W_HitArrow` in `W_MasterHUD`
- [x] `W_MasterHUD`: `W_BossBar` moved from the middle of the screen to the top center; `W_AccesoryBar` moved to the left edge, because
      from the 6th accessory on it ran into the compass
- [x] `BP_ExitSymbol` over the doorways of the 14 Forest rooms with exits or a merchant, instead of the cyan cubes
      (`SourceArt/Scripts/LevelKit/editor_symbols.py`; labels `ExitSymbol_A` to `C`, `MerchantSymbol`, folder Gameplay/ExitSymbols).
      The boss room has none: its portal stands in the doorway and makes its own
- [x] LevelKit (`editor_build.py`, step `symbols`) places `BP_ExitSymbol`. Portal numbers and directions checked, the step itself not run yet
- [x] Seen in Play In Editor (Forest_ClaudeTest2): enemy markers, one hit arrow after a hit from behind, both exits on the compass
      after the room is cleared, symbol lit at the doorway, room type shown when close
- [x] Seen in Forest_Shop_Claude: both exits lit on arrival and on the compass. The merchant's symbol was far too small (its size got lost
      because it lights up before its first draw): fixed in `ExitSymbol.cpp`, covered by a test in `Pathfinder.Guidance.Symbols`.
      Built 2026-12-24: the bag is the right size and the enemy dots are round. `Pathfinder.*`: 20 of 21 passed in that build; `Symbols` failed
      because of a mistake in the test itself, fixed since (passes in a separate copy; the project gets it with the next Rider build)

Not checked yet:

- [ ] The cave shop's merchant symbol, and exits lit up in a cave room
- [ ] `PathfinderGuidance.Room` (game mode). Needs the editor closed: this PC has too little memory for both
- [ ] Compass hidden and boss bar at the top in a real elite or boss fight
- [ ] Chest markers (gold, dimmed in a fight): no room has Reward Spots yet
- [ ] Played by hand by the user

Known: an arrow for an attacker straight behind sits at the bottom center, over the skill bar.

## Found on the way, not part of this job

- Fixed 2026-12-24 in the room path rules (`Docs/RoomPaths.md`): runs offered at most two exits. (Lake, Mill, Marsh and Elite do have
  rows in `DT_RoomsCPP`; an earlier note here was wrong.)
- The cave mouth has its own symbol: `T_Guide_Cave`, added 2026-12-24.
- `Forest_Elite1` has the name "Cthulu" and a crafting material picture as Encounter Icon: that picture will show as its symbol.
