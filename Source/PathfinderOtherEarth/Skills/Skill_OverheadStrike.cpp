// Skill_OverheadStrike.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_OverheadStrike.cpp

#include "Skills/Skill_OverheadStrike.h"
#include "Skills/SkillComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"

USkill_OverheadStrike::USkill_OverheadStrike()
{
	// Tap = strike now, hold = cone. Free to move while aiming, faces the camera.
	IndicatorShape = EAimIndicatorShape::Cone;
	TapThreshold = 0.2f;
	bLockMovementWhileAiming = false;
	bFaceAimWhileAiming = true;
}

void USkill_OverheadStrike::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	// Direction: where the cone pointed on release, or the crosshair now (flat, from the Warrior).
	FVector AimPoint;
	if (!ConsumeAimedLocation(AimPoint))
	{
		AimPoint = GetCrosshairAimPoint(FMath::Max(Definition.Range, 1000.f));
	}
	StrikeDirection = AimPoint - Character->GetActorLocation();
	StrikeDirection.Z = 0.f;
	StrikeDirection = StrikeDirection.GetSafeNormal();
	if (StrikeDirection.IsNearlyZero())
	{
		StrikeDirection = Character->GetActorForwardVector().GetSafeNormal2D();
	}

	bHasStruck = false;
	Character->SetActorRotation(FRotator(0.f, StrikeDirection.Rotation().Yaw, 0.f));
	SetRooted(true);

	const float MontageLength = PlaySkillMontage();
	OwningComponent->TrackCast(this, false);
	OnWindupStarted(StrikeDirection);

	// Impact: from the montage notify if wanted (with a safety timer), otherwise after Hit Delay.
	float Delay = HitDelay;
	if (bUseStrikeNotify && MontageLength > 0.f)
	{
		if (UAnimInstance* Anim = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
		{
			Anim->OnPlayMontageNotifyBegin.AddUniqueDynamic(this, &USkill_OverheadStrike::HandleMontageNotify);
			BoundAnimInstance = Anim;
			Delay = MontageLength; // safety: strike at the end if the notify never fires
		}
	}
	World->GetTimerManager().SetTimer(StrikeTimer, this, &USkill_OverheadStrike::TriggerStrike, FMath::Max(0.01f, Delay), false);
}

void USkill_OverheadStrike::HandleMontageNotify(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload)
{
	if (NotifyName == StrikeNotifyName)
	{
		TriggerStrike();
	}
}

void USkill_OverheadStrike::TriggerStrike()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (bHasStruck || !IsActive() || !Character || !World || !OwningComponent)
	{
		return;
	}
	OwningComponent->MarkCastReleased(this);
	bHasStruck = true;
	World->GetTimerManager().ClearTimer(StrikeTimer);
	UnbindNotify();

	const FVector Origin = Character->GetActorLocation();
	const float Depth = FMath::Max(1.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));
	const float HalfAngle = FMath::Clamp(Definition.SpreadAngle, 1.f, 360.f) * 0.5f;
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(HalfAngle));

	// Everything near the Warrior, then keep what is inside the cone.
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(OverheadStrike), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Depth), Params);

	TArray<AActor*> Targets;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!Actor || Targets.Contains(Actor))
		{
			continue;
		}
		if (const APawn* Pawn = Cast<APawn>(Actor); Pawn && Pawn->IsPlayerControlled())
		{
			continue;
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Actor);
		if (!Health || Health->IsDead())
		{
			continue;
		}

		const FVector ToTarget = Actor->GetActorLocation() - Origin;
		if (FMath::Abs(ToTarget.Z) > ConeHalfHeight)
		{
			continue;
		}
		const FVector FlatToTarget = FVector(ToTarget.X, ToTarget.Y, 0.f);
		const float FlatDistance = FlatToTarget.Size();
		// Point blank always counts; otherwise it must be inside the angle and the depth.
		const bool bInside = FlatDistance < 50.f
			|| (FlatDistance <= Depth && FVector::DotProduct(FlatToTarget / FlatDistance, StrikeDirection) >= MinDot);
		if (bInside)
		{
			Targets.Add(Actor);
		}
	}

	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	for (AActor* Target : Targets)
	{
		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::DefaultReaction, FinalDamage, bCrit);
		}

		// Knockback (elites / bosses resist on their own Status Effect component).
		bool bKnockedBack = false;
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (Health && !Health->IsDead())
		{
			if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
			{
				bKnockedBack = Status->ApplyKnockback(Origin, Definition.Magnitude, Definition.SecondaryMagnitude);
			}
		}
		OnStrikeHit(Target, FinalDamage, bKnockedBack);
	}

	const FVector Feet = Origin - FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight());
	PlaySkillFX(ECombatFXEvent::Release, Feet + StrikeDirection * FMath::Min(150.f, Depth));
	OnStrikeLanded(Feet + StrikeDirection * FMath::Min(150.f, Depth), Targets.Num());

	World->GetTimerManager().SetTimer(RecoveryTimer, this, &USkill_OverheadStrike::FinishStrike, FMath::Max(0.01f, RecoveryTime), false);
}

void USkill_OverheadStrike::FinishStrike()
{
	EndSkill();
}

void USkill_OverheadStrike::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeTimer);
		World->GetTimerManager().ClearTimer(RecoveryTimer);
	}
	UnbindNotify();
	SetRooted(false);
}

void USkill_OverheadStrike::UnbindNotify()
{
	if (UAnimInstance* Anim = BoundAnimInstance.Get())
	{
		Anim->OnPlayMontageNotifyBegin.RemoveDynamic(this, &USkill_OverheadStrike::HandleMontageNotify);
	}
	BoundAnimInstance.Reset();
}

void USkill_OverheadStrike::SetRooted(bool bRooted)
{
	ACharacter* Character = GetOwningCharacter();
	if (bRooted)
	{
		if (bRootApplied || !Character)
		{
			return;
		}
		bRootApplied = true;
		if (AController* Controller = Character->GetController())
		{
			Controller->SetIgnoreMoveInput(true);
			RootedController = Controller;
		}
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement(); Movement && !Movement->IsFalling())
		{
			Movement->StopMovementImmediately();
		}
		return;
	}

	if (!bRootApplied)
	{
		return;
	}
	bRootApplied = false;
	if (RootedController.IsValid())
	{
		RootedController->SetIgnoreMoveInput(false);
	}
	RootedController.Reset();
}
