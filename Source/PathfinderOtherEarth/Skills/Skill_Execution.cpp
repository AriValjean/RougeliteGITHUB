// Skill_Execution.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Execution.cpp

#include "Skills/Skill_Execution.h"
#include "Skills/Skill_MarkedDagger.h"
#include "Skills/Skill_VeilStep.h"
#include "Skills/SkillComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/DamageDebug.h"
#include "GameFramework/Character.h"

USkill_MarkedDagger* USkill_Execution::FindMarkSkill() const
{
	if (!OwningComponent)
	{
		return nullptr;
	}
	// Death's Embrace is a Marked Dagger child, so this finds it too.
	for (ESkillSlot SkillSlot : { ESkillSlot::Basic, ESkillSlot::Secondary, ESkillSlot::Dash, ESkillSlot::Ultimate })
	{
		if (USkill_MarkedDagger* Mark = Cast<USkill_MarkedDagger>(OwningComponent->GetSkill(SkillSlot)))
		{
			return Mark;
		}
	}
	return nullptr;
}

bool USkill_Execution::IsValidStrikeTarget(const AActor* Target) const
{
	const ACharacter* Character = GetOwningCharacter();
	if (!Character || !IsValidEnemy(Target))
	{
		return false;
	}
	if (Definition.Range > 0.f && FVector::Dist(Character->GetActorLocation(), Target->GetActorLocation()) > Definition.Range)
	{
		return false;
	}
	return HasLineOfSight(Character->GetActorLocation(), Target);
}

bool USkill_Execution::CanBeExecuted(const AActor* Target) const
{
	for (const TSubclassOf<AActor>& Immune : CannotBeExecuted)
	{
		if (Immune && Target && Target->IsA(Immune))
		{
			return false;
		}
	}
	return true;
}

bool USkill_Execution::CanActivate_Implementation() const
{
	if (!Super::CanActivate_Implementation())
	{
		return false;
	}
	const USkill_MarkedDagger* Mark = FindMarkSkill();
	return Mark && IsValidStrikeTarget(Mark->GetMarkedTarget());
}

void USkill_Execution::ActivateSkill_Implementation()
{
	USkill_MarkedDagger* Mark = FindMarkSkill();
	AActor* Target = nullptr;
	float UnusedStored = 0.f;
	if (!Mark || !OwningComponent || !Mark->ConsumeMark(Target, UnusedStored) || !Target)
	{
		EndSkill();
		return;
	}
	UHealthComponent* TargetHealth = UHealthComponent::FindHealthComponent(Target);
	if (!TargetHealth)
	{
		EndSkill();
		return;
	}

	// Appear behind them (if there's room) and strike.
	TeleportBehindTarget(Target);
	PlaySkillMontage();

	float FinalDamage = 0.f;
	bool bCrit = false;
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	if (BaseDamage > 0.f)
	{
		ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
			EDamageResponse::DefaultReaction, FinalDamage, bCrit); // no stagger on skills for now
	}

	// Execute: survived the strike but is at or below the threshold.
	bool bExecuted = false;
	const float Threshold = FMath::Clamp(Definition.Magnitude, 0.f, 1.f);
	if (!TargetHealth->IsDead() && Threshold > 0.f && TargetHealth->GetHealthPercent() <= Threshold && CanBeExecuted(Target))
	{
		if (PathfinderDamageDebug::IsEnabled())
		{
			PathfinderDamageDebug::Print(FString::Printf(TEXT("[Skill] Execution: %s at %.0f%% health (threshold %.0f%%) -> EXECUTED"),
				*GetNameSafe(Target), TargetHealth->GetHealthPercent() * 100.f, Threshold * 100.f), FColor::Red);
		}
		TargetHealth->Kill(GetOwningCharacter());
		bExecuted = true;
	}

	const bool bKilled = TargetHealth->IsDead();
	if (bKilled)
	{
		RewardKill();
	}

	OnExecutionStrike(Target, FinalDamage, bCrit, bExecuted, bKilled);
	EndSkill();
}

void USkill_Execution::RewardKill()
{
	if (!OwningComponent)
	{
		return;
	}

	// Stealth (with Veil Step's bonuses if the Assassin dash is equipped).
	const float StealthSeconds = Definition.EffectDuration;
	if (USkill_VeilStep* VeilStep = Cast<USkill_VeilStep>(OwningComponent->GetSkill(ESkillSlot::Dash)))
	{
		VeilStep->GrantStealth(StealthSeconds);
	}
	else
	{
		OwningComponent->EnterStealth(StealthSeconds, {});
	}

	// Part of the cooldown back (the cooldown started when the skill was cast).
	const float Refund = FMath::Clamp(Definition.SecondaryMagnitude, 0.f, 1.f);
	if (Refund > 0.f)
	{
		OwningComponent->ReduceCooldown(GetSlot(), OwningComponent->GetCooldownDuration(GetSlot()) * Refund);
	}
}
