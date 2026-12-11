// HitstopSubsystem.h
// Hitstop ("hit freeze"): on impact, the attacker and/or the target freeze for a few hundredths of a second,
// which is what makes hits feel heavy (Hades, Devil May Cry, Morbid Metal).
//
// Freezes per actor (Custom Time Dilation), never the whole game, so other enemies, projectiles, the camera
// and the UI keep running. Each frozen actor is restored to its original speed when its time is up (counted in
// world time, which isn't affected by the freeze). A new freeze on an already frozen actor extends it, never stacks.
//
// Normally driven by the Hit Feedback component; Blueprints / skills can call Apply Hitstop directly.
//
// Drop into: Source/PathfinderOtherEarth/Combat/HitstopSubsystem.h

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HitstopSubsystem.generated.h"

UCLASS()
class PATHFINDEROTHEREARTH_API UHitstopSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Freezes Actor for Duration seconds (world time). Time Dilation = how slow it runs meanwhile
	 * (0.02 = almost stopped; 0 is avoided because a zero frame time breaks some movement code).
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat|Hitstop", meta = (WorldContext = "WorldContextObject"))
	static void ApplyHitstop(const UObject* WorldContextObject, AActor* Actor, float Duration, float TimeDilation = 0.02f);

	void Freeze(AActor* Actor, float Duration, float TimeDilation);

	/** True while Actor is frozen by a hitstop. */
	UFUNCTION(BlueprintPure, Category = "Combat|Hitstop")
	bool IsFrozen(const AActor* Actor) const;

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FFrozenActor
	{
		TWeakObjectPtr<AActor> Actor;
		float OriginalDilation = 1.f;
		double EndTime = 0.0;
	};

	void Restore(FFrozenActor& Entry);

	TArray<FFrozenActor> Frozen;
};
