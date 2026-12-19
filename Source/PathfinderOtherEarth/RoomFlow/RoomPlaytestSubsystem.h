// RoomPlaytestSubsystem.h
// Playtest stats for testing room levels. Not created in Shipping builds.
//
// Records one row per combat room you play and appends it to Saved/Playtest/RoomPlaytest.csv
// (open it in Excel or Google Sheets). A short summary is also printed to the Output Log
// (category LogRoomPlaytest) when the room is cleared or the player dies.
//
// What a row holds: date, map, class, subclass, label, result (Cleared / Died / Quit / Left),
// fight time (first enemy registered -> room cleared), room time (arrival -> leaving), enemies killed,
// most enemies alive at once, hits taken, hits avoided by i-frames, damage taken (after Defense),
// health at the start of the fight, lowest health, Death Defiance charges used.
// Rooms with no enemies (Start, Shop, NPC) are not recorded.
//
// Console:
//   Playtest.Stats            Prints the current room's stats so far.
//   Playtest.Label <text>     Tags the following rows (e.g. Playtest.Label ramps_v2) for A/B tests. Empty = no tag.
//   Playtest.Enabled 0/1      Turns recording off/on (on by default).
//
// Driven by ARoomDirector (Begin Room / enemy registered / enemy killed / room cleared), so it keeps working
// when rooms are streamed instead of opened as new maps: a new Begin Room finishes the previous room first.
// Timing uses world time, which stops while the game is paused.
//
// Drop into: Source/PathfinderOtherEarth/RoomFlow/RoomPlaytestSubsystem.h

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Combat/PathfinderCombatTypes.h"
#include "RoomPlaytestSubsystem.generated.h"

class ARoomDirector;
class UHealthComponent;

/** One room's playtest numbers. Times are world seconds; -1 = hasn't happened. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FRoomPlaytestStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Playtest") FString MapName;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") FString ClassName;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") FString SubclassName;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") FString Label;

	UPROPERTY(BlueprintReadOnly, Category = "Playtest") double RoomStartTime = -1.0;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") double FightStartTime = -1.0;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") double ClearTime = -1.0;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") double EndTime = -1.0;

	UPROPERTY(BlueprintReadOnly, Category = "Playtest") int32 EnemiesKilled = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") int32 PeakAlive = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") int32 HitsTaken = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") int32 HitsAvoided = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") float DamageTaken = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") float StartHealthPercent = 1.f;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") float LowestHealthPercent = 1.f;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") int32 DeathDefiances = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Playtest") bool bHadEnemies = false;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") bool bCleared = false;
	UPROPERTY(BlueprintReadOnly, Category = "Playtest") bool bPlayerDied = false;
};

UCLASS()
class PATHFINDEROTHEREARTH_API URoomPlaytestSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** None in Shipping builds, in the editor world, or when there is no world. */
	static URoomPlaytestSubsystem* Get(const UObject* WorldContext);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** A room director started. Finishes any room still being tracked, then starts a new one. */
	void BeginRoom(ARoomDirector* Director);

	/** An enemy was added to the room. The first one starts the fight timer. */
	void NotifyEnemyRegistered(ARoomDirector* Director);

	void NotifyEnemyKilled();

	/** The room counted as cleared. Prints the summary; the CSV row is written when the room ends. */
	void NotifyRoomCleared();

	/** The current room's numbers so far. */
	UFUNCTION(BlueprintPure, Category = "Playtest")
	const FRoomPlaytestStats& GetCurrentStats() const { return Stats; }

	/** Prints the current room's stats to the Output Log (Playtest.Stats). */
	void PrintCurrentStats() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandlePlayerDamaged(const FDamageInfo& DamageInfo, float FinalDamage);

	UFUNCTION()
	void HandlePlayerDamageBlocked(const FDamageInfo& DamageInfo, float BlockedDamage);

	UFUNCTION()
	void HandlePlayerDeath(AActor* Killer);

	UFUNCTION()
	void HandlePlayerDeathDefied(int32 ChargesRemaining);

	void TryBindPlayer();
	void UnbindPlayer();
	void CacheClassNames();

	/** Ends the tracked room and appends its CSV row (only if it had enemies). Result: Cleared, Died, Quit, Left. */
	void FinishRoom(const TCHAR* Result);
	void WriteCsvRow(const TCHAR* Result) const;
	void LogSummary(const TCHAR* Heading) const;

	double Now() const;
	double GetFightSeconds() const;

	FRoomPlaytestStats Stats;
	bool bTracking = false;
	bool bRowWritten = false;

	TWeakObjectPtr<UHealthComponent> PlayerHealth;
};
