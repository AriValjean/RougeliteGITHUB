// AccessoryEffect.cpp
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffect.cpp

#include "Accessory/AccessoryEffect.h"
#include "Accessory/AccessoryManagerComponent.h"
#include "Combat/HealthComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Skills/SkillBase.h"
#include "Skills/SkillComponent.h"
#include "Sound/SoundBase.h"
#include "Stats/StatsManagerComponent.h"

void UAccessoryEffect::InitializeEffect(UAccessoryManagerComponent* InManager, FName InAccessoryID)
{
	OwningManager = InManager;
	AccessoryID = InAccessoryID;
}

void UAccessoryEffect::NotifyAcquired()
{
	NativeOnAcquired();
	OnAcquired();
}

void UAccessoryEffect::NotifyStackChanged(int32 NewStackCount)
{
	NativeOnStackChanged(NewStackCount);
	OnStackChanged(NewStackCount);
}

AActor* UAccessoryEffect::GetOwningActor() const
{
	return OwningManager ? OwningManager->GetOwner() : nullptr;
}

int32 UAccessoryEffect::GetStackCount() const
{
	return OwningManager ? OwningManager->GetStackCount(AccessoryID) : 0;
}

UWorld* UAccessoryEffect::GetWorld() const
{
	// The class default object has no real outer; returning null here is
	// what lets the editor detect that this class supports world context.
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}

	if (const UObject* Outer = GetOuter())
	{
		return Outer->GetWorld();
	}

	return nullptr;
}

// ----------------------------------------------------------------------------
// Combat
// ----------------------------------------------------------------------------

void UAccessoryEffect::NotifyHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage)
{
	NativeOnHitLanded(Target, Hit, FinalDamage);
	OnHitLanded(Target, Hit, FinalDamage);
}

void UAccessoryEffect::NotifyKill(AActor* Victim)
{
	NativeOnKill(Victim);
	OnKill(Victim);
}

// ----------------------------------------------------------------------------
// Helpers
// ----------------------------------------------------------------------------

float UAccessoryEffect::ComputeAmount(float Magnitude, float PerStack, float MaxMagnitude, int32 Stacks)
{
	const float Amount = Magnitude + PerStack * FMath::Max(0, Stacks - 1);
	return MaxMagnitude > 0.f ? FMath::Min(Amount, MaxMagnitude) : Amount;
}

const FAccessoryData& UAccessoryEffect::GetRow() const
{
	static const FAccessoryData Empty;
	const FAccessoryData* Row = OwningManager ? OwningManager->FindRow(AccessoryID) : nullptr;
	return Row ? *Row : Empty;
}

float UAccessoryEffect::GetAmount() const
{
	const FAccessoryData& Row = GetRow();
	return ComputeAmount(Row.Magnitude, Row.PerStack, Row.MaxMagnitude, GetStackCount());
}

double UAccessoryEffect::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

USkillComponent* UAccessoryEffect::GetSkills() const
{
	const AActor* Owner = GetOwningActor();
	return Owner ? Owner->FindComponentByClass<USkillComponent>() : nullptr;
}

UStatsManagerComponent* UAccessoryEffect::GetStats() const
{
	const AActor* Owner = GetOwningActor();
	return Owner ? Owner->FindComponentByClass<UStatsManagerComponent>() : nullptr;
}

UHealthComponent* UAccessoryEffect::GetHealth() const
{
	return UHealthComponent::FindHealthComponent(GetOwningActor());
}

bool UAccessoryEffect::TryStartCooldown()
{
	if (Now() < CooldownEnds)
	{
		return false;
	}
	CooldownEnds = Now() + GetRow().InternalCooldown;
	return true;
}

bool UAccessoryEffect::IsDashing() const
{
	const USkillComponent* Skills = GetSkills();
	const USkillBase* Dash = Skills ? Skills->GetSkill(ESkillSlot::Dash) : nullptr;
	return Dash && Dash->IsActive();
}

