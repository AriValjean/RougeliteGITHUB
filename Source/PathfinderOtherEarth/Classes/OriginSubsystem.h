// OriginSubsystem.h
// Which starseed origin the player has in this life.
//
//   A life = waking up at camp + the run after it. The origin is picked when the player wakes up at camp, stays the same for the
//   whole run (also after closing the game at camp), and a new one is picked after the run ends. Never the same one twice in a row.
//   The player's Stats Manager calls BeginLife when it starts, and adds the perk to the Meta part of the stats.
//
// Later, the meta upgrade that lets the player choose calls Set Origin at camp.
// Testing: Origin.Print, Origin.Set <row name>, Origin.Reroll

#pragma once

#include "CoreMinimal.h"
#include "Classes/OriginTypes.h"
#include "Stats/PathfinderStatTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OriginSubsystem.generated.h"

class UDataTable;
struct FStoryProgress;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOriginChanged, FName, OriginId);

UCLASS()
class PATHFINDEROTHEREARTH_API UOriginSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Picks an origin if this life doesn't have one yet. Safe to call as often as you like. */
	void BeginLife();

	/** Row name in DT_OriginsCPP. None if the table is missing or empty. */
	UFUNCTION(BlueprintPure, Category = "Origin")
	FName GetCurrentOrigin() const;

	UFUNCTION(BlueprintPure, Category = "Origin", meta = (ReturnDisplayName = "Found Row"))
	bool GetOriginData(FName OriginId, FOriginRow& OutData) const;

	/** The current origin's name for the UI. Empty if there is none. */
	UFUNCTION(BlueprintPure, Category = "Origin")
	FText GetCurrentOriginDisplayName() const;

	/** Gives this life a certain origin instead of a random one. False if the row doesn't exist. */
	UFUNCTION(BlueprintCallable, Category = "Origin")
	bool SetOrigin(FName OriginId);

	/** The current origin's perk for one stat. The player's Stats Manager reads this. */
	float GetStatBonus(ECharacterStatType Stat, EModifierMode Mode) const;

	UPROPERTY(BlueprintAssignable, Category = "Origin")
	FOnOriginChanged OnOriginChanged;

	// ---------- Rules (no game needed, so they can be tested on their own) ----------

	/** Number of the current life. Changes when a run ends, not when it starts. */
	static int32 GetLifeNumber(const FStoryProgress& Story);

	/** A random option that isn't Previous, unless Previous is the only one. None without options. */
	static FName PickOrigin(TArray<FName> Options, FName Previous, FRandomStream& Random);

private:
	/** Picks a new random origin for this life. */
	void Roll();

	const FOriginRow* FindOrigin(FName OriginId) const;
	class UPathfinderMetaSubsystem* GetMeta() const;

	UFUNCTION()
	void HandleSaveReset();

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> OriginTable;

	FRandomStream Stream;

	friend struct FOriginDebugCommands;
};
