// Skill_GuardianLeap.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_GuardianLeap.cpp

#include "Skills/Skill_GuardianLeap.h"
#include "Skills/SkillComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "Stats/StatsManagerComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"

namespace
{
	const FName GuardianLeapStatSource(TEXT("GuardianLeap"));
}

USkill_GuardianLeap::USkill_GuardianLeap()
{
	// Tap = leap to the crosshair, hold = landing circle. Keep moving while aiming, face the camera.
	IndicatorShape = EAimIndicatorShape::Circle;
	TapThreshold = 0.2f;
	bLockMovementWhileAiming = false;
	bFaceAimWhileAiming = true;
}

bool USkill_GuardianLeap::CanActivate_Implementation() const
{
	if (!Super::CanActivate_Implementation())
	{
		return false;
	}
	const ACharacter* Character = GetOwningCharacter();
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	return Movement && !Movement->IsFalling(); // no leaping in the air
}

void USkill_GuardianLeap::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Character || !World || !Movement)
	{
		EndSkill();
		return;
	}
	bSlammed = false;

	// Where to land: the held circle, or the ground under the crosshair (both clamped to Range).
	FVector Ground;
	if (!ConsumeAimedLocation(Ground))
	{
		Ground = GetGroundTargetLocation(Definition.Range);
	}

	const float HalfHeight = Character->GetSimpleCollisionHalfHeight();
	const FVector Feet = Character->GetActorLocation() - FVector(0.f, 0.f, HalfHeight);
	FVector Flat = Ground - Feet;
	Flat.Z = 0.f;
	const float Distance = Flat.Size();
	const FVector Direction = Distance > KINDA_SMALL_NUMBER ? Flat / Distance : Character->GetActorForwardVector().GetSafeNormal2D();

	Character->SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));

	// Jump arc as a Root Motion Source: moves like normal movement, so walls stop it.
	const float LeapTime = FMath::Max(0.1f, Definition.SecondaryMagnitude);
	TSharedPtr<FRootMotionSource_JumpForce> Jump = MakeShared<FRootMotionSource_JumpForce>();
	Jump->InstanceName = TEXT("SkillGuardianLeap");
	Jump->AccumulateMode = ERootMotionAccumulateMode::Override;
	Jump->Priority = 5;
	Jump->Duration = LeapTime;
	Jump->Rotation = FRotator(0.f, Direction.Rotation().Yaw, 0.f);
	Jump->Distance = Distance;
	Jump->Height = LeapHeight + FMath::Max(0.f, Ground.Z - Feet.Z);
	Jump->bDisableTimeout = false;
	Jump->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	Jump->FinishVelocityParams.ClampVelocity = Movement->MaxWalkSpeed;

	Movement->SetMovementMode(MOVE_Falling);
	RootMotionID = Movement->ApplyRootMotionSource(Jump);

	// Slam on landing (with a safety timer in case the landing event never comes).
	Character->LandedDelegate.AddUniqueDynamic(this, &USkill_GuardianLeap::HandleLanded);
	bLandedBound = true;
	World->GetTimerManager().SetTimer(FallbackTimer, this, &USkill_GuardianLeap::Slam, LeapTime + 1.5f, false);

	PlaySkillMontage();
	OwningComponent->TrackCast(this, false);
	OnLeapStarted(Ground);
}

void USkill_GuardianLeap::HandleLanded(const FHitResult& Hit)
{
	Slam();
}

void USkill_GuardianLeap::Slam()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (bSlammed || !IsActive() || !Character || !World)
	{
		return;
	}
	OwningComponent->MarkCastReleased(this);
	bSlammed = true;
	World->GetTimerManager().ClearTimer(FallbackTimer);
	UnbindLanded();
	RootMotionID = 0;

	const FVector Center = Character->GetActorLocation();
	const float SlamRadius = FMath::Max(1.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardianLeapSlam), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(SlamRadius), Params);

	TArray<AActor*> Hit;
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!IsValidEnemy(Target) || Hit.Contains(Target))
		{
			continue;
		}
		Hit.Add(Target);

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::DefaultReaction, FinalDamage, bCrit);
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (KnockbackForce > 0.f && Health && !Health->IsDead())
		{
			if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
			{
				Status->ApplyKnockback(Center, KnockbackForce, KnockbackLift);
			}
		}
		OnSlamHit(Target, FinalDamage, bCrit);
	}

	// +Defense for a few seconds (outlives the skill; removed by its own timer).
	const float DefenseBonus = Definition.Magnitude;
	const float BonusTime = Definition.EffectDuration;
	if (DefenseBonus != 0.f && BonusTime > 0.f)
	{
		if (UStatsManagerComponent* Stats = Character->FindComponentByClass<UStatsManagerComponent>())
		{
			Stats->SetSourceModifier(GuardianLeapStatSource, ECharacterStatType::Defense, EModifierMode::Flat, DefenseBonus);
			bBonusApplied = true;
			World->GetTimerManager().SetTimer(DefenseTimer, this, &USkill_GuardianLeap::EndDefenseBonus, BonusTime, false);
		}
	}

	PlaySkillFX(ECombatFXEvent::Release, Center - FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight()));
	OnLeapLanded(Center - FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight()), SlamRadius, Hit.Num());
	EndSkill();
}

void USkill_GuardianLeap::EndDefenseBonus()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DefenseTimer);
	}
	if (!bBonusApplied)
	{
		return;
	}
	bBonusApplied = false;
	if (const ACharacter* Character = GetOwningCharacter())
	{
		if (UStatsManagerComponent* Stats = Character->FindComponentByClass<UStatsManagerComponent>())
		{
			Stats->RemoveSourceModifiers(GuardianLeapStatSource);
		}
	}
	OnDefenseBonusEnded();
}

void USkill_GuardianLeap::UnbindLanded()
{
	if (!bLandedBound)
	{
		return;
	}
	bLandedBound = false;
	if (ACharacter* Character = GetOwningCharacter())
	{
		Character->LandedDelegate.RemoveDynamic(this, &USkill_GuardianLeap::HandleLanded);
	}
}

void USkill_GuardianLeap::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FallbackTimer);
	}
	UnbindLanded();

	// Cut short mid-air (death, class change): stop the arc.
	if (!bSlammed && RootMotionID != 0)
	{
		if (ACharacter* Character = GetOwningCharacter())
		{
			Character->GetCharacterMovement()->RemoveRootMotionSourceByID(RootMotionID);
		}
	}
	RootMotionID = 0;
}

void USkill_GuardianLeap::NativeOnRemoved()
{
	EndDefenseBonus();
}
