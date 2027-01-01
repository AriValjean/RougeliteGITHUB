// Skill_BreachingBolt.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_BreachingBolt.cpp

#include "Skills/Skill_BreachingBolt.h"
#include "Items/WeaponBase.h"
#include "Skills/SkillComponent.h"
#include "Skills/SkillProjectile.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"

const FName USkill_BreachingBolt::ArmorBreakSourceName(TEXT("BreachingBolt"));

USkill_BreachingBolt::USkill_BreachingBolt()
{
	// Tap = quick shot at the crosshair, hold = line indicator (same setup as Arcane Bolt).
	IndicatorShape = EAimIndicatorShape::Line;
	TapThreshold = 0.2f;
	bFaceAimWhileAiming = true;
}

void USkill_BreachingBolt::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		EndSkill();
		return;
	}

	// Held: fire along the indicator. Tapped: fire at the crosshair.
	FVector AimPoint;
	if (!ConsumeAimedLocation(AimPoint))
	{
		AimPoint = GetCrosshairAimPoint(Definition.Range);
	}

	const float BoltRadius = Definition.Radius > 0.f ? GetModifiedValue(ESkillStat::Radius, Definition.Radius) : 30.f;
	// Next to cover the weapon can be blocked while the character isn't: then the shot starts at the chest (like the weapons).
	const FVector Start = AWeaponBase::GetClearShotStart(Character, GetRangedMuzzleLocation(), AimPoint, BoltRadius);
	FVector Direction = (AimPoint - Start).GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector();
	}

	// Face the shot.
	Character->SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));

	FActorSpawnParameters Params;
	Params.Owner = Character;
	Params.Instigator = Character;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UClass* ClassToSpawn = ProjectileClass ? ProjectileClass.Get() : ASkillProjectile::StaticClass();

	if (ASkillProjectile* Bolt = World->SpawnActor<ASkillProjectile>(ClassToSpawn, Start, Direction.Rotation(), Params))
	{
		Bolt->bPierceTargets = true;
		Bolt->SetHitRadius(BoltRadius);
		Bolt->OnProjectileHitTarget.AddDynamic(this, &USkill_BreachingBolt::HandleBoltHit);
		Bolt->Launch(Direction, Definition.ProjectileSpeed, Definition.Range);
	}

	PlaySkillMontage();
	PlaySkillFX(ECombatFXEvent::Release, Start);
	OnBoltFired(Start, Direction);

	// Firing is instant; the bolt finishes on its own.
	EndSkill();
}

void USkill_BreachingBolt::HandleBoltHit(AActor* HitActor)
{
	if (!HitActor)
	{
		return;
	}

	// Damage first, then Armor Break: the bolt itself isn't boosted, everything after it is.
	float FinalDamage = 0.f;
	bool bCrit = false;
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	if (BaseDamage > 0.f)
	{
		ApplySkillDamage(HitActor, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
			EDamageResponse::DefaultReaction, FinalDamage, bCrit);
	}

	const float BreakDuration = GetModifiedValue(ESkillStat::Duration, Definition.EffectDuration);
	if (BreakDuration > 0.f)
	{
		if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(HitActor))
		{
			Status->ApplyArmorBreak(ArmorBreakSourceName, BreakDuration);
		}
	}

	OnBoltHit(HitActor, FinalDamage, bCrit);
}
