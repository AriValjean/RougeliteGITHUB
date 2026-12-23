// RoomRewardSettings.h
// Everything to tweak about chests and health shards.
//   Numbers: data tables in Content/Systems/Structures_And_Data_Tables_Instances/DataTables/Loot
//     DT_ChestsCPP        one row per chest type (Basic, Enchanted, Choice, Blood): how often, price, health cost
//     DT_RoomRewardsCPP   how many chests and shards a room gets. Row "Default", plus a row named like a stage to override it there
//     DT_RarityWeightCPP  rarity odds per chest type. Blood_LowHealth = the Blood chest when the player can't afford its health cost
//   Which tables, sounds and screens: Project Settings > Game > Room Rewards

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/DeveloperSettings.h"
#include "Loot/PathfinderLootTypes.h"
#include "RoomRewardSettings.generated.h"

class APathfinderChest;
class AHealthShard;
class UPathfinderChestChoiceWidget;
class USoundBase;
class UStaticMesh;
class UUserWidget;

/** DT_ChestsCPP. Row name = chest type. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FChestRow : public FTableRowBase
{
	GENERATED_BODY()

	/** How often it is picked compared with the other types. 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** Price in stage 1. Later stages cost more (Project Settings > Game > Pathfinder Economy). 0 = no gold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "0"))
	int32 GoldCost = 0;

	/** Part of MAX health it costs (0.25 = 25%). 0 = no health. Never kills: see Low Health Deal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HealthCost = 0.f;

	/** 1 = gives one random accessory. 2 or 3 = shows that many, and the player keeps one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "1", ClampMax = "3"))
	int32 AccessoriesShown = 1;

	/**
	 * Accessories Shown for the Low Health Deal: a player with less health than the cost can still open the chest. It leaves
	 * them at 1 health, and the accessories use the rarity odds of the row "<chest type>_LowHealth".
	 * 1 = gives one random accessory. 2 or 3 = shows that many, and the player keeps one.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "1", ClampMax = "3"))
	int32 LowHealthAccessoriesShown = 1;

	/** Optional Blueprint (child of PathfinderChest) with its own model and effects. Empty = the placeholder chest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	TSoftClassPtr<APathfinderChest> ChestClass;
};

/** DT_RoomRewardsCPP. All chances are 0 to 1. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FRoomRewardRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Chance that a combat room has no chest at all. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chests", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NoChestChance = 0.1f;

	/** Chance that a room with a chest gets a second one, of a different type. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chests", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SecondChestChance = 0.35f;

	/** Chance that a combat room has a health shard. Never more than one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Shards", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ShardChance = 0.55f;

	/** Chance that the shard is a large one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Shards", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LargeShardChance = 0.2f;

	/** Small shard: part of max health it gives back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Shards", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SmallShardHeal = 0.1f;

	/** Large shard: part of max health it gives back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Shards", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LargeShardHeal = 0.25f;

	/** Entering a room below this part of max health uses Low Health Shard Chance instead. 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Shards", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LowHealthBelow = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Shards", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LowHealthShardChance = 0.8f;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Room Rewards"))
class PATHFINDEROTHEREARTH_API UPathfinderRoomRewardSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPathfinderRoomRewardSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }
	static const UPathfinderRoomRewardSettings* Get() { return GetDefault<UPathfinderRoomRewardSettings>(); }

	/** The chest type's row, or null if the table doesn't have it. */
	const FChestRow* FindChest(EChestType Type) const;

	/** The current stage's row, or the row "Default". */
	static FRoomRewardRow GetRoomRewards(const UObject* WorldContext);

	/** Row name of a chest type, e.g. "Blood". */
	static FName GetChestRowName(EChestType Type);

	// ---------- Data tables ----------

	UPROPERTY(Config, EditAnywhere, Category = "Data Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.ChestRow"))
	TSoftObjectPtr<UDataTable> ChestTable;

	UPROPERTY(Config, EditAnywhere, Category = "Data Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.RoomRewardRow"))
	TSoftObjectPtr<UDataTable> RoomRewardTable;

	UPROPERTY(Config, EditAnywhere, Category = "Data Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.RarityWeights"))
	TSoftObjectPtr<UDataTable> RarityTable;

	// ---------- Looks and sounds ----------

	/** Optional Widget Blueprint (child of PathfinderChestChoiceWidget) with your own layout. Empty = the built-in look. */
	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftClassPtr<UPathfinderChestChoiceWidget> ChoiceWidgetClass;

	/** Popup after getting an accessory. Its function SetUp (one Name input) gets the accessory. */
	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftClassPtr<UUserWidget> AccessoryPopupClass;

	/** Model of chests without their own Blueprint. */
	UPROPERTY(Config, EditAnywhere, Category = "Placeholder")
	TSoftObjectPtr<UStaticMesh> PlaceholderBase;

	UPROPERTY(Config, EditAnywhere, Category = "Placeholder")
	TSoftObjectPtr<UStaticMesh> PlaceholderLid;

	/** Optional Blueprint (child of HealthShard) with its own model and effects. Empty = the placeholder crystal. */
	UPROPERTY(Config, EditAnywhere, Category = "Placeholder")
	TSoftClassPtr<AHealthShard> ShardClass;

	/** Played when a chest is paid for and opens. */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> ChestOpenSound;

	/** Played when the player can't pay for a chest. */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> ChestRefusedSound;

	/** Played when a health shard is used. */
	UPROPERTY(Config, EditAnywhere, Category = "Sounds")
	TSoftObjectPtr<USoundBase> ShardUsedSound;
};
