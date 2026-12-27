// StatsDebugSubsystem.h
// Location: Source/PathfinderOtherEarth/Stats/StatsDebugSubsystem.h
//
// Debug-only stat bonuses for testing how a stat plays without making an accessory. Not created in Shipping builds.
//
//   Stats.Add <Stat> <Amount>   Adds a bonus to the player, on any class. Typing it again stacks; a negative amount lowers it.
//                               damage, attackspeed, movespeed : 50 = +50%
//                               crit, cooldown                 : 50 = +50 percentage points (5% crit -> 55%)
//                               critdamage                     : 50 = +50 points (x1.5 -> x2.0)
//                               health, defense                : 50 = +50 points
//   Stats.Show                  Prints every stat right now, and what these commands added.
//   Stats.Clear [Stat]          Removes what these commands added (everything, or one stat). Real bonuses stay.
//
// The bonuses are one removable source on the Stats Manager (Set Source Modifier), like Titan's Wrath.
// Every room has a new character, so this subsystem (it lives as long as the game) remembers the bonuses and gives them to each new one.
// They stay until Stats.Clear or until the game stops, also through death and class changes.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Stats/PathfinderStatTypes.h"
#include "StatsDebugSubsystem.generated.h"

class AController;
class APawn;
class UStatsManagerComponent;

UCLASS()
class PATHFINDEROTHEREARTH_API UStatsDebugSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Adds to this stat's test bonus. Amount is the raw modifier (0.5 = +50% for fractions). Returns the new test bonus. */
	float AddBonus(UStatsManagerComponent& Stats, ECharacterStatType Stat, EModifierMode Mode, float Amount, float LowestTotal);

	/** Removes one stat's test bonus. False if there was none. */
	bool ClearBonus(UStatsManagerComponent& Stats, ECharacterStatType Stat);

	/** Removes every test bonus. */
	void ClearAll(UStatsManagerComponent& Stats);

	/** This stat's test bonus as a raw modifier, 0 if none. */
	float GetBonus(ECharacterStatType Stat) const;

private:
	struct FTestBonus
	{
		EModifierMode Mode = EModifierMode::Flat;
		float Amount = 0.f;
	};

	/** What the commands added so far. Survives level travel. */
	TMap<ECharacterStatType, FTestBonus> Bonuses;

	/** The current player character's stats. */
	TWeakObjectPtr<UStatsManagerComponent> PlayerStats;

	/** Starts following this character's stats, so a stat reset can't silently drop the bonuses. */
	void Follow(UStatsManagerComponent& Stats);
	void ApplyAll(UStatsManagerComponent& Stats) const;

	/** The player got a new character (new room, camp, respawn). */
	UFUNCTION()
	void HandlePawnControllerChanged(APawn* Pawn, AController* Controller);

	/** Puts the bonuses back if something wiped all run bonuses (Reset Run Bonuses). */
	UFUNCTION()
	void HandleStatsChanged();
};
