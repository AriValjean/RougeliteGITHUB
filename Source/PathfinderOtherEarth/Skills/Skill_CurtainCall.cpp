// Skill_CurtainCall.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_CurtainCall.cpp

#include "Skills/Skill_CurtainCall.h"
#include "Skills/SkillComponent.h"
#include "Items/WeaponBase.h"
#include "Combat/HealthComponent.h"
#include "GameFramework/Character.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	const FName CurtainCallSource(TEXT("CurtainCall"));
}

USkill_CurtainCall::USkill_CurtainCall()
{
	// Lasting skill: the cooldown starts when the spin ends.
	bCooldownStartsOnEnd = true;
}

void USkill_CurtainCall::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	const float Duration = FMath::Max(0.1f, GetModifiedValue(ESkillStat::Duration, Definition.EffectDuration));
	ShotInterval = Definition.SecondaryMagnitude > 0.f ? Definition.SecondaryMagnitude : 0.1f;
	ShotsLeft = FMath::Max(1, FMath::RoundToInt(Duration / ShotInterval));

	// Optional damage reduction while spinning (Magnitude, 0 = none).
	if (Definition.Magnitude > 0.f)
	{
		if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(Character))
		{
			Health->SetDamageTakenModifier(CurtainCallSource, -FMath::Clamp(Definition.Magnitude, 0.f, 1.f));
			bReductionApplied = true;
		}
	}

	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(Character); Weapon && !Weapon->IsDrawn())
	{
		Weapon->Draw();
	}
	PlaySkillMontage();
	OwningComponent->TrackCast(this, false);
	OnSpinStarted(Duration);

	// First shot right away, then one every Shot Interval.
	OwningComponent->MarkCastReleased(this);
	FireShot();
	if (IsActive() && ShotsLeft > 0)
	{
		World->GetTimerManager().SetTimer(ShotTimer, this, &USkill_CurtainCall::FireShot, ShotInterval, true);
	}
}

void USkill_CurtainCall::FireShot()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!IsActive() || !Character || !World)
	{
		return;
	}

	const FVector Muzzle = GetRangedMuzzleLocation();
	PlaySkillFX(ECombatFXEvent::Release, Muzzle);
	AActor* Target = FindNearestVisibleEnemy(Character->GetActorLocation(), Definition.Range, {});

	if (Target)
	{
		float FinalDamage = 0.f;
		bool bCrit = false;
		const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::None, FinalDamage, bCrit);
		}
		OnCurtainShot(Target, Muzzle, Target->GetActorLocation(), FinalDamage, bCrit);
	}
	else
	{
		// Nothing in range: a shot into the air around the player, so the spin still looks busy.
		const FVector RandomFlat = FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), 0.f).GetSafeNormal();
		const FVector AirPoint = Muzzle + (RandomFlat.IsNearlyZero() ? Character->GetActorForwardVector() : RandomFlat)
			* FMath::Max(300.f, Definition.Range * 0.5f) + FVector(0.f, 0.f, 50.f);
		OnCurtainShot(nullptr, Muzzle, AirPoint, 0.f, false);
	}

	// Last shot fired: hold the pose for one more interval, then end (so the spin lasts the full duration).
	if (--ShotsLeft <= 0)
	{
		World->GetTimerManager().ClearTimer(ShotTimer);
		World->GetTimerManager().SetTimer(EndTimer, this, &USkill_CurtainCall::FinishSpin, ShotInterval, false);
	}
}

void USkill_CurtainCall::FinishSpin()
{
	EndSkill();
}

void USkill_CurtainCall::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShotTimer);
		World->GetTimerManager().ClearTimer(EndTimer);
	}
	ShotsLeft = 0;

	ACharacter* Character = GetOwningCharacter();
	if (bReductionApplied)
	{
		if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(Character))
		{
			Health->RemoveDamageTakenModifier(CurtainCallSource);
		}
		bReductionApplied = false;
	}

	// Stop the looping spin animation (if the row has one).
	if (Character)
	{
		if (UAnimMontage* Loop = Definition.Montage.Get())
		{
			Character->StopAnimMontage(Loop);
		}
	}

	OnSpinEnded();
}
