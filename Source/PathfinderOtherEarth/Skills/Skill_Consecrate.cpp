// Skill_Consecrate.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Consecrate.cpp

#include "Skills/Skill_Consecrate.h"
#include "Skills/SkillZone.h"
#include "Combat/HealthComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	const FName ConsecrateSource(TEXT("Consecrate"));
}

void USkill_Consecrate::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		EndSkill();
		return;
	}

	ZoneCenter = Character->GetActorLocation() - FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight());
	CurrentZoneRadius = FMath::Max(1.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));
	const float Duration = FMath::Max(0.1f, GetModifiedValue(ESkillStat::Duration, Definition.EffectDuration));
	const float TickInterval = Definition.SecondaryMagnitude > 0.f ? Definition.SecondaryMagnitude : 0.5f;

	FActorSpawnParameters Params;
	Params.Owner = Character;
	Params.Instigator = Character;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UClass* ClassToSpawn = ZoneClass ? ZoneClass.Get() : ASkillZone::StaticClass();
	if (ASkillZone* Zone = World->SpawnActor<ASkillZone>(ClassToSpawn, ZoneCenter, FRotator::ZeroRotator, Params))
	{
		Zone->OnZoneTickTarget.AddDynamic(this, &USkill_Consecrate::HandleZoneTarget);
		Zone->StartZone(CurrentZoneRadius, Duration, TickInterval);
		ActiveZone = Zone;
	}

	// Damage reduction while the Paladin stands inside.
	CheckPaladinInside();
	World->GetTimerManager().SetTimer(InsideTimer, this, &USkill_Consecrate::CheckPaladinInside, InsideCheckInterval, true);
	World->GetTimerManager().SetTimer(EndTimer, this, &USkill_Consecrate::FinishConsecrate, Duration, false);

	PlaySkillMontage();
	PlaySkillFX(ECombatFXEvent::Release, ZoneCenter);
	OnConsecrateStarted(ZoneCenter, CurrentZoneRadius, Duration);
}

void USkill_Consecrate::HandleZoneTarget(AActor* Target)
{
	if (!IsValidEnemy(Target))
	{
		return;
	}
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	if (BaseDamage > 0.f)
	{
		float FinalDamage = 0.f;
		bool bCrit = false;
		ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
			EDamageResponse::None, FinalDamage, bCrit);
	}
}

void USkill_Consecrate::CheckPaladinInside()
{
	const ACharacter* Character = GetOwningCharacter();
	if (!Character || !IsActive())
	{
		return;
	}
	const FVector Feet = Character->GetActorLocation() - FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight());
	const bool bInside = FVector::Dist2D(Feet, ZoneCenter) <= CurrentZoneRadius
		&& FMath::Abs(Feet.Z - ZoneCenter.Z) <= 200.f; // same floor, not standing on something far above
	SetReduction(bInside);
}

void USkill_Consecrate::SetReduction(bool bOn)
{
	if (bOn == bReductionOn)
	{
		return;
	}
	bReductionOn = bOn;
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(GetOwningCharacter()))
	{
		if (bOn)
		{
			Health->SetDamageTakenModifier(ConsecrateSource, -FMath::Clamp(Definition.Magnitude, 0.f, 1.f));
		}
		else
		{
			Health->RemoveDamageTakenModifier(ConsecrateSource);
		}
	}
	OnPaladinInsideChanged(bOn);
}

void USkill_Consecrate::FinishConsecrate()
{
	EndSkill();
}

void USkill_Consecrate::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InsideTimer);
		World->GetTimerManager().ClearTimer(EndTimer);
	}
	SetReduction(false);

	// Ended early (death, class change): end the zone too. (Normally it has already ended on its own.)
	if (ASkillZone* Zone = ActiveZone.Get())
	{
		Zone->FinishZone();
	}
	ActiveZone.Reset();
}
