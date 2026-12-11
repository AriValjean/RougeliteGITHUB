// HitstopSubsystem.cpp
// Drop into: Source/PathfinderOtherEarth/Combat/HitstopSubsystem.cpp

#include "Combat/HitstopSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

void UHitstopSubsystem::ApplyHitstop(const UObject* WorldContextObject, AActor* Actor, float Duration, float TimeDilation)
{
	if (!Actor || Duration <= 0.f)
	{
		return;
	}
	if (UWorld* World = Actor->GetWorld())
	{
		if (UHitstopSubsystem* Hitstop = World->GetSubsystem<UHitstopSubsystem>())
		{
			Hitstop->Freeze(Actor, Duration, TimeDilation);
		}
	}
}

void UHitstopSubsystem::Freeze(AActor* Actor, float Duration, float TimeDilation)
{
	const UWorld* World = GetWorld();
	if (!Actor || !World || Duration <= 0.f)
	{
		return;
	}

	const double EndTime = World->GetTimeSeconds() + Duration;
	const float Dilation = FMath::Clamp(TimeDilation, 0.001f, 1.f);

	// Already frozen: extend, keep the original speed we saved the first time.
	for (FFrozenActor& Entry : Frozen)
	{
		if (Entry.Actor.Get() == Actor)
		{
			Entry.EndTime = FMath::Max(Entry.EndTime, EndTime);
			Actor->CustomTimeDilation = FMath::Min(Actor->CustomTimeDilation, Dilation);
			return;
		}
	}

	FFrozenActor& Entry = Frozen.AddDefaulted_GetRef();
	Entry.Actor = Actor;
	Entry.OriginalDilation = Actor->CustomTimeDilation;
	Entry.EndTime = EndTime;
	Actor->CustomTimeDilation = Dilation;
}

bool UHitstopSubsystem::IsFrozen(const AActor* Actor) const
{
	for (const FFrozenActor& Entry : Frozen)
	{
		if (Entry.Actor.Get() == Actor)
		{
			return true;
		}
	}
	return false;
}

void UHitstopSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UWorld* World = GetWorld();
	if (!World || Frozen.Num() == 0)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	for (int32 i = Frozen.Num() - 1; i >= 0; --i)
	{
		FFrozenActor& Entry = Frozen[i];
		if (!Entry.Actor.IsValid())
		{
			Frozen.RemoveAtSwap(i);
		}
		else if (Now >= Entry.EndTime)
		{
			Restore(Entry);
			Frozen.RemoveAtSwap(i);
		}
	}
}

void UHitstopSubsystem::Restore(FFrozenActor& Entry)
{
	if (AActor* Actor = Entry.Actor.Get())
	{
		Actor->CustomTimeDilation = Entry.OriginalDilation;
	}
}

TStatId UHitstopSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHitstopSubsystem, STATGROUP_Tickables);
}

void UHitstopSubsystem::Deinitialize()
{
	for (FFrozenActor& Entry : Frozen)
	{
		Restore(Entry);
	}
	Frozen.Empty();
	Super::Deinitialize();
}

bool UHitstopSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}
