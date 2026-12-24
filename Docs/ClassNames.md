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
| Daredevil | Dual pistols + sword | Astral projectiles instead of the guns (hitscan stays) + sword |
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
