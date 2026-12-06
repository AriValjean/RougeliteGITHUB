// Skill_LastRites.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_LastRites.cpp

#include "Skills/Skill_LastRites.h"
#include "Skills/SkillComponent.h"
#include "Combat/HealthComponent.h"
#include "Stats/StatsManagerComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	const FName LastRitesStatSource(TEXT("LastRites"));
}

USkill_LastRites::USkill_LastRites()
{
	// Lasting skill: the cooldown starts when it ends.
	bCooldownStartsOnEnd = true;
}

void USkill_LastRites::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	// Can't drop below 1 HP.
	OwningComponent->AddStateTag(TAG_State_Undying);

	// Lifesteal on everything the Dark Knight hits.
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(Character))
	{
		Health->OnDealtDamage.AddUniqueDynamic(this, &USkill_LastRites::HandleDealtDamage);
		BoundHealth = Health;
	}

	// +Attack Damage (the stat is a multiplier, so Flat 0.3 = +30%).
	if (Definition.SecondaryMagnitude != 0.f)
	{
		if (UStatsManagerComponent* Stats = Character->FindComponentByClass<UStatsManagerComponent>())
		{
			Stats->SetSourceModifier(LastRitesStatSource, ECharacterStatType::AttackDamage, EModifierMode::Flat, Definition.SecondaryMagnitude);
			bStatsApplied = true;
		}
	}

	const float RitesSeconds = FMath::Max(0.1f, GetModifiedValue(ESkillStat::Duration, Definition.EffectDuration));
	World->GetTimerManager().SetTimer(RitesTimer, this, &USkill_LastRites::FinishRites, RitesSeconds, false);

	PlaySkillMontage();
	OnRitesStarted(RitesSeconds);
}

void USkill_LastRites::HandleDealtDamage(AActor* Target, const FDamageInfo& DamageInfo, float FinalDamage)
{
	UHealthComponent* Health = BoundHealth.Get();
	if (!IsActive() || !Health || FinalDamage <= 0.f || Definition.Magnitude <= 0.f)
	{
		return;
	}
	const float HealAmount = FinalDamage * Definition.Magnitude;
	Health->Heal(HealAmount);
	OnLifesteal(HealAmount);
}

void USkill_LastRites::FinishRites()
{
	EndSkill();
}

void USkill_LastRites::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RitesTimer);
	}
	if (OwningComponent)
	{
		OwningComponent->RemoveStateTag(TAG_State_Undying);
	}
	if (UHealthComponent* Health = BoundHealth.Get())
	{
		Health->OnDealtDamage.RemoveDynamic(this, &USkill_LastRites::HandleDealtDamage);
	}
	BoundHealth.Reset();

	if (bStatsApplied)
	{
		if (const ACharacter* Character = GetOwningCharacter())
		{
			if (UStatsManagerComponent* Stats = Character->FindComponentByClass<UStatsManagerComponent>())
			{
				Stats->RemoveSourceModifiers(LastRitesStatSource);
			}
		}
		bStatsApplied = false;
	}

	OnRitesEnded();
}
