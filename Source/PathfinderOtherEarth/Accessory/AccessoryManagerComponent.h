// AccessoryManagerComponent.h
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryManagerComponent.h
//
// Replaces the logic of BPC_AccessoryManager. BPC_AccessoryManager becomes a
// data-only Blueprint child of this class (it just sets AccessoryTable).
//
// Also owns the player-aware accessory rolls (Roll Chest Accessory / Roll Shop Accessory):
// they skip anything the player can't get yet (wrong class or subclass, missing Required Tags,
// Max Stacks reached). Chests and the shop should call these instead of the static Roll Accessory.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Accessory/AccessoryTypes.h"
#include "AccessoryManagerComponent.generated.h"

class UAccessoryEffect;
class UDataTable;
struct FDamageInfo;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAccessoryChanged, FName, AccessoryID, int32, NewCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAccessoryObtained, FName, AccessoryID);

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UAccessoryManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAccessoryManagerComponent();

	/**
	 * Gives the player one copy of an accessory.
	 * First copy: creates the effect object (if any) and applies BaseValue stats.
	 * Extra copies: notifies the effect and applies PerStackValue stats.
	 * Returns false if the ID isn't in the table or MaxStacks is reached.
	 */
	UFUNCTION(BlueprintCallable, Category = "Accessories")
	bool AddAccessory(FName AccessoryID);

	/**
	 * Gives back a copy the player already had, e.g. when the next room loads. Works like Add Accessory,
	 * but On Accessory Obtained doesn't fire, so the HUD doesn't say "You obtained ..." again.
	 */
	UFUNCTION(BlueprintCallable, Category = "Accessories")
	bool RestoreAccessory(FName AccessoryID);

	UFUNCTION(BlueprintPure, Category = "Accessories")
	int32 GetStackCount(FName AccessoryID) const;

	UFUNCTION(BlueprintPure, Category = "Accessories")
	bool HasAccessory(FName AccessoryID) const;

	/** Looks up an accessory's row. Use this in widgets instead of Get Data Table Row. */
	UFUNCTION(BlueprintCallable, Category = "Accessories")
	bool GetAccessoryData(FName AccessoryID, FAccessoryData& OutData) const;

	/** The accessory's row, without copying it. None if the ID isn't in the table. For C++ effects. */
	const FAccessoryData* FindRow(FName AccessoryID) const { return FindAccessoryRow(AccessoryID); }

	// ------------------------------------------------------------------
	// Combat (called by the Health Component of whoever the player hits)
	// ------------------------------------------------------------------

	/** What a hit that is about to land gets multiplied by: (1 + every "+X% damage") x every multiplier (Glass Pact). 1 = no change. */
	float GetOutgoingDamageMultiplier(const FDamageInfo& Hit, const AActor* Target) const;

	/** A weapon or skill hit landed. Not called for damage dealt by accessories, so they can't set each other off. */
	void NotifyHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage);

	/** The player killed something, no matter how. */
	void NotifyKill(AActor* Victim);

	/** Every accessory held this run and its stack count. Used by the Skill Component. */
	const TMap<FName, int32>& GetAccessoryCounts() const { return AccessoryCounts; }

	/** Every row ID in the accessory table, held or not. Used by the Accessory.Give / Accessory.List debug commands. */
	TArray<FName> GetAllAccessoryIDs() const;

	// ------------------------------------------------------------------
	// Requirements (class-specific + conditional accessories)
	// ------------------------------------------------------------------

	/** Every Granted Tag from every accessory held (e.g. Skill.CanCrit from Ars Letalis). */
	UFUNCTION(BlueprintPure, Category = "Accessories|Requirements")
	FGameplayTagContainer GetGrantedTags() const;

	/**
	 * Could the player get this accessory right now? Checks class, subclass, Required Tags and Max Stacks.
	 * Doesn't check pools (chest/shop) or rarity.
	 */
	UFUNCTION(BlueprintPure, Category = "Accessories|Requirements")
	bool MeetsRequirements(FName AccessoryID) const;

	/**
	 * Chest roll: a weighted pick among In Chest Pool accessories of this rarity that the player can get.
	 * If none are available at that rarity, steps down one tier at a time. None = nothing available.
	 * Exclude: IDs to skip (optional).
	 */
	UFUNCTION(BlueprintCallable, Category = "Accessories|Loot", meta = (AutoCreateRefTerm = "Exclude"))
	FName RollChestAccessory(EItemRarity Rarity, const TArray<FName>& Exclude);

	/**
	 * Shop roll: same as the chest roll, but among In Shop Pool accessories on this Shop Category card.
	 * Exclude: IDs already on other cards, so the shop doesn't show the same accessory twice.
	 */
	UFUNCTION(BlueprintCallable, Category = "Accessories|Loot", meta = (AutoCreateRefTerm = "Exclude"))
	FName RollShopAccessory(EItemRarity Rarity, EShopCategory ShopCategory, const TArray<FName>& Exclude);

	/** Fires after every successful AddAccessory. HUD/accessory bar binds to this. */
	UPROPERTY(BlueprintAssignable, Category = "Accessories")
	FOnAccessoryChanged OnAccessoryChanged;

	/** Fires only when the player really gets an accessory (chest, shop, debug), not when one is restored. Drives the message log. */
	UPROPERTY(BlueprintAssignable, Category = "Accessories")
	FOnAccessoryObtained OnAccessoryObtained;

protected:
	/** Must use the FAccessoryData row struct. Set in BPC_AccessoryManager's Class Defaults. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Accessories",
		meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.AccessoryData"))
	TObjectPtr<UDataTable> AccessoryTable = nullptr;

	/** AccessoryID -> how many copies the player holds this run. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Accessories|Runtime")
	TMap<FName, int32> AccessoryCounts;

	/** AccessoryID -> live effect object (only for accessories that have one). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Accessories|Runtime")
	TMap<FName, TObjectPtr<UAccessoryEffect>> AccessoryEffects;

private:
	const FAccessoryData* FindAccessoryRow(FName AccessoryID) const;

	/** Shared by Add Accessory and Restore Accessory. */
	bool AddCopy(FName AccessoryID);

	/** Creates the effect object for a first pickup. Returns null for pure-stat accessories. */
	UAccessoryEffect* CreateEffect(const FAccessoryData& Data, FName AccessoryID);

	/** Pushes the row's stat modifiers into the owner's UStatsManagerComponent. */
	void ApplyStatModifiers(const FAccessoryData& Data, bool bFirstPickup) const;

	/** Class / subclass / Required Tags / Max Stacks check against already-gathered player info. */
	bool MeetsRequirementsInternal(FName RowName, const FAccessoryData& Row, const FGameplayTagContainer& PlayerTags) const;

	/** Shared chest/shop roll. bShop picks the pool; ShopCategory only matters for the shop. */
	FName RollAvailableAccessory(EItemRarity Rarity, bool bShop, EShopCategory ShopCategory, const TArray<FName>& Exclude) const;
};
