// PathfinderTypes.h
// Core gameplay data types shared by C++ and Blueprints.
// Replaces the Blueprint assets: E_Classes + E_WeaponClass (merged), E_AttackDelivery,
// S_AttackSlot, S_PassiveRef, S_WeaponData, S_ClassDefinition, E_Subclasses.
// Also holds the class-kit / skill types (ESubclass, ESkillSlot, ESkillStat, FSkillModifier, FSkillDefinition, FClassKit).
// DisplayName metadata matches the old Blueprint field names so pins read the same in the editor.
//
// Drop into: Source/PathfinderOtherEarth/Items/PathfinderTypes.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ItemDefinition.h" // EItemRarity. If ItemDefinition.h is in a subfolder, change this path (e.g. "Inventory/ItemDefinition.h").
#include "Stats/PathfinderStatTypes.h" // EModifierMode (skill modifiers)
#include "PathfinderTypes.generated.h"

class UAnimMontage;
class USoundBase;
class UNiagaraSystem;
class UStaticMesh;
class UTexture2D;
class AWeaponBase;
class UClassPassive;
class USkillBase;

// ---------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------

/** Playable classes. One enum for both the character's class and a weapon's owner class. */
UENUM(BlueprintType)
enum class ECharacterClass : uint8
{
	None      UMETA(DisplayName = "None"),
	Rogue     UMETA(DisplayName = "Rogue"),
	Ranger    UMETA(DisplayName = "Ranger"),
	Wizard    UMETA(DisplayName = "Wizard"),
	Warrior   UMETA(DisplayName = "Warrior")   // renamed from Swordsman (CoreRedirect in DefaultEngine.ini keeps old data)
};

/**
 * How an attack slot delivers its hit. New values go at the END (saved rows store the number).
 *   Projectile : spawns the slot's Projectile Class (a Weapon Projectile child) from the Muzzle socket
 *   Hitscan    : instant line trace from the crosshair (Ranged Linetrace and damage), e.g. the Rogue's pistol
 *   AreaBurst  : instant cone / circle in front of the character (Burst Radius, Burst Angle), fired by a
 *                "Weapon Burst" notify in the attack montage, e.g. the Battle Mage's melee spell
 *   Strike     : lightning from the sky on the enemy nearest the crosshair (Trace Range = how far), after a short
 *                warning (Strike Delay on the weapon), hitting every enemy within Burst Radius. e.g. the Paladin's M1
 */
UENUM(BlueprintType)
enum class EAttackDelivery : uint8
{
	Projectile  UMETA(DisplayName = "Projectile"),
	WeaponSweep UMETA(DisplayName = "WeaponSweep"),
	AreaBurst   UMETA(DisplayName = "AreaBurst"),
	Hitscan     UMETA(DisplayName = "Hitscan"),
	Strike      UMETA(DisplayName = "Strike")
};

/** Subclass picked at the start of stage 3. Temporary: lasts one run. Replaces the Blueprint enum E_Subclasses. */
UENUM(BlueprintType)
enum class ESubclass : uint8
{
	None        UMETA(DisplayName = "None"),
	Daredevil   UMETA(DisplayName = "Daredevil"),
	Assassin    UMETA(DisplayName = "Assassin"),
	Crossbowman UMETA(DisplayName = "Crossbowman"),
	Deadeye     UMETA(DisplayName = "Deadeye"),
	BattleMage  UMETA(DisplayName = "Battle Mage"),
	Monk        UMETA(DisplayName = "Monk"),
	Paladin     UMETA(DisplayName = "Paladin"),
	DarkKnight  UMETA(DisplayName = "Dark Knight")
};

/**
 * What a melee hit or trail follows. Main Hand = the slot's mesh from Set Weapon Meshes, Off Hand = the slot's mesh
 * from Set Off Hand Meshes (dual wield; fists for the Monk). Right / Left Foot = the character's own leg, for kicks,
 * on any class. Used by the hit detection / Weapon Trail notifies. New values go at the END, so saved montages keep theirs.
 */
