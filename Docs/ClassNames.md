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
| Monk | Fists | Stays, with nebula hand wraps that look like flaming / aura fists (user, 2026-12-25; nebula wraps on her, flames not built) |
| Warrior | Spear | Not decided |
| Paladin | Hammer | Stays |
| DarkKnight | Scythe | Moonblade |

### Weapon models

- Source in `SourceArt/Weapons/<Mesh>.blend` + `.fbx`, imported to `Content/items/Weapons`. Material slots `M_Nebula` (own instance per
  weapon) and `M_Chrome` (one shared `MI_Chrome`). Resize in Blender and reimport, never by scaling Quinn's sockets.
- No needle-thin triangles (keep every corner above about 0.005 radians): they give Unreal's "nearly zero tangents / bi-normals" warning on import. Harmless without a
  normal map, but fix it in Blender (merge close points, flip the long edge). Fixed on `SM_AstralSword` 2026-12-25.
- Blender empties: `SOCKET_HiltSocket`, `SOCKET_BladeTipSocket` (hit reach), `SOCKET_TrailSocket` (real tip), ranged `SOCKET_Muzzle`.
- **Hooked weapons (scythes)** also have `SOCKET_HookTipSocket` near the blade's point. The swing then traces two lines: handle (Hilt to BladeTip)
  and blade (BladeTip to HookTip). Why: in the playtest of 2026-12-24 only the handle hit, also behind him. Hilt now sits near the hand.
  Built 2026-12-24 (user approved). Dark Knight swing tested and works (user, 2026-12-25): `AWeaponBase::TraceBladeAndDamage` (C++), all three scythes reimported, and
  `BP_WeaponBase` > `MeleeLinetrance and damage` now calls C++ Melee Trace And Damage (Trace Radius 15, Main Hand: same as its old trace).
  Its old trace nodes are still in the graph, unplugged. Every melee weapon uses that function (called by `AnimNS_HitDetection`), so a sword
  still needs a quick test (the Assassin has no attack animations yet). The red/green shapes now only show with `Pathfinder.DebugDamage 1`. The left dagger doesn't hit yet (same as before).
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
- **Paladin: not decided** between a two-handed war hammer and a one-handed hammer + shield (user, 2026-12-25). Building models of both to compare.
  Keep all versions in `Content/items/Weapons`.
  - **Astral Warhammer** (`SM_AstralWarhammer`, two-handed, from the user's image; gold with white stars, `MI_Nebula_Paladin`): 155 cm, 22,700 triangles,
    logo on the head. Was in use before the one-handed set (`Wpn_Paladin_Base` melee Weapon Mesh). Same hand height as the
    old hammer (hand at z = 13, `Paladin_M2_Draw` unchanged). Handle slimmer than in the image so her hand closes round it. HookTipSocket on the striking
    face. New back socket `Paladin_M2_Holster_2H` on `SKM_Quinn`. NOT seen in game yet; placeholder attack montages, so the left hand doesn't hold it.
  - **Astral Hammer, one-handed** (`SM_AstralHammer_1H`, own `MI_Nebula_PaladinHammer1H`): 81 cm, 12,400 triangles. Handle shortened from the user's image
    (grip and plain shaft only) for one hand. Same hand height as the other hammers, so `Paladin_M2_Draw` and `Paladin_M2_Holster` should fit.
  - **Astral Shield** (`SM_AstralShield`, own `MI_Nebula_PaladinShield`): 72 x 52 cm, 34,000 triangles. Pivot at the grip on the back, plus a forearm band. Grip and band
    are turned 65 degrees so the shield stands nearly upright on a hanging arm, and sit 11 cm behind the front so the forearm stays behind it.
    Logo is a chrome star on the nebula panel, as in the user's image (the reverse of the other weapons).
  - **Astral Shield, inverted** (`SM_AstralShield_Inverted`, user request 2026-12-25): same shape, star, ring and trim are nebula, the rest is chrome. Shares
    `MI_Nebula_PaladinShield`. Not used: the user chose the first shield
    (`SM_AstralShield`, 2026-12-25). Keep both models.
  - **In use now to compare (2026-12-25): one-handed hammer + shield.** Looks only: no blocking, same placeholder montages.
    C++ (built): attack slots have an optional **Off Hand Mesh** (empty = copy of Weapon Mesh, as for dual daggers); the off-hand mesh hides when Off Hand
    Draw Socket is None. `BP_Paladin_WeaponBase` has a Shield component, passed to Set Off Hand Meshes. New sockets on `SKM_Quinn`: `Paladin_Shield_Draw`
    (hand_l, strapped along the forearm), `Paladin_Shield_Holster` and `Paladin_M2_Holster_1H` (spine_05: handle behind the shield, head at the right shoulder).
    First playtest (2026-12-25): forearm went through the shield, shield hung sideways, hammer covered her head. Shield straps rebuilt and all three
    sockets moved after that; the new positions are NOT seen in game yet. Still to check: the Assassin's two daggers.
  - Switch versions in `Wpn_Paladin_Base` > Melee Slot. One-handed: Weapon Mesh `SM_AstralHammer_1H`, Holster Socket `Paladin_M2_Holster_1H`, Off Hand Mesh
    `SM_AstralShield`, Off Hand Draw Socket `Paladin_Shield_Draw`, Off Hand Holster Socket `Paladin_Shield_Holster`. Two-handed: `SM_AstralWarhammer`,
    `Paladin_M2_Holster_2H`, and the three Off Hand fields None. Oldest look: Weapon Mesh None, `Paladin_M2_Holster`, Off Hand fields None.
- **Monk hand wraps** (user idea 2026-12-25; two versions wanted): `SKM_MonkWraps_Chrome` (chrome wraps, nebula star) and `SKM_MonkWraps_Nebula` (nebula wraps,
  chrome star), in `Content/items/Weapons/Monk_Weapon`, both hands in one mesh, 43,400 triangles. **Skeletal** meshes on `SK_Mannequin`, fitted to Quinn's hands and
  skinned like her skin, so they bend with the fingers: a new body needs a refit. **The user chose the nebula version** (2026-12-25, seen in game: "looks good"); keep both. `MI_Nebula_Monk` = teal and blue.
  `M_Nebula` and `M_Chrome` now have Used with Skeletal Mesh on. On her since 2026-12-25 (user approved): `BP_Monk_WeaponBase` > **Wraps**
  component (nebula version; swap its Skeletal Mesh Asset for the chrome one), attached on Apply Weapon Visuals with Set Leader Pose Component. Always worn, also
  out of combat. The flaming fists come with the VFX pass (below). `Wpn_Monk_Base` has no attack montages. Looks only, hits still come from her hand bones. Source: `SourceArt/Weapons/SKM_MonkWraps_*`.
- **Astral Staff** (`SM_AstralStaff`, Wizard, from the user's image; nebula WHITE, not blue: user, 2026-12-25; `MI_Nebula_Wizard`): 176 cm, 24,000 triangles.
  Nebula = orb, star and the two gems. Origin at the grip like the old staff, but she holds it a bit lower down (80 cm below the hand, was 95). Shaft slimmer than in the
  image and no vines where she grips. Star, gems and vines are also on the back. Sockets: Muzzle in the orb, BladeTip at z 82, Trail near the tip. Seen in game, user:
  "looks good, keep that version". Went into both slots of `Wpn_Wizard_Common_OakStaff` (Weapon Mesh was None, which showed `SM_Wizard_ApprenticeStaff` from `BP_WizardBase`; that model is kept). Same hand and
  back sockets as before.
- **Astral Staff 02** (`SM_AstralStaff_02`, `MI_Nebula_WizardStaff02`, double-ended crystal blades, 179 cm): dropped by the user 2026-12-25 (looks more like a spear). Nothing
  uses it. The user deleted it by hand (2026-12-25): model, nebula material and source files.
- **Astral Staff 03** (`SM_AstralStaff_03`, Wizard, from the user's image "but make it more ornate"): an orb at each end, 178 cm, 36,000 triangles, WHITE nebula (user, 2026-12-25)
  `MI_Nebula_WizardStaff03`. From the image: four claws round each orb, plain shaft. Added: ring with points round each orb, leaves and curls, star on front and back at both ends,
  crossing vines, jewelled bands, grooves in the shaft. Plain where she grips. Muzzle in the top orb. In both slots of `Wpn_Wizard_Common_OakStaff`, NOT seen in game yet;
  go back with Weapon Mesh `SM_AstralStaff`.
- **Astral Sword** (`SM_AstralSword`, Rogue melee, red `MI_Nebula_RogueSword`, from the user's image; blade 32% longer than in the image, user: "so it doesn't look too much like a
  dagger"): 116 cm, tip 100 cm from the hand (old sword 130 / 104), 11,200 triangles. Cracked crystal blade in 31 plates; the black leather grip is chrome (two-material rule).
  Logo on the guard, front and back. In `Wpn_Rogue_Common_IronRevolver` > Melee Slot, user: "looks good" (2026-12-25); whether its hits land was not mentioned. Two new sockets on `SKM_Quinn`: `Rogue_M2_Draw` (hand_r, sharp edge
  forward) and `Rogue_M2_Holster_Hip` (pelvis, right hip, blade angled back). Why: in the old holster spot the guard cut into her hip. Old values: Weapon Mesh None (showed
  `SM_Sword_001_01` from `BP_RogueWeaponBase`), Draw Socket `hand_R_Weapon`, Holster Socket `Rogue_M2_Holster_Socket`; all kept.
- **VFX pass: after ALL weapon models are finished** (user decision 2026-12-25). The flames and glow seen in the reference images become a Niagara aura on every
  weapon; don't build any aura before that. Idea for the Monk, not approved: small flicker when idle, full flames when fighting, bigger during Enlightenment.
- **Extra weapon models later** (user, 2026-12-25): more models besides the class weapons above, for example a war axe and chakrams.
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
