// Skill_Collapse.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Collapse.cpp

#include "Skills/Skill_Collapse.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"

USkill_Collapse::USkill_Collapse()
{
	// Tap = cast at the crosshair, hold = circle. Free to move while aiming, faces the camera.
	IndicatorShape = EAimIndicatorShape::Circle;
	TapThreshold = 0.2f;
	bLockMovementWhileAiming = false;
	bFaceAimWhileAiming = true;
}

void USkill_Collapse::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		EndSkill();
		return;
	}

	FVector Ground;
	if (!ConsumeAimedLocation(Ground))
	{
		Ground = GetGroundTargetLocation(Definition.Range);
	}
	// Center at roughly enemy chest height, so the area covers whole characters.
	CollapseCenter = Ground + FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight());

	const float PullRadius = FMath::Max(1.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));
	const float PullTime = FMath::Max(0.05f, Definition.EffectDuration);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CollapseArea), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, CollapseCenter, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(PullRadius), Params);

	Caught.Reset();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!IsValidEnemy(Target) || Caught.ContainsByPredicate([Target](const TWeakObjectPtr<AActor>& A) { return A.Get() == Target; }))
		{
			continue;
		}
		Caught.Add(Target);

		// Elites / bosses: not pulled (damage only).
		const UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target);
		if (Status && Status->bImmuneToDisplacement)
		{
			continue;
		}

		ACharacter* Enemy = Cast<ACharacter>(Target);
		UCharacterMovementComponent* EnemyMovement = Enemy ? Enemy->GetCharacterMovement() : nullptr;
		if (!EnemyMovement)
		{
			continue;
		}

		const FVector EnemyLocation = Enemy->GetActorLocation();
		FVector Away = EnemyLocation - CollapseCenter;
		Away.Z = 0.f;
		if (Away.Size() <= GatherRadius)
		{
			continue; // already close enough
		}
		FVector Destination = CollapseCenter + Away.GetSafeNormal() * GatherRadius;
		Destination.Z = EnemyLocation.Z;

		// Root Motion Source: a smooth, collision-aware move to the destination that overrides the AI's movement.
		TSharedPtr<FRootMotionSource_MoveToForce> Pull = MakeShared<FRootMotionSource_MoveToForce>();
		Pull->InstanceName = TEXT("SkillCollapsePull");
		Pull->AccumulateMode = ERootMotionAccumulateMode::Override;
		Pull->Priority = 10;
		Pull->StartLocation = EnemyLocation;
		Pull->TargetLocation = Destination;
		Pull->Duration = PullTime;
		Pull->bRestrictSpeedToExpected = false;
		Pull->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
		Pull->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
		EnemyMovement->ApplyRootMotionSource(Pull);
	}

	PlaySkillMontage();
	OnCollapseStarted(CollapseCenter, PullRadius, PullTime);

	// Damage lands when the pull is done.
	World->GetTimerManager().SetTimer(CollapseTimer, this, &USkill_Collapse::FinishCollapse, PullTime, false);
}

void USkill_Collapse::FinishCollapse()
{
	if (!IsActive())
	{
		return;
	}

	int32 HitCount = 0;
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	for (const TWeakObjectPtr<AActor>& Weak : Caught)
	{
		AActor* Target = Weak.Get();
		if (!IsValidEnemy(Target))
		{
			continue; // died or vanished during the pull
		}
		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::DefaultReaction, FinalDamage, bCrit);
		}
		++HitCount;
		OnCollapseHit(Target, FinalDamage, bCrit);
	}

	PlaySkillFX(ECombatFXEvent::Release, CollapseCenter);
	OnCollapseFinished(CollapseCenter, HitCount);
	EndSkill();
}

void USkill_Collapse::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CollapseTimer);
	}
	Caught.Reset();
}
