// WeaponBalance.cpp
// Drop into: Source/PathfinderOtherEarth/Balance/WeaponBalance.cpp

#include "Balance/WeaponBalance.h"

DEFINE_LOG_CATEGORY_STATIC(LogWeaponBalance, Log, All);

bool UWeaponBalanceLibrary::ApplyWeaponBalance(FName WeaponRowName, FWeaponData& Data)
{
	const UPathfinderBalanceSettings* Settings = GetDefault<UPathfinderBalanceSettings>();
	UDataTable* Table = Settings ? Settings->WeaponBalanceTable.LoadSynchronous() : nullptr;
	if (!Table)
	{
		// Warn once per session, not on every UI refresh.
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWeaponBalance, Warning, TEXT("No Weapon Balance Table set (Project Settings > Game > Balance). Weapons use DT_WeaponDataCPP numbers."));
		}
		return false;
	}

	const FWeaponBalanceRow* Row = Table->FindRow<FWeaponBalanceRow>(WeaponRowName, TEXT("ApplyWeaponBalance"), /*bWarnIfRowMissing*/ false);
	if (!Row)
	{
		UE_LOG(LogWeaponBalance, Verbose, TEXT("'%s' has no balance row, using DT_WeaponDataCPP numbers."), *WeaponRowName.ToString());
		return false;
	}

	Data.RangedSlot.Damage = Row->RangedDamage;
	Data.RangedSlot.AttackSpeed = Row->RangedAttackSpeed;
	Data.RangedSlot.CritRate = Row->RangedCritRate;

	Data.MeleeSlot.Damage = Row->MeleeDamage;
	Data.MeleeSlot.AttackSpeed = Row->MeleeAttackSpeed;
	Data.MeleeSlot.CritRate = Row->MeleeCritRate;

	UE_LOG(LogWeaponBalance, Verbose, TEXT("'%s' balanced: ranged %.0f dmg / %.2f spd / %.0f%% crit, melee %.0f dmg / %.2f spd / %.0f%% crit."),
		*WeaponRowName.ToString(),
		Row->RangedDamage, Row->RangedAttackSpeed, Row->RangedCritRate * 100.f,
		Row->MeleeDamage, Row->MeleeAttackSpeed, Row->MeleeCritRate * 100.f);
	return true;
}

FWeaponData UWeaponBalanceLibrary::GetBalancedWeaponData(FName WeaponRowName, const FWeaponData& WeaponData)
{
	FWeaponData Result = WeaponData;
	ApplyWeaponBalance(WeaponRowName, Result);
	return Result;
}

float UWeaponBalanceLibrary::RollDamageVariance()
{
	const UPathfinderBalanceSettings* Settings = GetDefault<UPathfinderBalanceSettings>();
	const float Variance = Settings ? FMath::Clamp(Settings->DamageVariance, 0.f, 0.5f) : 0.f;
	if (Variance <= 0.f)
	{
		return 1.f;
	}

	// Average of several rolls in -1..1: still covers the whole range, but lands near 0 (the middle) more often.
	const int32 Rolls = FMath::Clamp(Settings->DamageVarianceRolls, 1, 5);
	float Sum = 0.f;
	for (int32 i = 0; i < Rolls; ++i)
	{
		Sum += FMath::FRandRange(-1.f, 1.f);
	}
	return 1.f + Variance * (Sum / Rolls);
}
