// Skill_HollowPurple.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_HollowPurple.cpp

#include "Skills/Skill_HollowPurple.h"
#include "Skills/SkillComponent.h"
#include "Skills/SkillProjectile.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

USkill_HollowPurple::USkill_HollowPurple()
{
	// The charge shows a line (sphere width), turns with the camera, can still walk (slowly).
	IndicatorShape = EAimIndicatorShape::Line;
	TapThreshold = 0.f;
	bLockMovementWhileAiming = false;
	bFaceAimWhileAiming = true;

	// M1 / M2 during the charge cancels it (refunded in Native On Skill Ended).
	bEndOnAttackInput = true;
}

float USkill_HollowPurple::ComputeLineLength(const FVector& FlatDirection) const
{
	return Definition.Range;
}

void USkill_HollowPurple::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Character || !World || !Movement)
	{
		EndSkill();
		return;
	}
	bFired = false;

	// Slowed while charging (restored when the skill ends).
	SavedMaxWalkSpeed = Movement->MaxWalkSpeed;
	Movement->MaxWalkSpeed = SavedMaxWalkSpeed * FMath::Clamp(Definition.Magnitude, 0.f, 1.f);
	bSlowApplied = true;

	// Show the path (same line indicator as Arcane Bolt, sphere width) and face the camera.
	BeginTargeting();

	const float ChargeTime = FMath::Max(0.05f, Definition.EffectDuration);
	PlaySkillMontage();
	OwningComponent->TrackCast(this, false);
	OnChargeStarted(ChargeTime);
	World->GetTimerManager().SetTimer(ChargeTimer, this, &USkill_HollowPurple::FirePurple, ChargeTime, false);
}

void USkill_HollowPurple::FirePurple()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!IsActive() || !Character || !World)
	{
		return;
	}

	// Final aim = where the line pointed when the charge finished.
	EndTargeting(/*bKeepAimedLocation*/ true);
	FVector AimPoint;
	if (!ConsumeAimedLocation(AimPoint))
	{
		AimPoint = GetCrosshairAimPoint(Definition.Range);
	}
	FVector Direction = AimPoint - Character->GetActorLocation();
	Direction.Z = 0.f;
	Direction = Direction.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector().GetSafeNormal2D();
	}
	Character->SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));

	const float SphereRadius = FMath::Max(1.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));
	const FVector Start = Character->GetActorLocation() + Direction * 100.f;

	FActorSpawnParameters Params;
	Params.Owner = Character;
	Params.Instigator = Character;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UClass* ClassToSpawn = ProjectileClass ? ProjectileClass.Get() : ASkillProjectile::StaticClass();
	if (ASkillProjectile* Sphere = World->SpawnActor<ASkillProjectile>(ClassToSpawn, Start, Direction.Rotation(), Params))
	{
		Sphere->bPierceTargets = true;
		Sphere->SetHitRadius(SphereRadius);
		Sphere->SetPassThroughWalls(true);
		Sphere->OnProjectileHitTarget.AddDynamic(this, &USkill_HollowPurple::HandlePurpleHit);
		Sphere->Launch(Direction, Definition.ProjectileSpeed, Definition.Range);
	}

	bFired = true;
	PlaySkillFX(ECombatFXEvent::Release, Start);
	OnPurpleFired(Start, Direction);
	EndSkill(); // the sphere finishes on its own
}

void USkill_HollowPurple::HandlePurpleHit(AActor* HitActor)
{
	if (!IsValidEnemy(HitActor))
	{
		return;
	}
	float FinalDamage = 0.f;
	bool bCrit = false;
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	if (BaseDamage > 0.f)
	{
		ApplySkillDamage(HitActor, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
			EDamageResponse::DefaultReaction, FinalDamage, bCrit);
	}
	OnPurpleHit(HitActor, FinalDamage, bCrit);
}

void USkill_HollowPurple::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ChargeTimer);
	}
	if (IsTargeting())
	{
		EndTargeting(/*bKeepAimedLocation*/ false);
	}

	// Back to normal speed.
	if (bSlowApplied)
	{
		ACharacter* Character = GetOwningCharacter();
		if (UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr)
		{
			Movement->MaxWalkSpeed = SavedMaxWalkSpeed;
		}
		bSlowApplied = false;
	}

	// Cancelled before firing: nothing happened, so the cooldown comes back.
	if (!bFired)
	{
		if (OwningComponent)
		{
			OwningComponent->ResetCooldown(GetSlot());
		}
		OnChargeCancelled();
	}
}
