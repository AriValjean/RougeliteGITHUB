// PathfinderLootTypes.h
// Drop into: Source/PathfinderOtherEarth/Loot/PathfinderLootTypes.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Misc/EnumRange.h"
#include "PathfinderLootTypes.generated.h"

/** The kinds of chest a combat room can have. New values go at the END, so saved Blueprints keep theirs. */
UENUM(BlueprintType)
enum class EChestType : uint8
{
	Basic UMETA(DisplayName = "Basic"),
	Enchanted UMETA(DisplayName = "Enchanted"),
	Choice UMETA(DisplayName = "Choice"),	// shows three accessories, the player keeps one
	Blood UMETA(DisplayName = "Blood")		// paid with health
};

ENUM_RANGE_BY_FIRST_AND_LAST(EChestType, EChestType::Basic, EChestType::Blood);

/**
 * Replaces S_Rarity / DT_RarityWeight. Row Name = chest type ("Basic" / "Enchanted" / "Choice" / "Blood"),
 * matching your current (non-stage-scaled) DT_RarityWeight rows. A chest type without a row uses "Basic".
 * "Blood_LowHealth" = the Blood chest when it takes the player to 1 health.
 *
 * Field named "Unique" here on purpose -- see the chat reply about the Epic/Unique
 * naming mismatch on EItemRarity before filling this table in.
 */
USTRUCT(BlueprintType)
struct FRarityWeights : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float Common = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float Uncommon = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float Rare = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float Unique = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float Legendary = 0.f;
};
