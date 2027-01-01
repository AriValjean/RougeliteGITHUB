// PathfinderCombatTypes.h
// Damage data shared by weapons, enemies and the health component.
// Replaces the Blueprint S_DamageInfo struct and E_DamageResponses enum.
//
// Drop into: Source/PathfinderOtherEarth/Combat/PathfinderCombatTypes.h

#pragma once

#include "CoreMinimal.h"
#include "PathfinderCombatTypes.generated.h"

class AActor;
class USkillBase;

struct FPassiveAttackGroup
{
	TWeakObjectPtr<AActor> First;
	bool bHasTarget = false;
	bool bTriggered = false;
};

/**
 * How the target should react to a hit (read by the Hit Reaction component on enemies).
 *   Stagger  : breaks the target's poise right away (guaranteed stagger, unless it's immune to stagger)
 *   anything else: the normal rules (poise damage, then a flinch if poise holds)
 * Stun and Knockback are applied through the Status Effect component, not through this value.
 */
UENUM(BlueprintType)
enum class EDamageResponse : uint8
{
	None,
	DefaultReaction UMETA(DisplayName = "Default Reaction"),
	Stagger,
	Stun,
	Knockback
};

/** Where a hit came from. Accessories read it to know which hits they react to. */
UENUM(BlueprintType)
enum class EHitSource : uint8
{
	Other,
	WeaponMelee UMETA(DisplayName = "Weapon Melee"),
	WeaponRanged UMETA(DisplayName = "Weapon Ranged"),
	Skill,
	/** Dealt by an accessory (explosion, lightning, shockwave). Gets no accessory bonuses and never sets off other accessories' hit effects. */
	Accessory
};

/**
 * One hit of damage. Make it, fill it, pass it to UHealthComponent::TakeDamage.
 * Amount is the damage BEFORE the target's Defense; the health component applies Defense.
 */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FDamageInfo
{
	GENERATED_BODY()

	TSharedPtr<FPassiveAttackGroup> AttackGroup;
	TWeakObjectPtr<USkillBase> CastingSkill;

	/** Raw damage before the target's Defense (e.g. the Final Damage from Compute Hit Damage). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float Amount = 0.f;

	/** True when the attacker rolled a crit. Used for the red/orange damage numbers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (DisplayName = "Is Critical"))
	bool bIsCritical = false;

	/** Hit reaction rule for the target (Stagger = guaranteed stagger). See EDamageResponse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	EDamageResponse DamageResponse = EDamageResponse::None;

	/**
	 * Poise damage this hit deals (weapons fill it from the attack slot's Stagger Power).
	 * 0 = the target's Default Poise Damage (Hit Reaction component), so skills still build stagger.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (ClampMin = "0.0"))
	float PoiseDamage = 0.f;

	/** Hitstop seconds for this hit (weapons fill it from the attack slot). 0 = no freeze. Read by the target's Hit Feedback component. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (ClampMin = "0.0", Units = "s"))
	float HitstopDuration = 0.f;

	/** Also freeze the attacker (melee hits). Off = only the target freezes (ranged). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	bool bHitstopInstigator = false;

	/** A melee weapon hit (camera shake on hits only fires for melee; ranged shakes only on crits and kills). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	bool bIsMelee = false;

	/** A normal weapon shot (hitscan or a projectile that doesn't pierce). A Tank's front shield stops these. Skills, melee and piercing shots leave it off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	bool bBlockableShot = false;

	/** Melee slot, ranged slot, skill or accessory. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	EHitSource Source = EHitSource::Other;

	/** Filled in by the health component: what the attacker's accessories multiplied Amount by. 1 = nothing. */
	UPROPERTY(BlueprintReadOnly, Category = "Damage")
	float AccessoryMultiplier = 1.f;

	/** Who dealt the damage (the player character or the enemy). Passed on to On Death as the killer. */
	UPROPERTY(BlueprintReadWrite, Category = "Damage")
	TObjectPtr<AActor> Instigator = nullptr;
};
