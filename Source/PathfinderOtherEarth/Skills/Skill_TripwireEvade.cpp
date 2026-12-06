// Skill_TripwireEvade.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_TripwireEvade.cpp

#include "Skills/Skill_TripwireEvade.h"
#include "Skills/SkillTrap.h"
#include "Skills/SkillComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"

const FName USkill_TripwireEvade::RootSourceName(TEXT("TripwireEvade"));

void USkill_TripwireEvade::ActivateSkill_Implementation()
{
	// Remember where the dash starts: the trap goes there.
	const ACharacter* Character = GetOwningCharacter();
	const FVector StartLocation = Character ? Character->GetActorLocation() : FVector::ZeroVector;

	Super::ActivateSkill_Implementation();

	// The dash may have failed to start (it ends itself right away): no trap then.
	if (IsActive() && Character)
	{
		PlaceTrap(FindGroundBelow(StartLocation));
	}
}

FVector USkill_TripwireEvade::FindGroundBelow(const FVector& From) const
{
	const ACharacter* Character = GetOwningCharacter();
	const UWorld* World = GetWorld();
	const float HalfHeight = Character ? Character->GetSimpleCollisionHalfHeight() : 90.f;
	const FVector Feet = From - FVector(0.f, 0.f, HalfHeight);
	if (!World)
	{
		return Feet;
	}

	// Level geometry only (enemies and the player's gear never count as ground).
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(TripwireGround), false);
	FCollisionResponseParams Responses;
	const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
	if (World->LineTraceSingleByChannel(Hit, From, Feet - FVector(0.f, 0.f, 300.f), Channel, Params, Responses))
	{
		return Hit.ImpactPoint;
	}
	return Feet;
}

void USkill_TripwireEvade::PlaceTrap(const FVector& Location)
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		return;
	}

	// One trap at a time.
	ClearActiveTrap();

	FActorSpawnParameters Params;
	Params.Owner = Character;
	Params.Instigator = Character;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UClass* ClassToSpawn = TrapClass ? TrapClass.Get() : ASkillTrap::StaticClass();

	ASkillTrap* Trap = World->SpawnActor<ASkillTrap>(ClassToSpawn, Location,
		FRotator(0.f, Character->GetActorRotation().Yaw, 0.f), Params);
	if (!Trap)
	{
		return;
	}

	Trap->OnTrapTriggered.AddDynamic(this, &USkill_TripwireEvade::HandleTrapTriggered);

	const float TrapRadius = FMath::Max(10.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));
	const float TrapLifetime = Definition.SecondaryMagnitude > 0.f ? Definition.SecondaryMagnitude : 6.f;
	Trap->ArmTrap(TrapRadius, TrapLifetime);

	ActiveTrap = Trap;
	OnTrapPlaced(Trap, Location);
}

void USkill_TripwireEvade::HandleTrapTriggered(AActor* Victim)
{
	if (!Victim)
	{
		return;
	}

	// Root first (standard Root, respects the enemy's immunities). Raw Effect Duration on purpose:
	// Duration skill modifiers on the dash slot are for the dash itself, not the root.
	if (Definition.EffectDuration > 0.f)
	{
		if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Victim))
		{
			Status->ApplyRoot(RootSourceName, Definition.EffectDuration);
		}
	}

	float FinalDamage = 0.f;
	bool bCrit = false;
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	if (BaseDamage > 0.f)
	{
		ApplySkillDamage(Victim, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
			EDamageResponse::DefaultReaction, FinalDamage, bCrit);
	}

	OnTrapCaught(Victim, FinalDamage, bCrit);
}

void USkill_TripwireEvade::ClearActiveTrap()
{
	if (ASkillTrap* Trap = ActiveTrap.Get())
	{
		Trap->OnTrapTriggered.RemoveDynamic(this, &USkill_TripwireEvade::HandleTrapTriggered);
		Trap->DisarmTrap();
	}
	ActiveTrap.Reset();
}

void USkill_TripwireEvade::NativeOnRemoved()
{
	// Kit rebuilt / player removed: take the trap with it.
	ClearActiveTrap();
	Super::NativeOnRemoved();
}
