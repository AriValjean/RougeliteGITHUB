// EnemyShieldComponent.cpp

#include "EnemyAI/EnemyShieldComponent.h"
#include "Combat/HealthComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

UEnemyShieldComponent::UEnemyShieldComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	InitBoxExtent(FVector(15.f, 110.f, 110.f));

	// Object type Pawn + overlap only: player hitscans (object type queries) and projectiles find it like they find
	// an enemy, piercing projectiles fly on through it, and nothing is ever pushed or stopped from walking.
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionObjectType(ECC_Pawn);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	SetGenerateOverlapEvents(true);
	SetCanEverAffectNavigation(false);
}

void UEnemyShieldComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UHitReactionComponent* Reactions = UHitReactionComponent::FindHitReactions(GetOwner()))
	{
		Reactions->OnPoiseBroken.AddUniqueDynamic(this, &UEnemyShieldComponent::HandlePoiseBroken);
	}
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(GetOwner()))
	{
		Health->OnDeath.AddUniqueDynamic(this, &UEnemyShieldComponent::HandleOwnerDeath);
	}
}

void UEnemyShieldComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RestoreTimer);
	}
	Super::EndPlay(EndPlayReason);
}

bool UEnemyShieldComponent::IsInFront(const FVector& Origin, const FVector& Forward, const FVector& Point, float HalfAngleDegrees)
{
	const FVector ToPoint = (Point - Origin).GetSafeNormal2D();
	if (ToPoint.IsNearlyZero())
	{
		return true; // standing on top of it: treat as in front
	}
	return FVector::DotProduct(Forward.GetSafeNormal2D(), ToPoint) >= FMath::Cos(FMath::DegreesToRadians(HalfAngleDegrees)) - UE_KINDA_SMALL_NUMBER;
}

bool UEnemyShieldComponent::HandleIncomingHit(const FDamageInfo& DamageInfo)
{
	const AActor* OwnerActor = GetOwner();
	if (!bShieldUp || !OwnerActor || !DamageInfo.Instigator)
	{
		return false;
	}
	if (!IsInFront(OwnerActor->GetActorLocation(), OwnerActor->GetActorForwardVector(), DamageInfo.Instigator->GetActorLocation(), BlockHalfAngle))
	{
		return false;
	}

	if (DamageInfo.PoiseDamage >= HeavyHitPoise || DamageInfo.DamageResponse == EDamageResponse::Stagger)
	{
		BreakShield();
		return false;
	}

	if (DamageInfo.bBlockableShot)
	{
		OnShieldBlocked.Broadcast();
		return true;
	}
	return false;
}

void UEnemyShieldComponent::BreakShield()
{
	UWorld* World = GetWorld();
	if (!bShieldUp || bOwnerDead || !World)
	{
		return;
	}
	bShieldUp = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetVisibility(false, true);
	World->GetTimerManager().SetTimer(RestoreTimer, this, &UEnemyShieldComponent::RestoreShield, BrokenDuration, false);
	OnShieldBroken.Broadcast();
}

void UEnemyShieldComponent::RestoreShield()
{
	if (bShieldUp || bOwnerDead)
	{
		return;
	}
	bShieldUp = true;
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetVisibility(true, true);
	OnShieldRestored.Broadcast();
}

void UEnemyShieldComponent::HandlePoiseBroken(EHitDirection Direction, AActor* Attacker)
{
	BreakShield();
}

void UEnemyShieldComponent::HandleOwnerDeath(AActor* Killer)
{
	bOwnerDead = true;
	bShieldUp = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetVisibility(false, true);
}
