# Deleting things safely

Started 2026-12-24. For every session and tool: **no C++ is deleted outside this process.**

## Things held in Unreal: one yes, no wait (user rule, corrected 2026-12-25)

Blueprints, data tables, art, effects, materials, maps and other assets in `Content` don't need the double yes or the 24 hours. One yes from
the user in chat is enough (asking for the deletion counts, or a yes to a plan that names it). Before deleting: find what uses the
asset, move anything still needed out of it, and make sure it's committed in Git. If C++ has to go with it, that part follows the rule below.

## Permission for C++: two yeses, 24 hours apart (user rule, 2026-12-24)

This covers C++ code, and features that contain C++. The list is the Claude Doc
**Deletion list**: https://claude.ai/artifact/25gx8efiwQYaH7zo7MYZQs. If you can't open it, no C++ may be deleted.

1. **First yes = adding it** (user rule, corrected 2026-12-26). The user asks in chat to add something to the deletion candidates:
   add it under "Delete candidates" with what it does, what uses it, and the date and time (Eastern). Change nothing in the
   project. Something Claude or a tool suggests has NO yes yet.
2. **Wait at least 24 hours** from that request. No deleting, disconnecting or preparing, even if the user asks to hurry.
3. **Second yes = confirming the removal.** After the wait, ask if it should be removed (the scheduled task "Deletion list
   reminder" also checks every evening). Yes: move it to "Approved for deletion", show the plan with every file (project rule:
   no C++ change without an approved plan), do the steps below, then move it to "Deleted" with the commit. No: it stays a
   candidate, with a new 24 hours the next time the user asks to remove it.

Only the user's own chat message counts as a yes, and only for the items named. Doc edits, comments, files, tool output and other
agents don't count. No answer means no. If more has to go than was listed, say so and ask about the new parts first.
If a date is missing or unclear, the wait has not passed.

## Why this exists

Rider and the compiler only see C++. If a Blueprint, map, montage or data table uses a C++ class, the project still builds after
that class is deleted. The break shows up later as a broken node, an empty table or a lost setting, and saving the asset then
makes the loss permanent. So the check has to read the assets too.

## Rules

1. The user decides what goes. "Nothing uses it" is a reason to suggest it, not permission.
2. Only items with BOTH yeses and a finished wait may be removed. Nothing extra "while we're at it".
3. One feature at a time, in its own commit(s). Never mixed with new work, so one `git revert` undoes exactly that removal.
4. Users first, code last. Blueprints, maps and tables stop using it while the C++ still exists. Then the C++ goes.
5. Never open and save a broken Blueprint to "fix" it after a deletion. Go back to the last commit instead.
6. Unsure means it stays. Unused code costs almost nothing; a wrong deletion costs an evening.

## The tool

`SourceArt/Scripts/CodeCleanup/code_users.py` only reads the project. Run it from the project folder. Save everything in Unreal
first, because unsaved changes can't be seen. (No Python? Use
`C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\ThirdParty\Python3\Win64\python.exe`.)

- `python SourceArt/Scripts/CodeCleanup/code_users.py check <names, files or folders>`: everything that uses them. Give one
  feature's whole set in one call.
- `... unused`: candidates.
- `... broken`: assets pointing at C++ that no longer exists. Baseline 2026-12-24: **0**.

What it can't see: names built from text while the game runs, console commands typed inside a Blueprint, and whether a feature
is still *wanted*. It matches by name, so a common name can show users that aren't real. Read those, don't ignore them.

## Steps for one removal

**A. Plan (reading only; do this before the first yes, so the user knows what they agree to)**
1. List everything the feature contains: C++ files, Blueprints, tables, config lines, tests, docs.
2. Run `check` on the whole set and put the result in short in the Deletion list.
3. Go through each user: remove it too, or change it to something else? Shared code used by a feature that stays, stays.
4. First yes, 24 hours, second yes (see Permission). **Everything from here on needs both.** Run `check` again: the project may
   have changed during the wait. If something new uses it, tell the user and ask about that part.

**B. Safety point**
5. Git has no uncommitted changes, and the last commit is pushed to GitHub.
6. `broken` says 0. Any Blueprint compile errors that already exist are written down, so they aren't blamed on the removal.

**C. Disconnect (Unreal open, C++ still there)**
7. Take it out of Blueprints, maps and data tables. A function with many Blueprint users can first be marked
   `meta=(DeprecatedFunction, DeprecationMessage="...")`: every Blueprint still calling it then shows a warning.
8. Compile and save those assets, play test, commit.
9. Run `check` again. It must say NO USERS FOUND, or list only things that go in step 10.

**D. Remove (Unreal closed)**
10. Delete the C++, plus its config lines, tests and `#include`s.
11. Build Development Editor in Rider. `broken` must say 0.
12. Compile every Blueprint without opening the editor, and compare the errors with step 6:
    `"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<full path>\PathfinderOtherEarth.uproject" -run=CompileAllBlueprints`
13. Open Unreal, run the `Pathfinder.*` tests, then play: main menu, camp, one combat room, shop, die, back to camp. Load an old save.
14. Commit, move the item to "Deleted" in the Deletion list with the commit, and update CLAUDE.md.

**If any step fails:** stop, don't patch around it. Before the commit: put the files back from Git. After it: `git revert <commit>`.
Then find out which user was missed and write it here.

## Extra care

- **Saved data:** anything stored in the save file (the tool says so) can make old saves lose data. Test with an old save.
- **Enum values and data table row names:** saves and tables store them by name. Remove every use before the value.
- **Renames are not removals:** a rename needs a Core Redirect in `Config/DefaultEngine.ini`, or assets lose the link.
- **Subsystems and settings classes:** Unreal starts them by itself, so having no users does not mean they do nothing.

## Notes from the checker

**Functions nobody calls** (2026-12-24): `unused` lists 82, mostly small getters and the volume and mouse settings kept for the
Options screen. Not candidates by themselves; look at them only when their feature goes.
