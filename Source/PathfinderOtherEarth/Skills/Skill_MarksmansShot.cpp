// Skill_MarksmansShot.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_MarksmansShot.cpp

#include "Skills/Skill_MarksmansShot.h"
#include "Items/WeaponBase.h"
#include "Skills/SkillComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"

USkill_MarksmansShot::USkill_MarksmansShot()
{
	// Tap = quick uncharged shot, hold = line indicator while charging.
	IndicatorShape = EAimIndicatorShape::Line;
	TapThreshold = 0.2f;
	bFaceAimWhileAiming = true;
}

float USkill_MarksmansShot::GetMaxChargeTime() const
{
	return Definition.SecondaryMagnitude > 0.f ? Definition.SecondaryMagnitude : 1.5f;
}

bool USkill_MarksmansShot::IsPrimed() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimeSeconds() < PrimedUntil;
}

float USkill_MarksmansShot::GetChargePercent() const
{
	if (IsPrimed())
	{
		return 1.f;
	}
	return IsTargeting() ? FMath::Clamp(GetCurrentAimHoldTime() / GetMaxChargeTime(), 0.f, 1.f) : 0.f;
}

void USkill_MarksmansShot::Prime(float Duration)
{
	UWorld* World = GetWorld();
	if (!World || Duration <= 0.f)
	{
		return;
	}
	const bool bWasPrimed = IsPrimed();
	PrimedUntil = World->GetTimeSeconds() + Duration;
	World->GetTimerManager().SetTimer(PrimeTimer, this, &USkill_MarksmansShot::HandlePrimeExpired, Duration, false);
	if (!bWasPrimed)
	{
		OnPrimedChanged(true);
	}
}

void USkill_MarksmansShot::HandlePrimeExpired()
{
	ClearPrime(/*bBroadcast*/ true);
}

void USkill_MarksmansShot::ClearPrime(bool bBroadcast)
{
	const bool bWasPrimed = PrimedUntil > 0.0;
	PrimedUntil = 0.0;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PrimeTimer);
	}
	if (bBroadcast && bWasPrimed)
	{
		OnPrimedChanged(false);
	}
}

void USkill_MarksmansShot::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		EndSkill();
		return;
	}

	// Held = fire along the indicator, charge = how long it was held. Tap = crosshair, no charge.
	FVector AimPoint;
	const bool bAimed = ConsumeAimedLocation(AimPoint);
	const float HeldTime = ConsumeAimHoldTime();
	if (!bAimed)
	{
		AimPoint = GetCrosshairAimPoint(Definition.Range);
	}

	float Charge = bAimed ? FMath::Clamp(HeldTime / GetMaxChargeTime(), 0.f, 1.f) : 0.f;
	if (IsPrimed())
	{
		Charge = 1.f; // Quickdraw: full charge, used up
		ClearPrime(/*bBroadcast*/ true);
	}

	const float FullMultiplier = FMath::Max(1.f, Definition.Magnitude);
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage) * FMath::Lerp(1.f, FullMultiplier, Charge);

	// The shot line: from the bow toward the aim point, stopped by the first wall.
	// Next to cover the weapon can be blocked while the character isn't: then the shot starts at the chest (like the weapons).
	const FVector Start = AWeaponBase::GetClearShotStart(Character, GetRangedMuzzleLocation(), AimPoint, 0.f);
	FVector Direction = (AimPoint - Start).GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector();
	}
	Character->SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));

	float Length = FMath::Max(100.f, Definition.Range);
	if (bBlockedByWalls)
	{
		FHitResult WallHit;
		FCollisionQueryParams WallParams(SCENE_QUERY_STAT(MarksmanWall), false);
		FCollisionResponseParams Responses;
		const ECollisionChannel Channel = GetWorldTraceSettings(WallParams, Responses);
		if (World->LineTraceSingleByChannel(WallHit, Start, Start + Direction * Length, Channel, WallParams, Responses))
		{
			Length = FMath::Max(1.f, WallHit.Distance);
		}
	}
	const FVector End = Start + Direction * Length;

	// Everything along the line, once each.
	const float HalfWidth = FMath::Max(5.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MarksmanShot), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, (Start + End) * 0.5f, Direction.ToOrientationQuat(),
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(FVector(Length * 0.5f, HalfWidth, HalfWidth)), Params);

	TArray<AActor*> Hit;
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
		OnMarksmanHit(Target, FinalDamage, bCrit);
	}

	PlaySkillMontage();
	PlaySkillFX(ECombatFXEvent::Release, Start);
	OnMarksmanShot(Start, End, Charge);

	// Instant skill.
	EndSkill();
}