UENUM(BlueprintType)
enum class EWeaponHand : uint8
{
	MainHand  UMETA(DisplayName = "Main Hand"),
	OffHand   UMETA(DisplayName = "Off Hand"),
	BothHands UMETA(DisplayName = "Both Hands"),
	RightFoot UMETA(DisplayName = "Right Foot"),
	LeftFoot  UMETA(DisplayName = "Left Foot")
};

// ---------------------------------------------------------------------------
// Attack slot (one for ranged, one for melee on every weapon)
// ---------------------------------------------------------------------------

USTRUCT(BlueprintType)
struct FAttackSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	EAttackDelivery Delivery = EAttackDelivery::Projectile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float Damage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Attack Speed"))
	float AttackSpeed = 0.f;

	/** Soft refs: loaded on equip by Set Attack Slots. Index 0 = ranged montage; melee uses one per combo hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Attack Montage"))
	TArray<TSoftObjectPtr<UAnimMontage>> AttackMontage;

	/**
	 * Put-away animation of THIS slot's weapon (UpperBody slot, with a "Holster Weapon" notify where it reaches its
	 * holster). Played when this weapon is the one in the hand. Loaded on equip.
	 * Empty = the weapon Blueprint's Holster Montage, except a melee weapon that swaps with a ranged one
	 * (One Weapon In Hand): that one is put away instantly, so it never plays the ranged weapon's animation.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Holster Montage"))
	TSoftObjectPtr<UAnimMontage> HolsterMontage;

	/** Hitscan: trace length. Projectile: max travel distance (0 = the projectile Blueprint's Default Range). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Trace Range"))
	float TraceRange = 0.f;

	/** Projectile delivery: a Weapon Projectile child (e.g. BP_WeaponProjectile_Arrow). Loaded on equip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Projectile Class"))
	TSoftClassPtr<AActor> ProjectileClass;

	/** AreaBurst: how far the burst reaches from the character's center. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Burst Radius", Units = "cm"))
	float BurstRadius = 0.f;

	/** AreaBurst: full width of the cone in front of the character (90 = 45 each side). 0 or 360 = a full circle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Burst Angle", Units = "deg", ClampMin = "0.0", ClampMax = "360.0"))
	float BurstAngle = 0.f;

	/** Projectile hits: knockback force (0 = none). Elites / bosses resist via their Status Effect component. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float Knockback = 0.f;

	/**
	 * Poise damage per hit (enemy Hit Reaction component). When an enemy's poise runs out it staggers.
	 * Heavy weapons high (greatsword ~40), fast light ones low (bow ~8). 0 = the enemy's Default Poise Damage.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Stagger Power", ClampMin = "0.0"))
	float StaggerPower = 0.f;

	/**
	 * Hitstop: seconds the hit freezes the action (needs a Hit Feedback component on the target).
	 * Melee freezes the attacker and the target; ranged freezes only the target.
	 * 0 = melee uses the weapon's Default Melee Hitstop (0.06), ranged has none. Heavy hits ~0.1, light ~0.04,
	 * a ranged "tick" ~0.02. Crits and kills freeze a little longer (target's Hit Feedback settings).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Hitstop", ClampMin = "0.0", ClampMax = "0.5", Units = "s"))
	float Hitstop = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Attack Sound"))
	TSoftObjectPtr<USoundBase> AttackSound;

	/**
	 * Plays on the enemy when this attack hits it (melee swing, hitscan and projectiles). Loaded on equip.
	 * Best practice: a MetaSound or Sound Cue with a few random variations and slight random pitch, plus a
	 * Sound Concurrency limit so many hits in one frame (piercing waves) don't stack into one loud blast.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Impact Sound"))
	TSoftObjectPtr<USoundBase> ImpactSound;

	/** Plays instead of Impact Sound on a critical hit. Empty = Impact Sound. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Critical Impact Sound"))
	TSoftObjectPtr<USoundBase> CriticalImpactSound;

	/**
	 * Niagara effect spawned on the enemy where this attack hits (sparks, slash, burst). Loaded on equip,
	 * spawned from Niagara's component pool, so frequent hits stay cheap. Faces back toward the attacker.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Impact FX"))
	TSoftObjectPtr<UNiagaraSystem> ImpactFX;

	/** Spawned instead of Impact FX on a critical hit. Empty = Impact FX. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Critical Impact FX"))
	TSoftObjectPtr<UNiagaraSystem> CriticalImpactFX;

	/** Size of the impact effect (1 = as authored). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Impact FX Scale", ClampMin = "0.05", ClampMax = "10.0"))
	float ImpactFXScale = 1.f;

	/**
	 * Trail. Melee: a ribbon on the blade while a "Weapon Trail" notify is active in the swing montage
	 * (attached to the melee mesh's TrailSocket, or BladeTipSocket). Projectile: follows the projectile in flight
	 * and fades out where it lands.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Trail FX"))
	TSoftObjectPtr<UNiagaraSystem> TrailFX;

	/**
	 * Hitscan only: a beam / streak from the muzzle to where the shot landed, every shot. Spawned at the muzzle
	 * facing the end point; the Niagara user parameter "BeamEnd" (Vector) is set to the end point for beam effects.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Tracer FX"))
	TSoftObjectPtr<UNiagaraSystem> TracerFX;

	/**
	 * The color of this slot's weapon (its nebula). Sent to the Niagara user parameter "Color" of Critical Impact FX,
	 * Trail FX, Tracer FX, Muzzle FX and Aura FX, so all weapons share the same effects. Impact FX (normal hits) stays
	 * as authored: white for every weapon. Alpha 0 = not set, every effect keeps its own color.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "FX Color"))
	FLinearColor FXColor = FLinearColor(0.f, 0.f, 0.f, 0.f);

	/**
	 * Loops on the weapon while this slot is in the hand and fades out when it is holstered. Attached to the slot's mesh
	 * (and its off-hand mesh), so the effect can read the mesh's shape: Static Mesh data interface, Source Mode Attach
	 * Parent (the mesh needs Allow CPU Access in a packaged game). Unarmed Melee: attached to both fists instead.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Aura FX"))
	TSoftObjectPtr<UNiagaraSystem> AuraFX;

	/** Muzzle flash, spawned at the ranged mesh's "Muzzle" socket (plus Muzzle Offset) every shot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Muzzle FX"))
	TSoftObjectPtr<UNiagaraSystem> MuzzleFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback", meta = (DisplayName = "Muzzle Offset"))
	FVector MuzzleOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Combo Count"))
	int32 ComboCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals", meta = (DisplayName = "Weapon Mesh"))
	TSoftObjectPtr<UStaticMesh> WeaponMesh;

	/**
	 * Barrier gained per enemy this slot hits, as a fraction of the attacker's Max Health (0.03 = 3%).
	 * Barrier is a temporary shield that soaks damage before health (cap and fade on the Health component). 0 = none.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (DisplayName = "Barrier Per Hit", ClampMin = "0.0", ClampMax = "1.0"))
	float BarrierPerHit = 0.f;

	/** Added to the character's Crit Rate stat (fraction, 0.1 = 10%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crit", meta = (DisplayName = "Crit Rate"))
	float CritRate = 0.f;

	/** Added to the character's Crit Damage multiplier (fraction). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crit", meta = (DisplayName = "Crit damage modifier"))
	float CritDamageModifier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals", meta = (DisplayName = "Draw Socket"))
	FName DrawSocket;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals", meta = (DisplayName = "Holster Socket"))
	FName HolsterSocket;

	/**
	 * Optional: shown instead of Weapon Mesh while this slot is holstered (a closed book that opens when drawn, a folded bow).
	 * None = the weapon looks the same drawn and holstered. Needs a Weapon Mesh, which is the drawn look.
	 * Give both meshes the same sockets (Muzzle, HiltSocket...). Off hand: only used when it shows the Weapon Mesh (no Off Hand Mesh).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals", meta = (DisplayName = "Holstered Mesh"))
	TSoftObjectPtr<UStaticMesh> HolsteredMesh;

	/**
	 * What the off hand holds when it isn't a copy of the main weapon (a shield next to a hammer).
	 * None = the off hand shows the slot's Weapon Mesh too (dual daggers, dual pistols).
	 * Needs an Off Hand Draw Socket, and an off-hand mesh component in the weapon Blueprint (Set Off Hand Meshes).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals", meta = (DisplayName = "Off Hand Mesh"))
	TSoftObjectPtr<UStaticMesh> OffHandMesh;

	/**
	 * Off hand (dual daggers, dual pistols, shield): hand socket for this slot's OFF-HAND mesh (the weapon Blueprint
	 * passes it to Set Off Hand Meshes). None = this slot has nothing in the off hand, and its mesh is hidden.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals", meta = (DisplayName = "Off Hand Draw Socket"))
	FName OffHandDrawSocket;

	/** Where the off-hand mesh goes when holstered. None = it stays on the Off Hand Draw Socket. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals", meta = (DisplayName = "Off Hand Holster Socket"))
	FName OffHandHolsterSocket;

	/** Ranged slots only: crosshair image shown while this weapon is equipped. Empty = Default Crosshair Texture (BPC_WeaponManager). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|UI", meta = (DisplayName = "Crosshair Texture"))
	TObjectPtr<UTexture2D> CrosshairTexture;

	/** Ranged slots only: on-screen crosshair size in pixels (before DPI scaling). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|UI", meta = (DisplayName = "Crosshair Size"))
	FVector2D CrosshairSize = FVector2D(48.f, 48.f);
};

// ---------------------------------------------------------------------------
// Passive effect reference
// ---------------------------------------------------------------------------

USTRUCT(BlueprintType)
struct FPassiveRef
{
	GENERATED_BODY()

	/** Optional effect Blueprint for passives with unique behaviour. None = no special behaviour. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passive", meta = (DisplayName = "Effect Class"))
	TSoftClassPtr<UObject> EffectClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passive")
	float Magnitude = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passive", meta = (MultiLine = true))
	FText Description;
};

// ---------------------------------------------------------------------------
// DT_WeaponData row (Row Name = weapon ID)
// ---------------------------------------------------------------------------

USTRUCT(BlueprintType)
struct FWeaponData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (DisplayName = "Owner Class"))
	ECharacterClass OwnerClass = ECharacterClass::None;

	/**
	 * Subclass weapons only (e.g. the Deadeye's gun): which subclass this weapon belongs to.
	 * None = a base class weapon. Owner Class must still be the parent class (Deadeye -> Ranger).
	 * Subclass weapons are lent for the run by the subclass (DT_SubclassesCPP Weapon Row); they are never owned.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (DisplayName = "Owner Subclass"))
	ESubclass OwnerSubclass = ESubclass::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (DisplayName = "Display Name"))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	EItemRarity Rarity = EItemRarity::Common;

	/** Row name in DT_Recipes. None = not craftable (starter weapon). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (DisplayName = "Recipe ID"))
	FName RecipeID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (DisplayName = "PassiveEffect"))
	FPassiveRef PassiveEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (DisplayName = "Ranged Slot"))
	FAttackSlot RangedSlot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (DisplayName = "Melee Slot"))
	FAttackSlot MeleeSlot;

	/** Which weapon Blueprint EquipWeapon spawns for this row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (DisplayName = "WeaponActorClass"))
	TSubclassOf<AWeaponBase> WeaponActorClass;
};

// ---------------------------------------------------------------------------
// DT_ClassDefinitions row (Row Name = class name, e.g. "Rogue")
// ---------------------------------------------------------------------------

USTRUCT(BlueprintType)
struct FClassDefinition : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Class")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Class", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Class")
	TSoftObjectPtr<UTexture2D> Icon;

	/** Row name in DT_ClassStats. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Class")
	FName BaseStatsRow;

	/** Row name in DT_WeaponData equipped when this class has no last-used weapon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Class")
	FName StarterWeaponRow;
};

// ---------------------------------------------------------------------------
// Skills / class kit
// ---------------------------------------------------------------------------


/** The class-owned skill slots. M1 / M2 belong to the weapon, not the kit. New slots go at the END (saved data keeps its values). */
UENUM(BlueprintType)
enum class ESkillSlot : uint8
{
	Dash      UMETA(DisplayName = "Dash"),
	Basic     UMETA(DisplayName = "Basic"),
	Ultimate  UMETA(DisplayName = "Ultimate"),
	/** E key, between Basic (Q) and Ultimate (R) on the skill bar. */
	Secondary UMETA(DisplayName = "Secondary")
};

