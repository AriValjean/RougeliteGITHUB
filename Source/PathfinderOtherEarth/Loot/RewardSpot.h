// RewardSpot.h
// Marks a place in a room where a chest or a health shard MAY appear. Place them by hand (Place Actors panel > "Reward Spot"):
// four chest spots at the edge of the arena and two to four shard spots away from the center. The Room Director rolls which
// ones are used each time the room is entered. The arrow is the way a chest faces.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RewardSpot.generated.h"

class UArrowComponent;
class UBillboardComponent;

/** New values go at the END, so placed spots keep theirs. */
UENUM(BlueprintType)
enum class ERewardSpotType : uint8
{
	Chest UMETA(DisplayName = "Chest"),
	HealthShard UMETA(DisplayName = "Health Shard")
};

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API ARewardSpot : public AActor
{
	GENERATED_BODY()

public:
	ARewardSpot();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reward Spot")
	ERewardSpotType SpotType = ERewardSpotType::Chest;

	/** Untick to switch this spot off without deleting it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reward Spot")
	bool bEnabled = true;

	/** Where the reward goes: on the ground below (or just above) the spot, upright, facing the arrow. */
	FTransform GetRewardTransform() const;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Reward Spot")
	TObjectPtr<USceneComponent> Root;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;

	UPROPERTY()
	TObjectPtr<UArrowComponent> Arrow;
#endif
};
