# Class names: internal and on screen

Started 2026-12-24 with the starseed direction. **Display names only.** The internal names never change: they are enum entries,
data table row names, save data, Blueprint and asset names.

## Rules

- The only source of a name on screen is **Display Name** in `DT_ClassDefinitionsCPP` (classes) and `DT_SubclassesCPP` (subclasses).
- C++ and widgets read it with **Get Class Display Name** / **Get Subclass Display Name** (`Classes/ClassNameLibrary`).
- Never use Enum to String for a name on screen, and never type a class name into a widget.
- **Don't rename the enum entries or their DisplayName.** `BFL_ClassUtils → GetClassRowName` finds table rows with the enum's
  display name, so changing it breaks class selection without a compile error.
- Class names must not reuse an origin name (Pleiadian, Sirian, Arcturian, Lyran, Andromedan, Orion).
- Mystical and celestial, not sci-fi. A name must not promise a certain weapon.

## The list

"On screen now" is what the tables hold. "Proposed" is Claude's suggestion, NOT decided by the user.

| Internal (code) | Role | On screen now | Proposed |
| --- | --- | --- | --- |
| Rogue | Burst | Rogue | Nova |
| Daredevil | | Daredevil | Flare |
| Assassin | | Assassin | Umbra |
| Ranger | Consistency | Ranger | Pulsar |
| Crossbowman | | Crossbowman | Comet |
| Deadeye | | Deadeye | Zenith |
| Wizard | Magic | Wizard | Aurora |
| BattleMage | | Battle Mage | Singularity |
| Monk | | Monk | Lotus |
| Warrior | Tank / drain tank | Warrior | Atlas |
| Paladin | | Paladin | Solstice |
| DarkKnight | | Dark Knight | Nocturne |

## Weapon look (mechanics stay the same)

Two materials for every weapon: chrome and nebula. FX become nebula-style.

| Internal | Weapon now | New look |
| --- | --- | --- |
| Rogue | Pistol + sword | Astral projectile instead of the gun (hitscan stays) + sword |
| Daredevil | Dual pistols + sword | Astral projectiles instead of the guns (hitscan stays) + oversized Astral Greatsword |
| Assassin | Dual daggers, throwing knife | Stays |
| Ranger | Bow + dagger | Stays |
| Crossbowman | Crossbow + dagger | Not decided |
| Deadeye | Shotgun | Astral projectile: long shot on M1, close cone on M2, same logic |
| Wizard | Staff | Stays |
| BattleMage | Spellbook | Not decided |
| Monk | Fists | Stays |
| Warrior | Spear | Not decided |
| Paladin | Hammer | Stays |
| DarkKnight | Scythe | Moonblade |

### Weapon models

- Source in `SourceArt/Weapons/<Mesh>.blend` + `.fbx`, imported to `Content/items/Weapons`. Material slots `M_Nebula` (own instance per
  weapon) and `M_Chrome` (one shared `MI_Chrome`). Resize in Blender and reimport, never by scaling Quinn's sockets.
- Blender empties: `SOCKET_HiltSocket`, `SOCKET_BladeTipSocket` (hit reach), `SOCKET_TrailSocket` (real tip), ranged `SOCKET_Muzzle`.
- **Hooked weapons (scythes)** also have `SOCKET_HookTipSocket` near the blade's point. The swing then traces two lines: handle (Hilt to BladeTip)
  and blade (BladeTip to HookTip). Why: in the playtest of 2026-12-24 only the handle hit, also behind him. Hilt now sits near the hand.
  Built 2026-12-24 (user approved), NOT tested in game: `AWeaponBase::TraceBladeAndDamage` (C++), all three scythes reimported, and
  `BP_WeaponBase` > `MeleeLinetrance and damage` now calls C++ Melee Trace And Damage (Trace Radius 15, Main Hand: same as its old trace).
  Its old trace nodes are still in the graph, unplugged. Every melee weapon uses that function (called by `AnimNS_HitDetection`), so test a sword
  and the daggers too. The red/green shapes now only show with `Pathfinder.DebugDamage 1`. The left dagger doesn't hit yet (same as before).
- User rule (2026-12-24): weapon model setup (Blender to weapon table) needs no approval each time.
- **Astral Dagger** (`SM_AstralDagger`, Assassin, both hands, red): 90 cm (first version 65), reach 115 cm. Quinn's left draw socket and both holster
  sockets were rebuilt as mirrors of the right side at scale 1 (saved in `SK_Mannequin`). Holsters do not cut into the legs (user, at 78 cm). To playtest: 90 cm size, left hand.
  `Wpn_Assassin_Base` has no attack montages yet.
