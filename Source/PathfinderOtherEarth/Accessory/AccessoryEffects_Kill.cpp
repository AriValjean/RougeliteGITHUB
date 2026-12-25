// AccessoryEffects_Kill.cpp
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffects_Kill.cpp

#include "Accessory/AccessoryEffects_Kill.h"

#include "Combat/HealthComponent.h"
#include "Skills/SkillComponent.h"

namespace
{
	FStatModifier PercentChange(ECharacterStatType Stat, float Amount)
	{
		FStatModifier Change;
		Change.StatType = Stat;
		Change.Mode = EModifierMode::Percent;
		Change.BaseValue = Amount;
		return Change;
	}
}

void UAccessoryEffect_KillHeal::NativeOnKill(AActor* Victim)
{
	if (UHealthComponent* Health = GetHealth())
	{
		Health->Heal(Health->GetMaxHealth() * GetAmount());
	}
}

void UAccessoryEffect_KillFrenzy::NativeOnKill(AActor* Victim)
{
	const FAccessoryData& Row = GetRow();
	const double Oldest = Now() - Row.Threshold;
	KillTimes.RemoveAll([Oldest](double Time) { return Time < Oldest; });
	KillTimes.Add(Now());
	if (Row.Count > 0 && KillTimes.Num() >= Row.Count)
	{
		StartTimedStats({ PercentChange(ECharacterStatType::AttackSpeed, GetAmount()), PercentChange(ECharacterStatType::MovementSpeed, Row.SecondMagnitude) }, Row.Duration);
	}
}

void UAccessoryEffect_KillCooldown::NativeOnKill(AActor* Victim)
{
	USkillComponent* Skills = GetSkills();
	if (Skills && Skills->GetCooldownRemaining(ESkillSlot::Basic) > 0.f && TryStartCooldown())
	{
		Skills->ReduceCooldown(ESkillSlot::Basic, GetAmount());
	}
}