/** A skill value that accessories / shop ability cards can change. New values go at the END. */
UENUM(BlueprintType)
enum class ESkillStat : uint8
{
	Cooldown UMETA(DisplayName = "Cooldown (s)"),
	Damage   UMETA(DisplayName = "Damage"),
	Distance UMETA(DisplayName = "Distance (cm)"),
	Duration UMETA(DisplayName = "Duration (s)"),
	Radius   UMETA(DisplayName = "Radius (cm)"),
	/** Skills only (needs Skill.CanCrit). Flat 0.1 = +10% crit chance on top of the Crit Rate stat. */
	CritChance UMETA(DisplayName = "Crit Chance"),
	/** Skills only (needs Skill.CanCrit). Flat 0.25 = crit multiplier x1.5 becomes x1.75. */
	CritDamage UMETA(DisplayName = "Crit Damage"),
	/** Uses before the skill is empty. Base 1. Flat 1 = one extra charge. Charges refill one at a time. */
	Charges    UMETA(DisplayName = "Charges")
};

/**
 * One skill change granted by an accessory (same idea as FStatModifier).
 * Final value = (Base + all Flat) x (1 + all Percent). Percent is a fraction: 0.2 = +20%.
 * First copy applies BaseValue; every extra stack adds PerStackValue.
 * Examples: Dash / Distance / Percent / 0.2  -> +20% dash distance
 *           Dash / Cooldown / Flat / -0.5    -> dash cooldown 0.5 s shorter
 */
