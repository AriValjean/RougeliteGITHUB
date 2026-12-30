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

## Animation names (user rule, 2026-12-29)

`AM_<Class>_Melee_##` (right click), `AM_<Class>_Ranged_##` (left click), `AM_<Class>_Holster` (put-away; `_Holster_Melee` / `_Holster_Ranged` when the two clicks have their own). The clip inside has the same
name with `AS_`, its FBX too. All in `Content/Animations/Classes/<Class>`. Class = the internal name. Numbers = the order in the weapon table. Unused pack animations keep their pack names.

| Class | Melee | Ranged | Put-away |
|---|---|---|---|
| Rogue | 01 to 03 sword | 01 pistol | Holster |
| Assassin | 01 to 04 daggers | 01 knife right, 02 knife left | Holster_Melee (only the daggers) |
| Daredevil | 01 to 04 greatsword | 01 pistol right, 02 pistol left | Holster_Melee, Holster_Ranged |
| Ranger | 01 dagger | 01 to 04 bow (only 01 and 02 play: Combo Count 2) | Holster_Melee, Holster_Ranged |
| Crossbowman | 01 to 04 chakrams | 01 throw right, 02 throw left | Holster |
| Deadeye | 01 to 04 fan | 01 back shot, 02 fore shot | Holster |
| Wizard | 01 to 03 star crescents (spells: UpperBody slot, no root motion) | 01 bolt right, 02 bolt left | Holster (set on `BP_WizardBase`, not in the table) |
| Monk | 01 to 04 fists | 01 palm left, 02 palm right | none |
| Battlemage | 01 to 03 | 01 fling, 02 push | Holster |
| Warrior | 01 to 04 greatsword | 01 blade sweep, 02 thrust, 03 chop | Holster |
| Darkknight | 01 to 04 scythe | 01 chain throw, `Ranged_01_Pull` the yank | Holster |
| Paladin | 01 to 03 hammer | 01 Radiant Strike | Holster |

