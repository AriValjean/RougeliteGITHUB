// HealthShard.h
// A white crystal the player uses with the interact key, like Silphium in Returnal. It heals at once: no animation and no
// stopping, so it can be used on the run in the middle of a fight. Never used by accident, because some accessories get
// stronger with missing health.
// At full health it stays where it is. Spawned by the room (Room Rewards component), or placed by hand.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/InteractableInterface.h"
#include "HealthShard.generated.h"

class UPointLightComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API AHealthShard : public AActor, public IInteractableInterface
{
	GENERATED_BODY()

public:
	AHealthShard();

	/** Large shards heal more (DT_RoomRewardsCPP). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Shard", meta = (ExposeOnSpawn = "true"))
	bool bLarge = false;

	// Interactable
	virtual FInteractionOption GetInteractionOption_Implementation(AActor* Interactor) override;
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FVector GetInteractionLocation_Implementation() override;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	/** For effects in a Blueprint child. The shard is removed right after this. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Health Shard")
	void OnUsed(AActor* Player, float HealthGained);

	/** How close the player must be to use it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health Shard")
	TObjectPtr<USphereComponent> Range;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health Shard")
	TObjectPtr<USceneComponent> Crystal;

	/** Placeholder: two cones. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health Shard")
	TObjectPtr<UStaticMeshComponent> TopMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health Shard")
	TObjectPtr<UStaticMeshComponent> BottomMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health Shard")
	TObjectPtr<UPointLightComponent> Glow;

private:
	/** Part of max health it gives back. */
	float HealPart = 0.1f;
	bool bUsed = false;
};