- **Astral Greatsword** (`SM_AstralGreatsword`, Daredevil melee, red `MI_Nebula_AstralGreatsword`): 167 cm with the ring, 128 cm from hand to tip,
  23,600 triangles. Logo on the hilt: nebula star on a chrome plate (user choice). New hand socket `Daredevil_M2_Draw` (sharp edge forward). `Daredevil_Sword_Holster` moved for the longer sword; the old values
  were location (4.40, -13.07, 0.05), rotation (pitch 69.50, yaw -80.07, roll -96.22). NOT seen in game yet. `Wpn_Daredevil_Base` has no
  melee montages, damage 0 and attack speed 0.
- **Astral Scythe** (`SM_AstralScythe`, Dark Knight, not used right now, deep purple `MI_Nebula_DarkKnight`, no blue: user rule): 202 cm, blade reaches 96 cm
  to the side, 27,300 triangles. Same pivot as the scythe it replaces, so the hand and holster sockets are unchanged.
  `Wpn_Darkknight_Base` melee has damage 0, attack speed 0, combo count 0 and placeholder montages. The older `SM_Scythe_DarkKnight`
  and the genshin-style scythe are still in the project, now unused by the row.
- **Astral Scythe Long** (`SM_AstralScythe_Long`, shares `MI_Nebula_DarkKnight`): the first scythe with a 24 cm longer handle (226 cm, user request).
  **The Dark Knight uses this one for now** (user choice, 2026-12-24). Keep all three scythes in `Content/items/Weapons`: don't delete or move
  the others. Seen in game: sits fine on the back and in the hand; the blade tip brushes the floor in the idle pose.
- **Astral Scythe 02** (`SM_AstralScythe_02`, own `MI_Nebula_AstralScythe_02`): a second Dark Knight scythe, made next to the first one (user request),
  not used right now. 218 cm (handle made 32 cm longer, user request), blade reaches 121 cm to the side, 26,400 triangles. Same pivot, so using it only
  means changing Weapon Mesh in `Wpn_Darkknight_Base`.
- **Ranger set** (2026-12-24, from three user images; green with pale yellow stars). `MI_Nebula_Ranger` holds the colors; `MI_Nebula_RangerDagger`
  and `MI_Nebula_RangerArrow` are children of it that only change Tiling. User checked the Ranger set: "looks good" (2026-12-24).
  - **Astral Bow** (`SM_AstralBow`): 157 cm like the old bow, same pivot, string toward -X, socket `Muzzle` at the grip, 30,000 triangles. Logo above and
    below the grip. The bars around the nebula windows are curved like the user's image (teardrop, leaf, sliver; user request, keep them curved).
    Nanite is OFF on purpose (it can drop the thin string). The string doesn't bend: that needs a skeletal mesh and code.
  - **Astral Ranger Dagger** (`SM_AstralRangerDagger`): 50 cm (old knife 37), reach socket 45 cm (was 35), 9,700 triangles, logo on the guard. Used by
    `Wpn_Ranger_Common_AshwoodBow` and `Wpn_Crossbowman_Base` (melee slot). Not checked on the Crossbowman.
  - **Astral Arrow** (`SM_AstralArrow`): 120 cm, points to +X, no logo (user). Used by `BP_WeaponProjectile_Arrow` at scale 1 (user approved;
    it was `SM_Arrow_01` at scale 3). Hit radius still 15. The arrow's trail is still `NS_ArrowTrail_Fire`. `BP_WeaponProjectile_LongArrow` is not used by anything.
- **Starseed logo** on weapons (user rule, 2026-12-24): eight-pointed star, taller than wide. Reference: `SourceArt/Logo/StarseedLogo_reference.png`.
  Point lengths from the center: up and down 1, left and right 0.81, diagonals 0.73.

## Widgets that still build the name themselves

Found 2026-12-24 by reading the asset files. Each has to switch to Get Class Display Name before the names change.

| Widget (Content/UI) | Problem |
| --- | --- |
| HUD/HUD_Character_Info/W_CharacterInfo | Enum to String |
| CharacterInterface/W_WeaponCard | Enum to String |
| Inventory/W_Weapon_Slot | Enum to String |
| Crafting/W_CraftEntry | Enum to String |
| Crafting/W_CraftingUI | Enum to String, plus typed tab names (one still says Swordsman) |
| CharacterInterface/W_Interface_Weapons | Typed tab names |
| CharacterInterface/W_Interface_Stats | Own list of class and subclass names (still uses the old E_Subclasses enum) |

Already correct: W_ClassCard (reads the table). Switched in C++ on 2026-12-24 (not built yet): run-end screen, subclass choice,
`{Class}` in dialogue. Kept on the internal name on purpose: `RoomPlaytest.csv`, so old and new rows can be compared.

Later: skill, weapon and accessory texts that mention a class or a gun (for example "Assassin Monocule").