- Clips that keep another name because other montages use them too: `AM_Battlemage_Melee_01` (Mage pack's `AS_Combo_Attack_01_01_Seq`), `AM_Ranger_Holster_Melee` (Rogue's `AS_Idle_Combat_to_Idle_Seq`), `AM_Wizard_Holster` (the pack's `AS_Idle_Combat_to_Idle_Seq`). `AM_Ranger_Ranged_03` plays `AS_Ranger_Ranged_02`, as before.
- Not used: `AM_Wizard_Unused_Staff_01` to `_04` (the old staff swings, were `AM_Wizard_Melee_01` to `_04`), `AM_Monk_Palm_Both`, `AM_Monk_ChiBlast`, `AM_Battlemage_Cast`.
- Old name to new name, all of them: `Saved/CodeBackup_AnimNames/renames.json`.
- Reusing a freed name in the same Unreal session: Unreal keeps sending the old name to the renamed asset until it restarts, so set the weapon table after a restart.
- MCP `set_rows` replaces a whole slot: send every field of the slot, not only the changed one.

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
| Crossbowman | Crossbow + dagger | Astral Chakrams, one in each hand (user, 2026-12-28; below). Class name stays for now, will change later. Built and playtested: "feels good" (user) |
| Deadeye | Shotgun | DECIDED 2026-12-28 (user): war fan WITHOUT the handle, `SM_AstralWarFan_NoHandle` (user: "i wanted the fan without the handle bar"), instead of the Astral Shotgun made the same day. Class name stays for now, will change later. Built and playtested: "look and feels good for now" (user; see Astral War Fan) |
| Wizard | Staff | Stays |
| BattleMage | Spellbook | Not decided: astral spellbook on her now, gravity orb model ready (below) |
| Monk | Fists | Stays, with nebula hand wraps that look like flaming / aura fists (user, 2026-12-25; nebula wraps on her; flames built 2026-12-25, not tested in game) |
| Warrior | Spear | Astral Greataxe (right click) + three Astral Flying Blades (left click, 2026-12-28) |
| Paladin | Hammer | Two-handed Astral Warhammer (user, 2026-12-28, kept after the playtest). Fallback: Astral Paladin Sword + Astral Shield |
| DarkKnight | Scythe | Moonblade |

### Weapon models

- Source in `SourceArt/Weapons/<Mesh>.blend` + `.fbx`, imported to the class folder in `Content/items/Weapons` (user, 2026-12-25; for example `Rogue_Weapons`, `Paladin_Weapon`). Only models without a class stay in
  `Weapons` itself: throwing star, the war fan with handle. Models two classes share sit with the main class (`SM_AstralRangerDagger`, `BP_WeaponProjectile_StaffBolt`). Weapon VFX stay together in `Content/VFX/Weapons`
  (user, 2026-12-25), because all classes share them. Move assets only inside Unreal. Material slots `M_Nebula` (own instance per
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
    it was `SM_Arrow_01` at scale 3). Hit radius still 15. The arrow has no trail now: Trail FX is empty, and the old `NS_ArrowTrail_Fire` sat in Tracer FX (guns only) and its pack is deleted. `BP_WeaponProjectile_LongArrow` is not used by anything.
    Since 2026-12-27 it is also the Crossbowman's bolt (`BP_WeaponProjectile_CrossbowBolt`, scale 0.4 = 48 cm).
  - **Reaping Chain** (`BP_WeaponProjectile_ReapingChain`, Dark Knight): `SM_AstralChainDart` (66 cm, `MI_Nebula_DarkKnight` + `MI_Chrome`), a dart on a chain (user picked the shape and
    approved the mockup, 2026-12-27). Made by `SourceArt/Scripts/Weapons/astral_chain_dart.py`. Hit radius 15, target radius 40. Range 12 m (Default Range 1200; was 20 m, user: "basically goes cross map", 2026-12-28).
    **Chain effect, built 2026-12-28** (user approved plan and mockup; seen in game 2026-12-28, user: "looks good for now"): Chain FX = `NS_Astral_Chain` (3D links `SM_FX_ChainLink`, wisps, dark smoke `M_FX_DarkSmoke`);
    wind-up = `NS_Astral_ChainWindup`, a Timed Niagara Effect on `AM_Darkknight_Ranged_01` (forearm bone). It reads the catch and the pull from the dart's own movement, no C++. Made by `SourceArt/Textures/VFX/make_fx_chain.py`,
    `make_chain_link.py` and `run_chain_in_unreal.py`. `M_Chrome` and `M_Nebula` now have Used with Niagara Mesh Particles on. To undo: Chain FX back to None, delete the effect bar on the montage.
- **Paladin: two-handed Astral Warhammer, kept after the playtest** (user, 2026-12-28: all Warrior classes should have a two-handed theme). Three-attack combo `AM_Paladin_Melee_01` to `03` (`Content/Animations/Classes/Paladin`):
  rising uppercut, waist-high sweep, leap and overhead slam that lands flat on the ground. Source: `paladin_warhammer.py`. Retimed 2026-12-28 after the user played it ("clunky"): first hit 0.30 s, next attack 0.60 s, slam 0.58 s. User after playing the new version: "much better".
  - Same playtest: camera stayed behind and the slam went through the enemy, because Enable Root Motion was off on the clips. `import_anims.py` and `make_montages.py` now set root motion and blend times on melee clips themselves.
  - `Wpn_Paladin_Base` melee slot now: Weapon Mesh `SM_AstralWarhammer`, `Paladin_M2_Draw`, `Paladin_M2_Holster_2H`, the three Off Hand fields None, Attack Speed 1.0, Damage 130 (slam x1.25), "Paladin's Hammer".
  - Back position, third version 2026-12-28 (from the user's picture: head low at the left thigh, handle over the right shoulder): `Paladin_M2_Holster_2H` = location (36.9, -14.5, 28), rotation pitch 65, yaw -170.8, roll 180.
    Put-away `AM_Paladin_Holster` (1.2 s, `paladin_holster.py`) ends exactly there: move the socket and the pose needs new numbers.
    The flame burned at the hand because Allow CPU Access and Support Uniformly Distributed Sampling were off on this model; both are on now.
  - **Radiant Strike cast** (`AM_Paladin_Ranged_01`, 2026-12-28, user: "make the cast in the left hand"): left hand to the sky, the strike starts at 0.10 s (Release Shot, Off Hand), the fist comes down as the lightning hits 0.25 s later
    (Strike Delay on the weapon: change it and `paladin_radiant.py` must follow). The hammer trails low behind her, because held up it covers the crosshair. Hand glow, ring, bolt and thunder: next point.
  - **Radiant Strike effects, built 2026-12-28** (user chose mockup v3: one thin angular bolt from the sky, small nebula in the glow; the first version was "too grand"). In `Content/VFX/Weapons/Paladin`:
    `NS_Astral_StrikeWarning` (ring + starseed star; user parameters Color, Radius, Delay; the ring = Burst Radius. It is a decal, so it follows slopes and stairs, and skips legs and walls),
    `NS_Astral_RadiantStrike` (bolt 20 m tall, about 0.27 s, 11 sparks, short light; Color, Size), `NS_Astral_CastGlow` (Timed Niagara Effect on the cast montage, hand_l; Color, Size).
    `BP_Paladin_WeaponBase` > Event Graph: On Strike Telegraph shows the ring, On Strike plays the bolt + `SFX_Lightning_Hit` (Vefects). Color = FX Color of the ranged slot. A second strike weapon: move the two effects into the weapon table then.
    **Needs a target** (user, 2026-12-28: "If the red dot doesn't detect an enemy the ranged shot shouldn't be allowed to go off"): no red dot = left click does nothing (`HasRangedTarget`, asked by the Input Buffer). Range 12 m like
    the Dark Knight's chain (Trace Range 1200, was 2500), so she plays up close. An enemy right under the crosshair always counts, also a big one's foot. Dies mid-cast: the bolt lands where it was.
    C++ built 2026-12-28 and played once by the user, no verdict yet. Also not heard back: does the cast feel right, is the thunder (0.7) or crackle (0.5) too loud. Damage 130 / 90 waits for the balance pass.
    Rule: gold rings are the player's. Enemy warnings use another color.
    Ranged slot Attack Sound = `SFX_Lightning_Cast`. `BP_WeaponBase` > WeaponFireSound plays it on the gun mesh, or on the character when there is no gun mesh (2026-12-28, volume 0.5; guns 0.05). The Warrior's placeholder pistol sound is cleared.
    Source: `SourceArt/Textures/VFX` > `make_fx_strike_textures.py`, `make_fx_strike.py`, `strike_effects.json`, `M_FX_StrikeBolt.hlsl`, `M_FX_StarSigil.hlsl`; built with `run_chain_in_unreal.py` (FILE = strike_effects.json), settled, restart test passed.
  - **To go back to sword + shield:** display name "Paladin's Sword", Attack Speed 0.9, Weapon Mesh `SM_AstralPaladinSword`, `Paladin_Sword_Draw`, `Paladin_Sword_Holster`, Off Hand Mesh `SM_AstralShield`, `Paladin_Shield_Draw`,
    `Paladin_Shield_Holster`. Attacks would come from the user's packs in `Content/Sword_And_Shield` (13 combos in three packs).
- **Paladin, fallback: one-handed sword + shield** (user, 2026-12-27). Keep all hammer versions in `Content/items/Weapons`.
  - **Astral Paladin Sword** (`SM_AstralPaladinSword`, from the user's image, own `MI_Nebula_PaladinSword`): 117 cm, tip 92 cm from the hand, 11,100 triangles.
    Logo on the guard: chrome star with a gold nebula star inside, as in the image. Black grip is chrome, blue gem is gold nebula (two-material rule).
    New sockets on `SKM_Quinn`: `Paladin_Sword_Draw` (hand_r), `Paladin_Sword_Holster` (left hip, mirror of `Rogue_M2_Holster_Hip`). NOT seen in game yet.
    `Wpn_Paladin_Base`: display name now "Paladin's Sword"; melee slot old values: Weapon Mesh `SM_AstralHammer_1H`, `Paladin_M2_Draw`, `Paladin_M2_Holster_1H`. Shield, damage and speed unchanged.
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
- **Wizard attacks: spells only, never a physical hit** (user, 2026-12-28, after playing the staff combo: "really bad"). Built 2026-12-28, playtested: "good" (user). Reference for the casting: the user's Elden Ring clip.
  - Left click: `AM_Wizard_Ranged_01` / `_02` in turns, the bolt leaves the top orb 0.25 s after the click. Poses: `wizard_cast.py` (also the crescents). The staff sits in the right hand (`hand_R_Weapon`), one mesh for both slots.
  - Right click, **star crescents**: `AM_Wizard_Melee_01` to `_03`, `BP_WeaponProjectile_StarCrescent` (speed 1600, goes through everyone, Target Radius 85), 5 m, base 60; the third x1.5 damage, x1.6 size, and the only one that pushes (Knockback 600).
    Slant, size, damage and push per cast are on the montage's **Weapon Projectile** notify (`projectile` in `notifies.json`). They start at the chest, not at the staff's tip, or an enemy right next to him is missed.
    C++: melee slot with Delivery = Projectile and a Projectile Class = `IsMeleeSpell`: no lunge, faces the crosshair (Aim Stance), can walk (UpperBody montages). Keep the Battle Mage different: his cone is for damage, this one is for space.
  - Effects in `Content/VFX/Weapons/Wizard`: `NS_Astral_Crescent` (component of the projectile), `NS_Astral_CrescentTrail` (Trail FX of the melee slot), `M_FX_Crescent`, `SM_FX_Crescent`. Source: `make_fx_crescent.py`, `crescent_effects.json`, `M_FX_Crescent.hlsl`; settled, reload test passed.
    Its flight time is written in the effect (0.3125 s = 500 / 1600): change range or speed and `FLIGHT` must follow.
  - Not used any more, kept until the user likes the new attacks: `AM_/AS_Wizard_Unused_Staff_01` to `_04`, `wizard_staff.py`. The first left-click clips are in `Saved/OldWizardCast`.
  To go back, `Wpn_Wizard_Common_OakStaff`: melee `AM_ElderTree_Slam`, `AM_Ranger_Melee_01`, `Primary_Attack_C_Montage`, Combo Count 3; ranged `Fire_fast_var_a_montage`, Combo Count 0, Draw Socket `hand_L_Weapon`.
- **Astral Sword** (`SM_AstralSword`, Rogue melee, red `MI_Nebula_RogueSword`, from the user's image; blade 32% longer than in the image, user: "so it doesn't look too much like a
  dagger"): 116 cm, tip 100 cm from the hand (old sword 130 / 104), 11,200 triangles. Cracked crystal blade in 31 plates; the black leather grip is chrome (two-material rule).
  Logo on the guard, front and back. In `Wpn_Rogue_Common_IronRevolver` > Melee Slot, user: "looks good" (2026-12-25); whether its hits land was not mentioned. Two new sockets on `SKM_Quinn`: `Rogue_M2_Draw` (hand_r, sharp edge
  forward) and `Rogue_M2_Holster_Hip` (pelvis, right hip, blade angled back). Why: in the old holster spot the guard cut into her hip. Old values: Weapon Mesh None (showed
  `SM_Sword_001_01` from `BP_RogueWeaponBase`), Draw Socket `hand_R_Weapon`, Holster Socket `Rogue_M2_Holster_Socket`; all kept.
- **Warrior: melee weapon still open, `SM_AstralGreataxe` in use** (left click = the flying blades, below; user, 2026-12-25): five models from the user's images to choose from, all with GREY / SILVER nebula (user). One shared instance `MI_Nebula_Warrior`:
  dark smoky grey with bright silver wisps, so it still reads next to the chrome. Gold, bronze, leather and wood in the images are chrome (two-material rule). Keep all five.
  | Mesh | From image | Size | Tip above hand | Triangles | Holster socket |
  | --- | --- | --- | --- | --- | --- |
  | `SM_AstralDoubleSpear` | the double-ended staff dropped from the Wizard | 179 cm | 100 cm | 11,400 | `Warrior_Holster_DoubleSpear` |
  | `SM_AstralDoubleGlaive` | Astral Double Glaive | 199 cm | 100 cm | 31,100 | `Warrior_Holster_DoubleGlaive` |
  | `SM_AstralGreataxe` | Astral Greataxe | 171 cm, head 55 wide | 100 cm | 40,000 | `Warrior_Holster_Greataxe` |
  | `SM_AstralRunedGreatsword` | teal rune sword | 150 cm | 118 cm | 24,600 | `Warrior_Holster_RunedGreatsword` |
  | `SM_AstralFlameGreatsword` | fire sword | 150 cm | 121 cm | 20,900 | `Warrior_Holster_FlameGreatsword` |

  Gororan also uses `SM_AstralRunedGreatsword` (user picked it, 2026-12-27): `Greatsword` component on `BP_Boss_Gororan`, scale 1.15 = 173 cm like his old sword, at (-9.38, 2.1, 0) on `hand_r`, same spot as `Warrior_M2_Draw`. Not seen in game.

  To switch: `Wpn_Warrior_Common_IronGreatsword` > Melee Slot > Weapon Mesh `SM_Astral<name>` and Holster Socket `Warrior_Holster_<name>`. Draw Socket stays `Warrior_M2_Draw`. These sockets are new on `SKM_Quinn` (origin of every model = right
  hand). Each weapon has its own holster socket with a matching name (2026-12-25): with one shared socket per kind, the user kept ending up with the wrong one. Spear, glaive and axe: same spot the user called fine in game. Greatswords: blade down, handle over the right shoulder. Seen in game, user: "looks good now" (2026-12-25). Double-ended weapons only hit with the top half (hilt to top tip). The axe has a HookTipSocket. Attack montages are still placeholders.
  Old values: Weapon Mesh None (red lance from `BP_Warrior_WeaponBase`), `Warrior_M1_Draw`, `Warrior_M1_Holster`; all kept.
- **Warrior: three flying blades on left click, built 2026-12-28** (user picked option A, stops at the first enemy, three blades: middle, left, right; model from the user's picture; playtested the same day: "it works", but the effects are too distracting: waits for the material / FX pass on all weapons).
  They float behind her while the weapons are drawn. Each left click sends the next one (right, left, middle) with its own gesture of the free left hand; it leaves her back and does NOT fly back (user). Only when all three are gone
  do they pop back in together, each with a star burst (user). Put away: they shrink out of sight; drawn again: all three.
  Model `SM_AstralFlyingBlade` (63 cm, `MI_Nebula_Warrior` + `MI_Chrome`, the picture's purple became silver; script `astral_flying_blade.py`, needs shapely). Code: `Items/HoverWeaponsComponent` on `BP_Warrior_WeaponBase`
  (spots, Refill Delay 0.2 s, Refill FX + Refill FX Scale 0.45, trailing, bobbing), driven by `WeaponBase`. Any class weapon can use it: add the component and fill the ranged slot's Weapon Mesh.
  Burst `NS_Astral_BladeAppear` (own copy of `NS_Astral_Hit_Crit`, recompiled). Projectile `BP_WeaponProjectile_FlyingBlade` (speed 6000). Row: damage 55, 2 per second, range 2500, montages `AM_Warrior_Ranged_01 / _02 / _03`
  (poses in `warrior_blades.py`). Old left click: placeholder arrow, damage 400, `Fire_fast_var_a_montage`. Backup of the code: `Saved/CodeBackup_FlyingBlades`.
- **Assassin knife throw (left click), built 2026-12-29** (user approved the preview; playtest pending): `AM_Assassin_Ranged_01` / `_02` take turns, overhand, release at frame 13 (0.22 s). Poses measured from Kallari's knife throw
  (Paragon pack, `Ability_MarkedForDeath_Cast`), retimed; script `assassin_knives.py` on the chakram engine. The daggers sit in the thigh holsters while she throws (One Weapon In Hand on `BP_Assassin_WeaponBase`, was off).
  The knife in the hand before the throw = a **Show Mesh** bar on the montage (`Items/AnimNotifyState_ShowMesh`, any model on any bone; `show` in notifies.json). Row: Draw Socket `hand_R_Weapon`, Off Hand Draw Socket `hand_L_Weapon`, Combo Count 2 (were None, None, 0).
  Nothing in the game uses `Content/ParagonKallari`; the user decides whether it stays.
- **Rogue put-away, built 2026-12-28** (user approved the preview; playtest pending): `AM_Rogue_Holster` in both slots: sword to the right hip, pistol to the left thigh at the same time, glide 0.12 s. Poses in `rogue_holster.py`.
- **Seven more models** (2026-12-25, user: "make this at once then correct if we need to"). First versions, NOT seen in game and not approved yet. Own nebula instance each
  (`MI_Nebula_<name>`), all Nanite.
  | Mesh | From | Size | Nebula | Status |
  | --- | --- | --- | --- | --- |
  | `SM_AstralChakram` | user image | 53 cm, 27,400 triangles | green | On the Crossbowman since 2026-12-28, in `Crossbowman_Weapon` (see Astral Chakrams). Star is nebula only, no plate (user, earlier) |
  | `SM_AstralWarFan` | user image | 77 cm tall, 86 wide, 36,900 | teal and gold | For no class, just a model to have (user). Origin at the grip |
  | `SM_AstralWarFan_NoHandle` | user request | 51 cm tall, 86 wide, 29,300 | shares `MI_Nebula_WarFan` | On the Deadeye since 2026-12-28, in `Deadeye_Weapon` (see Astral War Fan). Same fan without handle, ring and cord. Origin in the middle of the star |
  | `SM_AstralThrowingStar` | user image | 29 cm, 15,800 | purple and gold | For no class, just to have (user) |
  | `SM_AstralThrowingKnife` | user image | 35 cm, 4,300, points to +X like the arrow | red | The Assassin's left click: Mesh in `BP_WeaponProjectile_ThrowingKnife`, scale 1 (user approved, 2026-12-25; it was `SM_Arrow_01` at scale 3). Hit size and speed unchanged. NOT seen in game |
  | `SM_AstralSpellbook` | user image | 17 x 25 cm, 85,400 | blue | Replaced on her by the open and closed books below, kept. Covers, spine and ornaments all chrome; only the starseed star and the pages are nebula (user, 2026-12-25; the first version had nebula behind the ornaments and "looks off"). Small figures became leaves and birds. User may touch up this model |
  | `SM_AstralWristBow` | own design, no image | 40 cm wide, 22,800 | blue, yellow wisps | On the Crossbowman, strapped to the left forearm. Doesn't fold, string doesn't move |
  | `SM_AstralGravityOrb` | own design, no image | 31 cm, 14,200 | violet | Battle Mage alternative. One mesh: rings spinning on their own needs separate meshes and Blueprint work |
  New sockets on `SKM_Quinn`: `Crossbowman_WristBow` (lowerarm_l), `Battlemage_Book` and `Battlemage_Orb` (hand_l, floating above the open left palm).
  - `Wpn_Crossbowman_Base` > Ranged Slot: Weapon Mesh `SM_AstralWristBow`, Draw and Holster Socket `Crossbowman_WristBow` (always worn). Old: None, `Crossbowman_M1_Draw`, `Crossbowman_M1_Holster`.
  - **Spellbook, open when drawn and closed when holstered** (user, 2026-12-25, with four reference pictures). Chrome cover and nebula stars, two page styles, user is leaning toward off-white and hasn't decided:
    `SM_AstralSpellbook_Closed` / `_Open` (nebula pages, chrome runes) and `SM_AstralSpellbook_Closed_Paper` / `_Open_Paper` (off-white pages, nebula runes). 20 x 25 cm closed, 39 cm wide open.
    Off-white is a third material, the only exception to the two-material rule: `MI_Paper` (`Content/Materials/Weapon_Materials/Paper`; Paper Color, Glow). Runes are own shapes, modeled as thin geometry.
    Nanite is OFF on the two open books on purpose (it swallows the thin runes).
    New sockets on `SKM_Quinn`: `Battlemage_Book_Open` (hand_l: upright above the palm, pages toward the player) and `Battlemage_Book_Holster` (pelvis, left hip, for the closed book).
    Switch between open and closed (C++ built 2026-12-25, user approved. Seen in game: closed book at the hip, open book in the hand; user: hip position "is fine i think". open book: see the book idle below): attack slots have an optional **Holstered Mesh** (`PathfinderTypes.h`, `WeaponBase.h/.cpp`: Set Slots In Hand
    swaps it on Draw / Holster; empty = no change). `Wpn_Battlemage_Base`, both slots: Holstered Mesh `SM_AstralSpellbook_Closed_Paper`, Holster Socket and Off Hand Holster Socket `Battlemage_Book_Holster` (both were None).
    `BP_Battlemage_WeaponBase` shows the book through **Set Off Hand Meshes** (same component for both slots), so its **Off Hand** sockets count, and BOTH slots need an Off Hand Draw Socket: the melee slot had
    none, which hid the book since the off-hand change. Fixed in the table 2026-12-25 (Off Hand Draw Socket `Battlemage_Book_Open` in both slots; it was `Battlemage_Draw` / None).
  - **Book idle** (user approved 2026-12-25, not judged by the user yet): `Content/Animations/Classes/Battlemage/AS_Battlemage_Book_Idle`, 8 s loop on `SK_Mannequin`, left palm up, right hand relaxed. Made with
    `SourceArt/Scripts/Animations/book_idle.py` (uses the IK solver in `hammer_anim.py`; it prints the socket values that fit the pose). `Battlemage_Book_Open` was refitted to this pose, so in any other pose (a melee swing) the open
    book still hangs wrong. Played by `ABP_Battlemage_Layers` (same folder, made 2026-12-25, user approved; seen in game 2026-12-25: idle and run hold the book well. Melee swings the left arm down, so the book hangs upside down at her knee),
    set as Linked Anim Layer Class on `BP_Battlemage_WeaponBase` (was None). A copy of `ABP_ClassLayersBase`, not a child: while the book is drawn, Idle Layer blends to the book idle and Run Layer keeps the left arm
    (from `clavicle_l`) in the pose, about 0.25 s fade. Book away = the normal idle and run. Jumping puts the weapon away on purpose, and there will be no aerial combat (user, 2026-12-25), so no book pose is needed in the air.
    **Attacks with the book** (user approved 2026-12-25; seen in game the same day: cast, combo and book arm all work, no visible sliding): `AM_Battlemage_Cast` (ranged, second half of `AS_Attack_01_01`) and a 3-hit melee combo `AM_Battlemage_Melee_01` to `_03`
    (`AS_Combo_Attack_01_01`, `AS_Combo_Attack_05_01`, `AS_Skill_05`), same folder, set in `Wpn_Battlemage_Base` (melee Combo Count 1 -> 3; the old montage `AM_Combo_Attack_01_01_Battlemage` is kept, unused).
    They play in two new slots, `BattlemageCast` and `BattlemageMelee`, inside `ABP_Battlemage_Layers` UNDER the book arm, so skills and dashes (DefaultSlot in `ABP_PlayerCharacter`) still use both arms.
    That needs Use Main Instance Montage Evaluation Data on the layer (on). While running the cast only moves the upper body (`spine_01`). `SK_Mannequin` got the Mage pack skeleton as a compatible skeleton.
    Montage length can't be changed through MCP, so hits end early with Blend Out Trigger Time (0.55 / 0.60 / 0.40 = 0.70 / 0.65 / 0.85 s).
    Notifies to place by hand (60 fps frames, corrected from the user's video; all three placed by the user; hit 2's Combo Window starts at 30): Weapon Burst 11 / 15 / 23 (now about frame 6, before the hand swings), Combo Window 21 to 39 / 24 to 39 / 33 to 51.
    Hit 2 has its own animation since 2026-12-25 (user approved): `AS_Battlemage_Melee_02`. User rule for it: the LEFT foot steps forward and the character moves with it. The pack clip leads with the right foot and then freezes,
    so the legs are mirrored, the hips turn less, and the freeze is cut. Left foot lands at 0.27 s with the strike, then the right foot catches up. Root motion on, 72 cm forward (57 cm with the strike). Second version, not seen in game yet
    (the first one kept the right foot in front; user rejected it). Made with `SourceArt/Scripts/Animations/melee_step.py`, which reads the pack clip straight from its .uasset (no FBX export needed). `DRIVE` sets the distance, `TIME` the speed.
    User OK 2026-12-25: hits 2 and 3 end sooner (were 0.90 / 1.10 s, she froze in the end pose) and the cast blends in over 0.03 s (was 0.08, the hand was late for the orb). To check in game.
    Her row has Damage 0 in both slots.
    Importing an animation FBX through MCP: Skeletal Mesh Tools import_file into `/Temp/...` with import_animations, then duplicate the animation into `/Game`. The extra mesh stays in `/Temp` and disappears when Unreal closes.
    **Own casts and book put-away, built 2026-12-28** (playtested: "its good", user), made by `SourceArt/Scripts/Animations/battlemage_book.py`: `AM_Battlemage_Ranged_01` (off the page, outward) and `_Ranged_02` (palm) take turns, Release Shot at frame 12, about 0.16 s after the click
    (the old `AM_Battlemage_Cast` had no forward throw at all; kept, unused). The bolt now leaves the right hand: ranged Draw Socket `hand_r` (was `Battlemage_Book_Open`; the book itself uses the Off Hand sockets). `AM_Battlemage_Holster`: Fold Weapon at frame 15, then the book glides to the hip (0.16 s).
    All three play in the `UpperBody` slot. The three swings got Cancel Windows (from frame 25 / 33 / 35 to the end); Weapon Bursts untouched. Old values: ranged Attack Montage `AM_Battlemage_Cast`, Combo Count 0, no Holster Montage.
  - `Wpn_Battlemage_Base` > both slots now: Weapon Mesh `SM_AstralSpellbook_Open_Paper`, Draw Socket `Battlemage_Book_Open`. First version: `SM_AstralSpellbook`, `Battlemage_Book`. Old: None, `Battlemage_Draw`. For the orb: Weapon Mesh `SM_AstralGravityOrb` and Off Hand Draw Socket `Battlemage_Orb` in both slots.
- **Where the weapon effects are** (sorted by class 2026-12-28, user's request): `Content/VFX/Weapons/Paladin`, `Darkknight`, `Monk` = only that class uses it. `Shared` = hits, crits, trails, aura and their materials.
  `Old_Versions` = nothing uses them, kept to go back to. A new class folder is made with its first effect. Move files only inside Unreal, then change `SourceArt/Textures/VFX/fx_paths.py` and `notifies.json`. Notes below may still say just `Content/VFX/Weapons`.
- **VFX pass: started 2026-12-25** (user; it was planned for after all weapon models, but the Warrior, Paladin and Deadeye weapons are still undecided). The flames and glow seen in the reference images become a Niagara
  aura on every weapon. Parts 1 and 2 are built (below). Idea for the Monk, not built: small flicker when
  idle, full flames when fighting, bigger during Enlightenment. Watch out: red = enemy danger, purple = champions, gold = chests, white = health shards in the level design colors.
  - **Part 1, built 2026-12-25. The sword trail was seen in game, user: "looks good".** Own effects, because the asset packs don't match the theme (user). In `Content/VFX/Weapons`: `NS_Astral_Trail` (red nebula arc with star specks, as
    long as the blade), `NS_Astral_Hit` and `NS_Astral_Hit_Crit` (starseed star flash with wisps), materials `M_FX_NebulaTrail`, `M_FX_NebulaSprite`, textures `T_FX_*`. Set in `DT_WeaponDataCPP` row `Wpn_Rogue_Common_IronRevolver`,
    Melee Slot: Trail FX. The two star hits are no longer used (kept): too small in game and hidden behind her body. Replaced by the bursts below.
  - **Hit bursts, flat first version, 2026-12-25** (seen in game, user: "the impact fx look flat"; replaced by the 3D version below, kept) (user's idea, from a picture of a purple spike burst). User rule: **normal hits are white, critical hits have the color of the weapon's nebula.**
    `NS_Hit_Burst` (white, 0.24 s) and `NS_Astral_CritBurst` (bigger, nebula color, starseed star in the middle, wisps, 0.3 s). Which weapons: normal hit in Impact FX of both slots of all 12, crit in Critical Impact FX of the Rogue's sword and pistol
    (`Wpn_Rogue_Common_IronRevolver`). Since Part 2 every weapon has it. The star is there because the Wizard and Warrior nebula are white / silver. Pistol: Impact FX Scale 0.6.
    Made with material `M_FX_Spike` and texture `T_FX_Spike`. Drawn 120 cm closer to the camera, so the player's body doesn't hide it. White spikes have a gray edge, or they vanish on bright floors.
    The orange crit flash on the enemy's body is older and separate: Critical Flash Color in the Hit Feedback component. The user likes it.
    To undo: Impact FX and Critical Impact FX back to None.
  - **Hit bursts in 3D, built 2026-12-25, in use** (user: "looks good"; crowds and performance not tested)**:** `NS_Hit_Burst_3D` and `NS_Astral_CritBurst_3D`, on the same weapons as the flat ones (to go back: pick the names without `_3D`).
    Layers: blinding short flash that blooms, 3D crystal needles (`SM_FX_Spike`), tilted shockwave ring (`SM_FX_Ring`, crits two), tumbling chips that fall (`SM_FX_Shard`), fine sparks, nebula mist 0.04 s later. Crits also the
    starseed star and a short light on enemy and floor (no shadows). Material `M_FX_HitMesh` gives every facet its own shade; its CameraOffset (110 cm) keeps the shapes in front of the player. Needles lean toward the attacker (the effect's +X).
    What the pack `Content/SlashHitVFX` taught (user imported it as a reference: NS_Hit_Sword, _Stick, _Fist): no 3D shapes there, the depth comes from many layers with different lifetimes, very bright flashes, about 100 tiny sparks that slow down,
    and late smoke. Nothing from the pack is used in these effects.
  - To tune it: open the effect > User Parameters. Trail: Color, BladeLength (84 cm), TrailLife (0.24 s), SparkRate. Hits: Color, Size. Brightness and how solid it looks: BodyOpacity, WispGlow, EdgeGlow, StarGlow in the materials.
  - **Part 2: weapon colors and aura, built 2026-12-25** (user approved the plan). Tested in Play In Editor with the Rogue only (sword drawn, swung, holstered). Other classes, Monk fists, crits per color and performance: NOT tested.
    Two new fields in every attack slot (`PathfinderTypes.h`), category Feedback: **FX Color** (alpha 0 = effects keep their own color) and **Aura FX**. FX Color goes to the user parameter `Color` of Critical Impact FX, Trail, Tracer, Muzzle and Aura.
    Impact FX never gets it, so normal hits stay white. All rows in `DT_WeaponDataCPP` are filled in: red Rogue / Assassin / Daredevil, silver Warrior, green Ranger / Deadeye (first guess, no model) / Crossbowman's dagger, white Wizard,
    gold Paladin, purple Dark Knight, teal Monk, blue Battle Mage / Crossbowman's wrist bow. Every weapon now has `NS_Astral_CritBurst_3D`; every weapon that swings has `NS_Astral_Trail` (replaced the Ranger dagger's FountainLightweight).
    Trails measure the blade (HiltSocket to TrailSocket, at most 130 cm) and turn themselves along it (`BeginWeaponTrail`). They only show where the swing montage has a Weapon Trail notify: Rogue 3 of 3, the shared `AM_Ranger_Melee_01` 1.
    Aura: `AWeaponBase::UpdateAuras`, called by Set Slots In Hand. On while that slot is in the hand, fades out when holstered. `NS_Astral_Aura` is born on the nebula parts of the mesh it is attached to (StaticMeshLocation, Triangle Sampling Mode Random
    (Section Filter), material slot 0). So on a new weapon model: `M_Nebula` must be material slot 0, and turn on **Allow CPU Access** and **Support Uniformly Distributed Sampling** (done on the 12 models in use). `NS_Astral_Aura_Fists` sits on the Monk's fist sockets.
    **Second version, 2026-12-25** (user, after playing: crits missing, normal hits hardly visible, "a lot more" aura, rather too much than too little for now). Aura: four layers (Glow, Shroud, Flames, Specks) that cover the nebula parts.
    Hits: 1.5 times bigger, last longer, dark smoke behind them for a moment so white shows on a bright floor. Seen in the user's own play test 2026-12-25: "everything else is fine", only the crit had to be about 30% smaller, so `NS_Astral_CritBurst_3D` > User Parameters > Size is 0.7 (all weapons).
    Cause of the missing crits: the effects were stored half compiled, which only shows after Unreal restarts. See `run_in_unreal.py` (settle step) for the fix and the restart test. The older flat effects (`NS_Hit_Burst`, `NS_Astral_CritBurst`, `NS_Astral_Hit`, `NS_Astral_Hit_Crit`) may still have it; nothing uses them.
    **Radiant hits, built 2026-12-25, NOT in use anymore** (user: "i dont really like it actually"; replaced by the pack hits below. Before that: user approved the plan after a mockup: "that looks a lot better"; the 3D hits were "not up to par" next to the asset pack: flat, one color). `NS_Hit_Radiant` (white > pale ice blue >
    gray-blue) and `NS_Astral_Crit_Radiant` (starseed star, color from FX Color). Material `M_FX_Radiant` turns heat into white > light > main > deep, all worked out from that ONE color. The burst is an animated picture, `T_FX_Radiant` (16 frames, made by
    `make_fx_radiant.py`: red = burst, green = energy ring, blue = wisps). Our own work. Checked in slow motion after a fresh load from disk; the new size NOT seen in a real fight yet.
    Size: User Parameters > Size, 0.16 normal and 0.15 crit (user, 2026-12-25: "shrink about 80%"; was 0.82 / 0.74). Sparks and embers follow Size too. Open: white (Wizard) and silver (Warrior) crits look almost like normal hits. To go back: Impact FX `NS_Hit_Burst_3D`, Critical Impact FX `NS_Astral_CritBurst_3D`.
    **Pack hits, built 2026-12-25, in use on all 12 weapons** (user decision: recolor the pack's `NS_Hit_Sword` instead of our own hit; this replaces "the pack is reference only" for hits). `NS_Hit_Pack` (white) and `NS_Crit_Pack` (FX Color), copies in
    `Content/VFX/Weapons`; the original in `Content/SlashHitVFX/NS` is unchanged. They use the pack's materials, so `Content/SlashHitVFX` must stay in the project and in Git. No starseed star. What differs from the original: each layer's color is worked out
    from User Parameters > Color (instead of the pack's ColorHue, which does nothing here), the pack's sound is off (AudioOn), and the size follows the table's Impact FX Scale (the pack ignores it).
    Size: User Parameters > _Size (1.05 normal, 1.5 crit = the pack's own size). Checked in slow motion after a fresh load; NOT seen in a real fight yet. Open: Wizard (white) and Warrior (silver) crits differ from normal hits mostly by size.
    To go back: `NS_Hit_Radiant` / `NS_Astral_Crit_Radiant`, or `NS_Hit_Burst_3D` / `NS_Astral_CritBurst_3D`. Lesson: about 45 Niagara changes in one MCP call ran Unreal out of memory (16 GB PC) and crashed it. At most 6 per call, then save.
    To tune: open the effect > User Parameters > Amount, Size, Brightness. To turn one off: Aura FX back to None. The Rogue's pistol has no aura (no nebula on that model).
    Watch out with MCP: Data Table Tools set_rows on ONE field inside a slot resets the slot's other fields. Always send the whole slot and compare all rows before saving. After reloading an effect, wait until it is compiled (about 30 s) before judging it.
  - Source: `SourceArt/Textures/VFX` (`make_fx_textures.py`, `make_fx_meshes.py` and the `.obj` files, `build_effects.py`, `effects.json`, `run_in_unreal.py`, the `.hlsl` files hold the material code). Building effects through MCP, what went wrong:
    never set InterpolatedSpawnMode from a script (crashed the editor twice), and don't rebuild an effect while it is open or playing. A freshly built or duplicated effect may refuse to start until it is loaded again from its
    saved file (log: "Error initializing data interfaces"), or ignore its size, color and camera offset (small white shapes; this also hit the star in `NS_Astral_Hit`). Fix, always do it after building: the four steps at the top
    of `run_in_unreal.py` (save, reload from the saved file with `fx.ForceCompileOnLoad 1`, check, save). To see a hit in slow motion while Unreal is in the background: empty level, World Settings > Max Undilated Frame Time 0.009, Simulate. If an effect ever doesn't show: restart Unreal, or open it, press Compile and save.
- **Animation tuning gets its own session** (user, 2026-12-25). The Battle Mage's attacks are "fine for now".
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

## Astral Chakrams (built 2026-12-28, Crossbowman, playtested: "feels good", user)

- Left click: discus throw, right and left hand in turn. The chakram cuts through enemies for 20 m, turns around at the end or at a wall and flies back to the hand, through walls. One hit out, one hit back, 55 each. That hand is empty until it's back.
  A melee swing, or another throw from that hand, puts it back right away and the return hit is lost.
- Right click: four attacks from the user's Elden Ring clip (cirque): chop from the right, sweep back with both, chop from the left, full spin into an overhead chop. 90 damage; the spin 0.6 and its chop 1.2 of that.
- User on the first version: "too stiff, the arms are too close to the body, the legs dont extend out either". Fixed in `crossbowman_chakrams.py`: every body part chases its pose on its own spring (hips, chest, arms, wrists), arms reach from the shoulders, long lunges, the hips sink until the back leg is nearly straight. Reuse this for the next hand-made attacks.
- C++: `Return To Owner`, `Turn Slowdown`, `Spin Speed` on `WeaponProjectile`; `WeaponBase` hides the thrown mesh (Thrown weapons), and one weapon per hand for both clicks now also attaches the off hand. Speed goes up with attack speed.
- Unreal: `BP_WeaponProjectile_Chakram` (Speed 3800, pierce, Hit Radius 18, Target Radius 50, spin 1440). `BP_Crossbowman_WeaponBase`: components `Right Chakram`, `Left Chakram` (no collision), One Weapon In Hand off. Sockets on `SKM_Quinn`: `Crossbowman_Chakram_R_Draw` / `_L_Draw` (hands), `_R_Holster` / `_L_Holster` (spine_05, crossed on the back).
- `Wpn_Crossbowman_Base`, old values: ranged Damage 105, no montage, Trace Range 0, `BP_WeaponProjectile_CrossbowBolt`, mesh `SM_AstralWristBow`, both sockets `Crossbowman_WristBow`, blue FX Color, no trail; melee Damage 80, `AM_Ranger_Melee_01`, `SM_AstralRangerDagger`, `Crossbowman_M2_Draw` / `_Holster`. Name was "Crossbow".
- Put-away (built 2026-12-28, playtested: "everything passes", user): `AM_Crossbowman_Holster`, 1.25 s. She sweeps both rings out and up and flicks them back over her shoulders; they glide onto her back by themselves, because her hands can't reach the holsters. Holster Montage in both slots. Made by `SourceArt/Scripts/Animations/crossbowman_holster.py`.
  C++: the `Holster Weapon` notify has `Glide Time` (0 = snap, the default; here 0.2) and `Glide Arc` (22 cm, bends the path out behind her). `WeaponBase::NotifyHolsterPoint`, Tick / Stop Holster Glide. Works for any weapon. `notifies.json`: `"holster": [frame, glide s, arc cm]`.
- Open: her made skills (Secondary (E) not made yet) still shoot bolts, no attack sounds. Wrist bow and bolt stay in the project unused by her left click.

## Astral War Fan (built 2026-12-28, Deadeye, playtested: "look and feels good for now", user)

- The fan without the handle, `SM_AstralWarFan_NoHandle` (user: "i wanted the fan without the handle bar"), held at the star. `SM_AstralWarFan` (with handle) stays in `Weapons`, unused.
- Left click: throws three blades that fly together (`SM_AstralFanBlades`, one hit, 120 damage, stops on the first enemy, 40 m), backhand and forehand in turn. The fan stays in the hand.
- Right click: four attacks from the user's clip, 100 damage: two sweeps, spin into a slam (1.2), then the fan grows to double size for two big sweeps (0.8 and 1.2). Only the very last sweep pushes normal enemies back (user: "i want the final attack to push back normal enemies").
- C++: `AnimNotifyState_WeaponSize` ("Weapon Size" bar: Size, Grow Time, Shrink Time; shrinks back by itself when the attack is cut short; hits reach further while big), `Knockback Multiplier` on the hit bar (0 = no push, 1 = the table's Knockback). Both work for every weapon.
- `notifies.json`: `size` entry, and a fifth number in a hit entry = push multiplier.
- Unreal: `BP_Deadeye_WeaponBase` has one component, `War Fan` (was `Shotgun`), for both clicks. `BP_WeaponProjectile_FanBlade` (Speed 7000, Hit Radius 12, Target Radius 40). `NS_Astral_FanBladeTrail` = the shared trail, 18 cm wide. Sockets on `SKM_Quinn`: `Deadeye_Fan_Draw` (hand_r), `Deadeye_Fan_Holster` (spine_05, open across the back, not used any more).
- Folded shut while holstered (user, 2026-12-28): `SM_AstralWarFan_Closed` (53 cm, 21,800 triangles, thick neck into the circle, no collar (user, 2026-12-28), made from the open fan by `SourceArt/Scripts/Weapons/astral_fan_closed.py`) is the row's Holstered Mesh in both slots. Holster Socket `Deadeye_Fan_Thigh` (thigh_r, tip down). Second option: `Deadeye_Fan_Hip` (pelvis, left hip, tip back). Thigh tested in game: "test went well" (user).
- `Wpn_Deadeye_Base`, old values: name "Flintlock"; ranged no montage, `BP_WeaponProjectile_Bullet`, Combo Count 1, no trail or aura; melee Area Burst, `AM_Combo_Attack_01_01_Battlemage`, Burst Radius 500, Burst Angle 70, Knockback 10, Combo Count 1; both slots `SM_AstralShotgun`, `Deadeye_M1_Draw` / `Deadeye_M1_Holster`, green FX Color.
- Scripts: `SourceArt/Scripts/Animations/deadeye_fan.py` (moves, uses the engine in `crossbowman_chakrams.py`), `SourceArt/Scripts/Weapons/astral_fan_blades.py`.
- Put-away (built 2026-12-28, playtested: "looks and feels good", user): `AM_Deadeye_Holster`, 1.2 s, she flicks the fan shut and slides it onto the thigh. Holster Montage in both slots. Made by `SourceArt/Scripts/Animations/deadeye_holster.py` (palm_anim.py with springs).
  C++: notify `Fold Weapon` (`AnimNotify_FoldWeapon`, `WeaponBase::NotifyFoldPoint`): the weapon shows its Holstered Mesh while still in the hand, and opens again if the put-away is cut short. Works for any weapon with a Holstered Mesh. `notifies.json`: `fold`.
  `BP_Deadeye_WeaponBase` Holster Montage was the bow's `AM_Ranger_Holster_Ranged`, cleared 2026-12-28.
- Open: her skills are still the sniper kit, no attack sounds.

## Astral Shotgun (built 2026-12-28, not used)

- Replaced by the war fan the same day (user), kept as a model. Not on `Wpn_Deadeye_Base` any more.
- `SM_AstralShotgun`, from the user's picture, nebula GREEN instead of the picture's purple (user). 100 cm long, 61,000 triangles, slot 0 `M_Nebula`, slot 1 `M_Chrome`, `SOCKET_Muzzle` in front of the upper barrel. Pivot in the grip, barrel +X, up +Z (like the pistol).
- User's choices: option B, the stock is nebula under chrome wraps (option A = all chrome: `ARGS ['stock=chrome']`); the chrome ring with the flower metalwork sits at the base of the barrel, not further forward as in the picture.
- Source: `SourceArt/Scripts/Weapons/astral_shotgun.py` (run inside Blender), `weapon_studio.py` = preview lights and cameras for any weapon.
- In Unreal: `Deadeye_Weapon/SM_AstralShotgun`, `MI_Nebula_AstralShotgun` (child of `MI_Nebula_Ranger`, Tiling 1.3), shared `MI_Chrome`, Allow CPU Access + Support Uniformly Distributed Sampling on.
- New sockets on `SKM_Quinn`: `Deadeye_M1_Draw` (hand_r, same spot as the Daredevil's right pistol) and `Deadeye_M1_Holster` (spine_05, across the back, stock over the right shoulder). Checked on her standing body in Blender, NOT seen in game.
- `Wpn_Deadeye_Base` had, in both slots: Weapon Mesh and those two sockets. Old values: Weapon Mesh None (it showed `scifi_gun_2`), ranged `Deadeye_M1_Draw_Socket` / `Deadeye_M1_Holster_Socket` (empty spots on the left hand and left thigh), melee None.

## Astral Pistol (built 2026-12-27, on the Daredevil and the Rogue)

- `SourceArt/Weapons/SM_AstralPistol.blend` + `.fbx`: 33 cm long, 20 cm tall, 30,800 triangles, slot 0 `M_Nebula`, slot 1 `M_Chrome`, `SOCKET_Muzzle` in front of the barrel.
  Pivot in the middle of the grip, barrel along +X, up +Z. One model, made for the Daredevil (two, one per hand); the Rogue can use the same one.
- Starseed logo: chrome star on the slide, both sides (Claude's choice, the picture has none; waiting for the user's verdict).
- About 90 very thin triangles are left around the engraving, so Unreal may show the "nearly zero tangents" warning on import (harmless, no normal map).
- In Unreal: `Daredevil_Weapon/SM_AstralPistol`, own `MI_Nebula_AstralPistol` (copy of the greatsword's red), shared `MI_Chrome`, Allow CPU Access + Support Uniformly Distributed Sampling on.
- New sockets on `SKM_Quinn`: `Daredevil_M1_Draw_R` / `_L` (hands), `Daredevil_M1_Holster_R` / `_L` (thighs, barrel down). Checked on her hand bones in Blender, not in a pose in game.
- `Wpn_Daredevil_Base` > Ranged Slot, old values: Weapon Mesh None, Draw Socket `hand_R_Weapon`, Holster Socket `Daredevil_R_Holster`, Off Hand Draw Socket `hand_L_Weapon`, Off Hand Holster Socket `Daredevil_L_Holster`.
- Daredevil checked in game: "looks perfect, placement is correct" (user, 2026-12-27). She has no shooting montage yet. Logo on the slide: no objection.
- Rogue: same pistol in the left hand (user, 2026-12-27), new sockets `Rogue_M1_Draw_L` / `Rogue_M1_Holster_L` (same spots as the Daredevil's left ones). NOT seen in game yet. Old values: Weapon Mesh None, `hand_L_Weapon`, `thigh_l_pistolholster`.

Brief it was built from:

User, 2026-12-26: the Rogue and Daredevil ranged weapons were never designed; use this picture as the reference for now: `SourceArt/Weapons/References/AstralPistol_Reference.png`.
For both classes this replaces the older idea in the table above (astral projectiles instead of guns). Damage and hitscan stay as they are.

- Shape: heavy semi-automatic pistol. Long angular slide, three slanted vents near the muzzle, four grip slots at the back, front and rear sights, hammer, square trigger guard, flared base plate.
- Chrome: frame, trigger and guard, sights, hammer, the angled bands over the slide, base plate, engraved swirls on the frame, raised filigree over the grip.
- Nebula (red, the Rogue color): slide, barrel, under-barrel, the grip panels behind the filigree. Two-material rule as on the other weapons. The picture's frame, text and smoke are not part of the model.
- Rogue: one pistol. Daredevil: two (off hand = copy of Weapon Mesh). Needs a Muzzle socket. Rows `Wpn_Rogue_Common_IronRevolver` and `Wpn_Daredevil_Base`, Ranged Slot.
- To ask: same pistol for both, or a variant for the Daredevil; and where the starseed logo goes (the picture has none).