USTRUCT(BlueprintType)
struct FSkillModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Modifier")
	ESkillSlot Slot = ESkillSlot::Dash;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Modifier")
	ESkillStat Stat = ESkillStat::Distance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Modifier")
	EModifierMode Mode = EModifierMode::Percent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Modifier")
	float BaseValue = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Modifier")
	float PerStackValue = 0.f;
};

/** One row in DT_SkillsCPP. Row Name = the skill's ID (e.g. Dash_Rogue). */
USTRUCT(BlueprintType)
struct FSkillDefinition : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (MultiLine = true))
	FText Description;

	/** Shown in the skill bar slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	TSoftObjectPtr<UTexture2D> Icon;

	/** Base seconds. Skill modifiers apply first; then Cooldown Reduction (Basic/Ultimate only, never Dash). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (ClampMin = "0.0", Units = "s"))
	float Cooldown = 3.f;

	/**
	 * With 2+ charges: seconds after the skill ENDS before the next charge can be used, so two uses
	 * can't happen back to back. Ignored with one charge (the cooldown is longer anyway).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (ClampMin = "0.0", Units = "s"))
	float ChargeRecastDelay = 0.3f;

	/** The Blueprint that runs the skill (child of Skill Base, e.g. a child of Skill_Dash). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	TSubclassOf<USkillBase> SkillClass;

	/** Optional. Played by Play Skill Montage. Placeholder for now. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	TSoftObjectPtr<UAnimMontage> Montage;

	// --- Tuning (each skill uses the ones it needs; the rest are ignored) ---

	/** Base damage per hit. Damage skill modifiers apply on top. 0 = deals no damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning", meta = (ClampMin = "0.0"))
	float Damage = 0.f;

	/**
	 * How much the Attack Damage stat affects Damage. 1 = full scaling, 0.25 = a quarter, 0 = none.
	 * Damage x (1 + (Attack Damage - 1) x this). Attack Damage 1.4 with 0.25 -> x1.1.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning", meta = (ClampMin = "0.0"))
	float AttackDamageScaling = 1.f;

	/**
	 * Is this skill ALLOWED to crit? Abilities never crit by default: even when ticked, a skill only
	 * crits while the player has the Skill.CanCrit tag (granted by an accessory). Untick for skills
	 * that should never crit, even with that accessory (e.g. Marked Dagger's small hit).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning")
	bool bCanCrit = true;

	/** Skill-specific value (see each skill's header). Marked Dagger: 0.2 = marked enemy takes +20% damage. Reckoning: 0.5 = detonates 50% of stored damage. (Volley / Rain of Arrows slows now use the standard Slow from DT_StatusEffectsCPP.) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning")
	float Magnitude = 0.f;

	/** Skill-specific seconds (e.g. how long a mark lasts). Duration skill modifiers apply. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning", meta = (ClampMin = "0.0", Units = "s"))
	float EffectDuration = 0.f;

	/** Max distance for aiming / projectiles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning", meta = (ClampMin = "0.0", Units = "cm"))
	float Range = 2000.f;

	/** Projectile speed, for skills that throw or fire something. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning", meta = (ClampMin = "0.0"))
	float ProjectileSpeed = 3000.f;

	/** Area size for skills with an area / splash (e.g. Reckoning splash). Radius skill modifiers apply. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning", meta = (ClampMin = "0.0", Units = "cm"))
	float Radius = 0.f;

	/** Second skill-specific value. Reckoning: 0.25 = splash deals 25% of the detonation. Rain of Arrows: 0.5 = seconds between damage ticks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning")
	float SecondaryMagnitude = 0.f;

	/** How many projectiles one use fires (e.g. Volley: 5 arrows). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning", meta = (ClampMin = "1"))
	int32 ProjectileCount = 1;

	/** Total width of a projectile fan, centred on the crosshair (e.g. Volley: 30). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float SpreadAngle = 0.f;

	/**
	 * Hold the key to show a ground indicator at the crosshair (clamped to Range); release to cast.
	 * Right click / dash / death cancel without spending the cooldown. A quick tap still casts.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Aim")
	bool bHoldToAim = false;

	/**
	 * Fraction of CURRENT health paid when the skill is cast (0.05 = 5%). Never kills: it stops at 1 HP.
	 * Paid by the Skill Component before the skill runs (Dark Knight: Blood Rush, Blood Cleave).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Cost", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HealthCost = 0.f;

	/**
	 * Fraction of MAX health healed for every enemy this skill damages (0.05 = 5%). Applied in Apply Skill Damage,
	 * so it works for any skill that deals damage through it. Weaken (healing reduction) lowers it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Tuning", meta = (ClampMin = "0.0"))
	float HealPerHit = 0.f;

	// --- Dash auto-target (dashes made with Skill_Dash only: Rogue, Daredevil, Assassin) ---

	/**
	 * How far away an enemy can be for the dash to bend toward it, between the collision edges. 0 = no auto-target.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Dash Auto-Target", meta = (ClampMin = "0.0", Units = "cm"))
	float DashAssistRange = 0.f;

	/** The enemy must be within this many degrees of the dash direction, to either side. Lower = the player steers more. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Dash Auto-Target", meta = (ClampMin = "0.0", ClampMax = "90.0", Units = "deg"))
	float DashAssistAngle = 25.f;

	/** Gap left in front of the enemy (between the collision edges). Ignored by dashes that pass through enemies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Dash Auto-Target", meta = (ClampMin = "0.0", Units = "cm"))
	float DashAssistStopGap = 40.f;

	/** Enemies closer than this are ignored, so the player can still dash past someone next to them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Dash Auto-Target", meta = (ClampMin = "0.0", Units = "cm"))
	float DashAssistMinDistance = 250.f;
};

/**
 * One row in DT_ClassKitsCPP. Row Name must match the enum name:
 *   base classes: Rogue, Ranger, Wizard, Warrior
 *   subclasses:   Daredevil, Assassin, Crossbowman, Deadeye, BattleMage, Monk, Paladin, DarkKnight
 * On a subclass row, leave a slot as None to keep the base class's skill for that slot.
 */
USTRUCT(BlueprintType)
struct FClassKit : public FTableRowBase
{
	GENERATED_BODY()

	/** Row name in DT_SkillsCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kit")
	FName DashSkill;

	/** Row name in DT_SkillsCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kit")
	FName BasicSkill;

	/** Row name in DT_SkillsCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kit")
	FName UltimateSkill;

	/** Row name in DT_SkillsCPP. E key. None = no E skill yet (the skill bar shows an empty square). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kit")
	FName SecondarySkill;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Kit")
	TSubclassOf<UClassPassive> PassiveClass;
};
