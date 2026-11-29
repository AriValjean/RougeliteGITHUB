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
// Set the table in Project Settings -> Game -> Balance.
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
};
