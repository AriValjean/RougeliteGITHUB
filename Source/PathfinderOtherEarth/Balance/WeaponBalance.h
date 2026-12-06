// WeaponBalance.h
// Weapon BALANCE numbers, kept apart from weapon SETUP so they can be pasted in from the balance sheet.
//
//   DT_WeaponDataCPP    = setup: meshes, montages, sockets, sounds, projectile, delivery (edited in Unreal)
//   DT_WeaponBalanceCPP = numbers: damage, attack speed, crit rate per slot (pasted from the "To UE - Weapon Balance" tab)
//
// Same row names in both tables. When a weapon is equipped, Apply Weapon Balance overwrites the slot numbers
// in its FWeaponData with the balance row. A weapon with no balance row keeps the numbers in DT_WeaponDataCPP,
// so new weapons work before they are balanced.
//
// DAMAGE VARIANCE: every weapon hit and skill hit is multiplied by Roll Damage Variance (e.g. 0.9 - 1.1 with
// +-10%). Several rolls are averaged so most hits land near the middle. The range is symmetric, so the AVERAGE
// damage (and the balance sheet's DPS math) doesn't change. Applied once per hit, before the crit multiplier
// and the target's Defense (AWeaponBase::ComputeHitDamage, USkillBase::ComputeSkillDamage).
//
// Set the table and the variance in Project Settings -> Game -> Balance.
//
// Drop into: Source/PathfinderOtherEarth/Balance/WeaponBalance.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/DeveloperSettings.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Items/PathfinderTypes.h"
#include "WeaponBalance.generated.h"

/** One weapon's balance numbers. Column order matches the sheet's "To UE - Weapon Balance" tab. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FWeaponBalanceRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranged")
	float RangedDamage = 0.f;

	/** Shots per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranged")
	float RangedAttackSpeed = 1.f;

	/** Fraction: 0.25 = 25%. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ranged")
	float RangedCritRate = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee")
	float MeleeDamage = 0.f;

	/** Montage play-rate multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee")
	float MeleeAttackSpeed = 1.f;

	/** Fraction: 0.25 = 25%. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Melee")
	float MeleeCritRate = 0.f;
};

/** Project Settings -> Game -> Balance. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Balance"))
class PATHFINDEROTHEREARTH_API UPathfinderBalanceSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPathfinderBalanceSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Balance");
	}

	/** DT_WeaponBalanceCPP (row type Weapon Balance Row). Empty = every weapon uses DT_WeaponDataCPP's numbers. */
	UPROPERTY(Config, EditAnywhere, Category = "Weapons", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.WeaponBalanceRow"))
	TSoftObjectPtr<UDataTable> WeaponBalanceTable;

	/**
	 * Every weapon and skill hit deals between (1 - this) and (1 + this) of its damage.
	 * 0.1 = +-10% (90% - 110%). 0 = fixed damage, no variance.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Damage", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float DamageVariance = 0.1f;

	/**
	 * How many random rolls are averaged for each hit.
	 *   1 = every value in the range is equally likely
	 *   2 = most hits land near the middle, extremes are rare (recommended)
	 *   3+ = even tighter around the middle
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Damage", meta = (ClampMin = "1", ClampMax = "5"))
	int32 DamageVarianceRolls = 2;
};

UCLASS()
class PATHFINDEROTHEREARTH_API UWeaponBalanceLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Returns Weapon Data with Damage, Attack Speed and Crit Rate of both slots replaced by the balance row
	 * named Weapon Row Name. With no balance table or no such row, returns Weapon Data unchanged.
	 * Blueprint: put it between Get Data Table Row (DT_WeaponDataCPP) and whatever stores / breaks the row.
	 */
	UFUNCTION(BlueprintCallable, Category = "Balance", meta = (ReturnDisplayName = "Balanced Weapon Data"))
	static FWeaponData GetBalancedWeaponData(FName WeaponRowName, const FWeaponData& WeaponData);

	/** C++ version: changes Data in place. Returns true if a balance row was applied. */
	static bool ApplyWeaponBalance(FName WeaponRowName, FWeaponData& Data);

	/**
	 * A random damage multiplier around 1 (0.9 - 1.1 with +-10% variance), weighted toward the middle.
	 * Weapon and skill damage already use it; call it yourself only for new damage sources that don't go
	 * through Compute Hit Damage / Compute Skill Damage. Not pure on purpose: it rolls a random number.
	 */
	UFUNCTION(BlueprintCallable, Category = "Balance|Damage", meta = (ReturnDisplayName = "Multiplier"))
	static float RollDamageVariance();
};
