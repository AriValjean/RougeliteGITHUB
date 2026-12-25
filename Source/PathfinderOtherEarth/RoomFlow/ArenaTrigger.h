// ArenaTrigger.h
// Starts the fight. Place one box across the way into the arena, right after the safe entrance, so the player gets a
// few seconds to look around first. Make it wide and tall enough that nobody can walk, dash or blink around it.
//
// It has no collision (shots and movement ignore it): it checks the player's path ten times a second, so even a blink
// that jumps clean over the box starts the fight.
//
// Rooms with at least one Arena Trigger hold their waves until the player touches one.
// Rooms without any start their waves when the room loads, as before. Don't place one in Shop or Start rooms.
// In a boss room it wakes the boss (Boss Fight component) and closes the Boss Gate.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArenaTrigger.generated.h"

class UBoxComponent;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API AArenaTrigger : public AActor
{
	GENERATED_BODY()

public:
	AArenaTrigger();

	/** The player entered. Runs once. Close a gate or play a sound sting here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Arena")
	void OnArenaEntered();

	UFUNCTION(BlueprintPure, Category = "Arena")
	bool HasBeenEntered() const { return bEntered; }

	/** True if moving from From to To ends inside the box or passes through it (box = its transform and unscaled extent). */
	static bool CrossesBox(const FTransform& BoxTransform, const FVector& Extent, const FVector& From, const FVector& To);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<UBoxComponent> Box;

private:
	void CheckPlayer();
	void Enter();

	FTimerHandle CheckTimer;
	FVector LastPlayerLocation = FVector::ZeroVector;
	bool bHasLastLocation = false;
	bool bEntered = false;
};
