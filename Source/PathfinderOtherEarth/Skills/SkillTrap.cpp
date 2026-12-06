// SkillTrap.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/SkillTrap.cpp

#include "Skills/SkillTrap.h"
#include "Combat/HealthComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

ASkillTrap::ASkillTrap()
{
	PrimaryActorTick.bCanEverTick = false;
	SetActorEnableCollision(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASkillTrap::ArmTrap(float InRadius, float InLifetime)
{
	UWorld* World = GetWorld();
	if (!World || bArmed || bFinished)
	{
		return;
	}

	Radius = FMath::Max(1.f, InRadius);
	const float Lifetime = FMath::Max(0.1f, InLifetime);
	bArmed = true;

	OnTrapArmed(Radius, Lifetime);

	// First check after Arm Delay, then every Check Interval.
	World->GetTimerManager().SetTimer(CheckTimer, this, &ASkillTrap::CheckForEnemies,
		FMath::Max(0.02f, CheckInterval), true, FMath::Max(0.01f, ArmDelay));
	World->GetTimerManager().SetTimer(ExpireTimer, this, &ASkillTrap::Expire, Lifetime, false);
}

void ASkillTrap::DisarmTrap()
{
	FinishTrap(false);
}

void ASkillTrap::CheckForEnemies()
{
	UWorld* World = GetWorld();
	if (!World || !IsArmed())
	{
		return;
	}

	// Tall capsule standing on the trap's ground point, so enemies of any height inside the circle count.
	const float HalfHeight = Radius + 200.f;
	const FVector Center = GetActorLocation() + FVector(0.f, 0.f, 100.f);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillTrapCheck), false, GetOwner());
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeCapsule(Radius, HalfHeight), Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || Target == GetOwner() || Target == GetInstigator()
			|| CaughtActors.ContainsByPredicate([Target](const TWeakObjectPtr<AActor>& A) { return A.Get() == Target; }))
		{
			continue;
		}
		if (const APawn* TargetPawn = Cast<APawn>(Target); TargetPawn && TargetPawn->IsPlayerControlled())
		{
			continue;
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (!Health || Health->IsDead())
		{
			continue;
		}

		CaughtActors.Add(Target);
		++TriggerCount;

		// The skill applies the effect first, then the Blueprint plays the snap FX.
		OnTrapTriggered.Broadcast(Target);
		OnTrapSprung(Target);

		if (TriggerCount >= MaxTriggers)
		{
			FinishTrap(true);
			return;
		}
	}
}

void ASkillTrap::Expire()
{
	FinishTrap(false);
}

void ASkillTrap::FinishTrap(bool bSprung)
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimer);
		World->GetTimerManager().ClearTimer(ExpireTimer);
	}

	OnTrapFinished(bSprung);
	SetLifeSpan(FMath::Max(0.1f, LingerTime));
}

void ASkillTrap::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimer);
		World->GetTimerManager().ClearTimer(ExpireTimer);
	}
	Super::EndPlay(EndPlayReason);
}
