// LoreSubsystem.h
// Lore items the player has found. Kept for good: they survive death and are written to the save file.
//
// To give one (pickup, chest, secret...): Get Game Instance Subsystem (Lore Subsystem) → Grant Lore Item.
// For the collection menu: Get All Lore Ids + Has Lore Item + Get Lore Item Data.
// Testing: Lore.Give <row name>

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Story/StoryTypes.h"
#include "LoreSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLoreItemFound, FName, LoreId);

UCLASS()
class PATHFINDEROTHEREARTH_API ULoreSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** The player found a lore item. True the first time; false if they already had it or the row doesn't exist. */
	UFUNCTION(BlueprintCallable, Category = "Lore", meta = (ReturnDisplayName = "Is New"))
	bool GrantLoreItem(FName LoreId);

	UFUNCTION(BlueprintPure, Category = "Lore")
	bool HasLoreItem(FName LoreId) const;

	/** Every lore item in the game, found or not, by Sort Order. */
	UFUNCTION(BlueprintPure, Category = "Lore")
	TArray<FName> GetAllLoreIds() const;

	UFUNCTION(BlueprintPure, Category = "Lore")
	int32 GetFoundCount() const;

	UFUNCTION(BlueprintPure, Category = "Lore", meta = (ReturnDisplayName = "Found Row"))
	bool GetLoreItemData(FName LoreId, FLoreItemRow& OutData) const;

	/** Fired only the first time an item is found. Show the "new lore" popup here. */
	UPROPERTY(BlueprintAssignable, Category = "Lore")
	FOnLoreItemFound OnLoreItemFound;

private:
	class UPathfinderMetaSubsystem* GetMeta() const;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> LoreTable;
};
