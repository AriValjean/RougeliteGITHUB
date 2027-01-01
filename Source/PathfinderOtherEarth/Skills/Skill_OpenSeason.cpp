// Skill_OpenSeason.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_OpenSeason.cpp

#include "Skills/Skill_OpenSeason.h"
#include "Skills/SkillComponent.h"
#include "Items/WeaponBase.h"
#include "Combat/HealthComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "TimerManager.h"

USkill_OpenSeason::USkill_OpenSeason()
{
	// Lasting skill: the cooldown starts when the volley ends.
	bCooldownStartsOnEnd = true;
}

bool USkill_OpenSeason::CanActivate_Implementation() const
{
	// No enemy near the crosshair = don't cast (no cooldown spent).
	return Super::CanActivate_Implementation()
		&& FindEnemyNearestCrosshair(Definition.Range, LockConeAngle) != nullptr;
}

void USkill_OpenSeason::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	AActor* FirstTarget = FindEnemyNearestCrosshair(Definition.Range, LockConeAngle);
	if (!FirstTarget)
	{
		EndSkill();
		return;
	}

	const int32 TotalBolts = FMath::Max(1, Definition.ProjectileCount);
	const float VolleyTime = Definition.EffectDuration > 0.f ? Definition.EffectDuration : 2.f;
	BoltsLeft = TotalBolts;
	BoltInterval = FMath::Max(0.02f, VolleyTime / TotalBolts);
	const float WindUpTime = FMath::Max(0.f, Definition.Magnitude);

	// Block M1 / M2 while firing (the weapon's Try Fire / Try Swing check this tag).
	OwningComponent->AddStateTag(TAG_State_Channeling);
	bChannelTagAdded = true;

	// Face the target instead of the movement direction (restored at the end).
	if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
	{
		bSavedOrientRotationToMovement = Movement->bOrientRotationToMovement;
		Movement->bOrientRotationToMovement = false;
		bRotationOverridden = true;
	}

	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(Character); Weapon && !Weapon->IsDrawn())
	{
		Weapon->Draw();
	}

	SetLockTarget(FirstTarget);
	FaceTarget();
	World->GetTimerManager().SetTimer(FaceTimer, this, &USkill_OpenSeason::FaceTarget, 1.f / 60.f, true);

	PlaySkillMontage();
	OwningComponent->TrackCast(this, false);
	OnVolleyStarted(FirstTarget, TotalBolts, WindUpTime);

	if (WindUpTime > 0.f)
	{
		World->GetTimerManager().SetTimer(WindUpTimer, this, &USkill_OpenSeason::StartFiring, WindUpTime, false);
	}
	else
	{
		StartFiring();
	}
}

void USkill_OpenSeason::StartFiring()
{
	UWorld* World = GetWorld();
	if (!IsActive() || !World)
	{
		return;
	}

	// First bolt right away, then one every Bolt Interval.
	FireBolt();
	if (IsActive() && BoltsLeft > 0)
	{
		World->GetTimerManager().SetTimer(BoltTimer, this, &USkill_OpenSeason::FireBolt, BoltInterval, true);
	}
}

void USkill_OpenSeason::FireBolt()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!IsActive() || !Character || !World)
	{
		return;
	}

	// Target dead or gone: jump to the lowest-health enemy in sight. None left = the volley ends.
	AActor* Target = LockedTarget.Get();
	if (!IsValidEnemy(Target))
	{
		Target = FindLowestHealthVisibleEnemy(Character->GetActorLocation(), Definition.Range, bRetargetByHealthPercent, {});
		if (!Target)
		{
			EndSkill();
			return;
		}
		SetLockTarget(Target);
		FaceTarget();
	}

	const FVector End = Target->GetActorLocation();
	// Next to cover the weapon can be blocked while the character isn't: then the shot starts at the chest (like the weapons).
	PlaySkillFX(ECombatFXEvent::Release, GetRangedMuzzleLocation());
	const FVector Start = AWeaponBase::GetClearShotStart(Character, GetRangedMuzzleLocation(), End, 0.f);

	// Only walls block the bolt (level geometry; other enemies don't).
	FHitResult WallHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(OpenSeasonBolt), false);
	FCollisionResponseParams Responses;
	const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
	Params.AddIgnoredActor(Target);

	if (World->LineTraceSingleByChannel(WallHit, Start, End, Channel, Params, Responses))
	{
		OnOpenSeasonBolt(nullptr, Start, WallHit.ImpactPoint, 0.f, false);
	}
	else
	{
		// Execute scaling: up to +Secondary Magnitude damage at 0% health.
		float MissingHealth = 0.f;
		if (const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target))
		{
			const float MaxHealth = Health->GetMaxHealth();
			if (MaxHealth > 0.f)
			{
				MissingHealth = FMath::Clamp(1.f - Health->GetCurrentHealth() / MaxHealth, 0.f, 1.f);
			}
		}
		const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage)
			* (1.f + FMath::Max(0.f, Definition.SecondaryMagnitude) * MissingHealth);

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::None, FinalDamage, bCrit);
		}
		OnOpenSeasonBolt(Target, Start, End, FinalDamage, bCrit);
	}

	OwningComponent->MarkCastReleased(this);
	if (--BoltsLeft <= 0)
	{
		World->GetTimerManager().ClearTimer(BoltTimer);
		EndSkill();
	}
}

void USkill_OpenSeason::FaceTarget()
{
	ACharacter* Character = GetOwningCharacter();
	const AActor* Target = LockedTarget.Get();
	if (!Character || !Target)
	{
		return;
	}
	FVector ToTarget = Target->GetActorLocation() - Character->GetActorLocation();
	ToTarget.Z = 0.f;
	if (!ToTarget.IsNearlyZero())
	{
		Character->SetActorRotation(FRotator(0.f, ToTarget.Rotation().Yaw, 0.f));
	}
}

void USkill_OpenSeason::SetLockTarget(AActor* NewTarget)
{
	AActor* OldTarget = LockedTarget.Get();
	if (OldTarget == NewTarget)
	{
		return;
	}
	LockedTarget = NewTarget;
	OnLockTargetChanged(NewTarget, OldTarget);
}

void USkill_OpenSeason::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WindUpTimer);
		World->GetTimerManager().ClearTimer(BoltTimer);
		World->GetTimerManager().ClearTimer(FaceTimer);
	}
	BoltsLeft = 0;

	ACharacter* Character = GetOwningCharacter();

	if (bRotationOverridden)
	{
		if (UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr)
		{
			Movement->bOrientRotationToMovement = bSavedOrientRotationToMovement;
		}
		bRotationOverridden = false;
	}

	if (bChannelTagAdded)
	{
		if (OwningComponent)
		{
			OwningComponent->RemoveStateTag(TAG_State_Channeling);
		}
		bChannelTagAdded = false;
	}

	// Stop the looping fire pose (if the row has one).
	if (Character)
	{
		if (UAnimMontage* Loop = Definition.Montage.Get())
		{
			Character->StopAnimMontage(Loop);
		}
	}

	SetLockTarget(nullptr);
	OnVolleyEnded();
}
