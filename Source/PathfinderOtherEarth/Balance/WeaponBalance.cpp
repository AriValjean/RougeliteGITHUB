// WeaponBalance.cpp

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