void UAccessoryEffect::StartTimedStats(const TArray<FStatModifier>& Changes, float Duration)
{
	// Same values as the running buff: only the time starts again, so the whole UI doesn't refresh on every hit.
	bool bSame = bTimedStatsActive && Changes.Num() == TimedStats.Num();
	for (int32 Index = 0; bSame && Index < Changes.Num(); ++Index)
	{
		bSame = Changes[Index].StatType == TimedStats[Index].StatType && Changes[Index].Mode == TimedStats[Index].Mode
			&& FMath::IsNearlyEqual(Changes[Index].BaseValue, TimedStats[Index].BaseValue);
	}
	bTimedStatsChanged |= !bSame;
	TimedStats = Changes;
	TimedDuration = Duration;
	ApplyTimedStats();
}

void UAccessoryEffect::ApplyTimedStats()
{
	UWorld* World = GetWorld();
	UStatsManagerComponent* Stats = GetStats();
	if (!World || !Stats || TimedDuration <= 0.f)
	{
		return;
	}
	if (IsDashing())
	{
		World->GetTimerManager().SetTimer(ApplyTimer, this, &UAccessoryEffect::ApplyTimedStats, 0.05f, false);
		return;
	}
	if (bTimedStatsChanged)
	{
		for (const FStatModifier& Change : TimedStats)
		{
			Stats->SetSourceModifier(AccessoryID, Change.StatType, Change.Mode, Change.BaseValue);
		}
	}
	bTimedStatsActive = true;
	bTimedStatsChanged = false;
	World->GetTimerManager().SetTimer(EndTimer, this, &UAccessoryEffect::EndTimedStats, TimedDuration, false);
}

void UAccessoryEffect::EndTimedStats()
{
	UWorld* World = GetWorld();
	if (World && IsDashing())
	{
		World->GetTimerManager().SetTimer(EndTimer, this, &UAccessoryEffect::EndTimedStats, 0.05f, false);
		return;
	}
	if (World && World->GetTimerManager().IsTimerActive(ApplyTimer))
	{
		return; // started again during the dash: it goes on
	}
	bTimedStatsActive = false;
	if (UStatsManagerComponent* Stats = GetStats())
	{
		Stats->RemoveSourceModifiers(AccessoryID);
	}
	NativeOnTimedStatsEnded();
}

TArray<AActor*> UAccessoryEffect::FindEnemies(const FVector& Origin, float Radius) const
{
	TArray<AActor*> Enemies;
	const UWorld* World = GetWorld();
	if (!World || Radius <= 0.f)
	{
		return Enemies;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AccessoryFindEnemies), false, GetOwningActor());
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), Params);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		const APawn* Pawn = Cast<APawn>(Actor);
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Actor);
		if (Health && !Health->IsDead() && Actor != GetOwningActor() && !(Pawn && Pawn->IsPlayerControlled()))
		{
			Enemies.AddUnique(Actor);
		}
	}
	Enemies.Sort([&Origin](const AActor& A, const AActor& B)
	{
		return FVector::DistSquared(Origin, A.GetActorLocation()) < FVector::DistSquared(Origin, B.GetActorLocation());
	});
	return Enemies;
}

bool UAccessoryEffect::DealDamage(AActor* Target, float Amount) const
{
	UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
	if (!Health)
	{
		return false;
	}
	FDamageInfo Info;
	Info.Amount = Amount;
	Info.DamageResponse = EDamageResponse::DefaultReaction;
	Info.PoiseDamage = 0.01f; // 0 would mean "the normal amount", so every hit would stagger twice as fast
	Info.Source = EHitSource::Accessory;
	Info.Instigator = GetOwningActor();
	float FinalDamage = 0.f;
	return Health->TakeDamage(Info, FinalDamage);
}

void UAccessoryEffect::PlayTrigger(const FVector& Location)
{
	const FAccessoryData& Row = GetRow();
	if (!LoadedFX)
	{
		LoadedFX = Row.TriggerFX.LoadSynchronous();
	}
	if (!LoadedSound)
	{
		LoadedSound = Row.TriggerSound.LoadSynchronous();
	}
	if (LoadedFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, LoadedFX, Location);
	}
	if (LoadedSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, LoadedSound, Location);
	}
}
