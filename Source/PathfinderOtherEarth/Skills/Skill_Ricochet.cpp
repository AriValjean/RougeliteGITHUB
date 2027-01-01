// Skill_Ricochet.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Ricochet.cpp

#include "Skills/Skill_Ricochet.h"
#include "Skills/SkillComponent.h"
#include "Items/WeaponBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"

void USkill_Ricochet::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	// Face the crosshair and bring the pistol out, like a normal shot.
	Character->SetActorRotation(FRotator(0.f, Character->GetControlRotation().Yaw, 0.f));
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(Character); Weapon && !Weapon->IsDrawn())
	{
		Weapon->Draw();
	}
	PlaySkillMontage();

	HitActors.Reset();
	CurrentBounce = 0;

	const FVector Muzzle = GetRangedMuzzleLocation();
	PlaySkillFX(ECombatFXEvent::Release, Muzzle);
	FVector ShotEnd;
	AActor* FirstTarget = TraceFirstTarget(ShotEnd);
	OnRicochetSegment(Muzzle, FirstTarget ? FirstTarget->GetActorLocation() : ShotEnd, 0);

	if (!FirstTarget)
	{
		EndSkill(); // missed: the shot is spent
		return;
	}

	HitTarget(FirstTarget);
	ScheduleNextBounce();
}

AActor* USkill_Ricochet::TraceFirstTarget(FVector& OutEnd) const
{
	const ACharacter* Character = GetOwningCharacter();
	const UWorld* World = GetWorld();
	if (!Character || !World)
	{
		OutEnd = FVector::ZeroVector;
		return nullptr;
	}

	// Along the crosshair, starting level with the character (nothing beside or behind it can catch the shot).
	FVector AimStart;
	FVector AimDirection;
	AWeaponBase::GetAimRay(Character, AimStart, AimDirection);
	const float Range = FMath::Max(100.f, Definition.Range);
	FVector End = AimStart + AimDirection * Range;

	// 1) Stop at the first wall.
	{
		FHitResult WallHit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(RicochetWall), false);
		FCollisionResponseParams Responses;
		const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
		if (World->LineTraceSingleByChannel(WallHit, AimStart, End, Channel, Params, Responses))
		{
			End = WallHit.ImpactPoint;
		}
	}
	OutEnd = End;

	// 2) First living enemy along that line (sweep = small aim assist).
	TArray<FHitResult> Hits;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RicochetShot), false);
	IgnoreOwnerAndGear(Params);
	World->SweepMultiByObjectType(Hits, AimStart, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(FMath::Max(1.f, ShotRadius)), Params);

	// Where weapon shots are checked from (AWeaponBase: chest, 40 above the middle of the capsule).
	const FVector Chest = Character->GetActorLocation() + FVector(0.f, 0.f, 40.f);
	FHitResult PathHit;
	AActor* PathEnemy = nullptr;

	for (const FHitResult& Hit : Hits) // already sorted nearest first
	{
		AActor* Actor = Hit.GetActor();
		if (!IsValidEnemy(Actor))
		{
			continue;
		}

		// 3) A clear shot there from the chest, like the guns: cover the camera can see past still stops it.
		if (AWeaponBase::TraceShot(Character, Chest, Hit.ImpactPoint, /*bSkipStartOverlaps*/ false, PathHit, PathEnemy))
		{
			if (!PathEnemy)
			{
				OutEnd = PathHit.ImpactPoint; // the shot is spent on the rock
				return nullptr;
			}
			Actor = PathEnemy; // the first enemy in the way
		}
		OutEnd = Actor->GetActorLocation();
		return Actor;
	}

	// Nobody under the crosshair: the tracer stops at cover too.
	if (AWeaponBase::TraceShot(Character, Chest, OutEnd, /*bSkipStartOverlaps*/ false, PathHit, PathEnemy) && !PathEnemy)
	{
		OutEnd = PathHit.ImpactPoint;
	}
	return nullptr;
}

void USkill_Ricochet::HitTarget(AActor* Target)
{
	if (!Target || !OwningComponent)
	{
		return;
	}
	HitActors.Add(Target);
	LastHitLocation = Target->GetActorLocation();

	// Each bounce hits harder: x1, x1.15, x1.30 ... (Secondary Magnitude per bounce).
	const float BounceBonus = 1.f + FMath::Max(0.f, Definition.SecondaryMagnitude) * CurrentBounce;
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage) * BounceBonus;

	float FinalDamage = 0.f;
	bool bCrit = false;
	if (BaseDamage > 0.f)
	{
		ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
			EDamageResponse::DefaultReaction, FinalDamage, bCrit);
	}
	OnRicochetHit(Target, FinalDamage, bCrit, CurrentBounce);
}

void USkill_Ricochet::ScheduleNextBounce()
{
	UWorld* World = GetWorld();
	if (!World || BounceDelay <= 0.f)
	{
		DoNextBounce();
		return;
	}
	World->GetTimerManager().SetTimer(BounceTimer, this, &USkill_Ricochet::DoNextBounce, BounceDelay, false);
}

void USkill_Ricochet::DoNextBounce()
{
	if (!IsActive())
	{
		return;
	}

	const int32 MaxBounces = FMath::Max(0, Definition.ProjectileCount);
	if (CurrentBounce >= MaxBounces)
	{
		EndSkill();
		return;
	}

	// Nearest enemy the last target can "see", that hasn't been hit yet.
	TArray<AActor*> Exclude;
	for (const TObjectPtr<AActor>& Hit : HitActors)
	{
		Exclude.Add(Hit.Get());
	}
	const float BounceRange = GetModifiedValue(ESkillStat::Radius, Definition.Radius);
	AActor* Next = FindNearestVisibleEnemy(LastHitLocation, BounceRange, Exclude);
	if (!Next)
	{
		EndSkill(); // nobody left in range
		return;
	}

	++CurrentBounce;
	OnRicochetSegment(LastHitLocation, Next->GetActorLocation(), CurrentBounce);
	HitTarget(Next);

	// Note: the chain recursion (DoNextBounce -> ScheduleNextBounce -> DoNextBounce) is at most Projectile Count deep.
	ScheduleNextBounce();
}

void USkill_Ricochet::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BounceTimer);
	}
	HitActors.Reset();
	CurrentBounce = 0;
}
