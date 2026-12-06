// Skill_DeathsEmbrace.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_DeathsEmbrace.cpp

#include "Skills/Skill_DeathsEmbrace.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"

void USkill_DeathsEmbrace::NativeOnTargetMarked(AActor* Target)
{
	const UWorld* World = GetWorld();
	const float Window = FMath::Max(0.f, Definition.SecondaryMagnitude);
	if (!World || Window <= 0.f)
	{
		RecastWindowEnd = 0.0;
		return;
	}
	RecastWindowEnd = World->GetTimeSeconds() + Window;
	OnRecastReady(Target, Window);
}

bool USkill_DeathsEmbrace::IsRecastReady() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimeSeconds() <= RecastWindowEnd && IsValidEnemy(GetMarkedTarget());
}

bool USkill_DeathsEmbrace::TryRecast()
{
	if (!IsRecastReady())
	{
		return false;
	}

	AActor* Target = GetMarkedTarget();
	const ACharacter* Character = GetOwningCharacter();
	if (!Character)
	{
		return false;
	}

	// In range and in sight (no teleporting through walls).
	const float MaxDistance = GetModifiedValue(ESkillStat::Radius, Definition.Radius);
	if (MaxDistance > 0.f && FVector::Dist(Character->GetActorLocation(), Target->GetActorLocation()) > MaxDistance)
	{
		return false;
	}
	if (!HasLineOfSight(Character->GetActorLocation(), Target))
	{
		return false;
	}

	if (!TeleportBehindTarget(Target))
	{
		return false; // no room behind it: the press is ignored, the window stays open
	}

	RecastWindowEnd = 0.0; // one teleport per mark
	OnRecastTeleport(Target);
	return true;
}

void USkill_DeathsEmbrace::NativeOnRemoved()
{
	RecastWindowEnd = 0.0;
	Super::NativeOnRemoved();
}
