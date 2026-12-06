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

	// From the camera through the crosshair, like the Rogue's normal hitscan shot.
	FVector ViewLocation = Character->GetActorLocation();
	FRotator ViewRotation = Character->GetControlRotation();
	if (const APlayerController* PC = Cast<APlayerController>(Character->GetController()))
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	const float Range = FMath::Max(100.f, Definition.Range);
	FVector End = ViewLocation + ViewRotation.Vector() * Range;

	// 1) Stop at the first wall.
	{
		FHitResult WallHit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(RicochetWall), false);
		FCollisionResponseParams Responses;
		const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
		if (World->LineTraceSingleByChannel(WallHit, ViewLocation, End, Channel, Params, Responses))
		{
			End = WallHit.ImpactPoint;
		}
	}
	OutEnd = End;

	// 2) First living enemy along that line (sweep = small aim assist).
	TArray<FHitResult> Hits;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RicochetShot), false);
	IgnoreOwnerAndGear(Params);
	World->SweepMultiByObjectType(Hits, ViewLocation, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(FMath::Max(1.f, ShotRadius)), Params);

	for (const FHitResult& Hit : Hits) // already sorted nearest first
	{
		AActor* Actor = Hit.GetActor();
		if (IsValidEnemy(Actor))
		{
			OutEnd = Actor->GetActorLocation();
			return Actor;
		}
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
