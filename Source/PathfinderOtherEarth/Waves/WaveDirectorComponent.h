// WaveDirectorComponent.h
// Lives on ARoomDirector (so every BP_RoomDirector has one). Runs Generated Waves in Combat rooms:
//   - Each wave has the same budget and 6 to 8 enemies: more credits buy TOUGHER enemies, not a bigger crowd (WavePlanner.h).
//   - Every room has at least one Rusher and one Ranged enemy (Required Roles). At most a few of each special role
//     are alive at once (Max Alive Per Role); extra ones wait their turn.
//   - Waves overlap: the next wave starts once the current wave is fully spawned and its living enemies are worth
//     Next Wave Threshold or less of what the wave cost.
//   - Never more than Max Alive Enemies at once. Spawns are staggered (Spawn Interval) and telegraphed (Telegraph Time).
//   - Some rooms have one Champion (chance and first room are set per stage in DT_StagesCPP).
//   - If the level has an Arena Trigger, nothing starts until the player enters the arena.
//   - The room can't clear until every wave has spawned and every enemy is dead.
//
// Budget per wave, rolled once per room:
//   stage row has Room Budgets -> a random number in the range for this combat room x the room row's Budget Multiplier
//   otherwise                  -> Base Credits Per Wave x Difficulty's Credit Multiplier x the room row's Budget Multiplier
//
// Testing: Waves.ForceCombatRoom 3 makes any room fight like the stage's third combat room (enter it afterwards);
//          Waves.ForceChampion 1 puts a champion in every room; Room.KillEnemies kills everything alive.
//
// Cards / squads come from DT_EnemyCardsCPP / DT_SquadsCPP, filtered by the current stage.
// Rolls use the run's seeded stream (Room Flow Subsystem), so a seed reproduces the waves too.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Waves/WaveTypes.h"
#include "WaveDirectorComponent.generated.h"

class ASpawnPoint;
class UDataTable;
class UNiagaraSystem;
class URoomFlowSubsystem;
struct FStreamableHandle;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWaveStartedSignature, int32, WaveNumber, int32, WaveCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSpawnTelegraphSignature, FVector, Location, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAllWavesSpawnedSignature);

/** A squad that's valid in this room, with its members resolved. */
struct FWaveSquadEntry
{
	FName Id;
	TArray<TPair<FName, int32>> Members; // card ID, count
	float Weight = 1.f;
	int32 Cost = 0;
};

/** An enemy bought but not spawned yet. Members of one squad share a Group ID (and so a spawn point). */
struct FWavePendingSpawn
{
	FName CardId;
	int32 GroupId = 0;
	int32 WaveNumber = 0;
	bool bChampion = false;
	int32 Cost = 0;
};

/** An enemy this director spawned. */
struct FWaveSpawnedEnemy
{
	TWeakObjectPtr<AActor> Actor;
	int32 WaveNumber = 0;
	int32 Cost = 0;
	EEnemyRole Role = EEnemyRole::Melee;
};

UCLASS(ClassGroup = (Room), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UWaveDirectorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWaveDirectorComponent();

	/** Called by the Room Director once placed enemies are gathered.
	 *  Starts waves only if this is a Combat room set to Generated Waves in DT_RoomsCPP.
	 *  Wait For Arena: get everything ready, but hold the first wave until Notify Arena Entered. */
	void TryStartEncounter(bool bWaitForArena = false);

	/** The player entered the arena: start the first wave. */
	void NotifyArenaEntered();

	/** Called by the Room Director whenever a registered enemy dies. */
	void NotifyEnemyDied();

	/** True from the start of the encounter until the last wave has fully spawned. The room can't clear while this is true. */
	UFUNCTION(BlueprintPure, Category = "Waves")
	bool IsEncounterActive() const { return bEncounterActive; }

	/** True while everything is ready but the player hasn't entered the arena yet. */
	UFUNCTION(BlueprintPure, Category = "Waves")
	bool IsWaitingForArena() const { return bWaitingForArena; }

	/** 1-based wave currently running (0 before the first wave). */
	UFUNCTION(BlueprintPure, Category = "Waves")
	int32 GetCurrentWave() const { return CurrentWave; }

	UFUNCTION(BlueprintPure, Category = "Waves")
	int32 GetWaveCount() const { return WaveCount; }

	/** Fired when a wave is bought and starts spawning. Use for a "Wave 2/3" UI or a sound sting. */
	UPROPERTY(BlueprintAssignable, Category = "Waves|Events")
	FOnWaveStartedSignature OnWaveStarted;

	/** Fired where an enemy is about to appear, Duration seconds before it does. Hook your own telegraph VFX/SFX here. */
	UPROPERTY(BlueprintAssignable, Category = "Waves|Events")
	FOnSpawnTelegraphSignature OnSpawnTelegraph;

	/** Fired once the last wave has fully spawned (the room clears when those enemies die). */
	UPROPERTY(BlueprintAssignable, Category = "Waves|Events")
	FOnAllWavesSpawnedSignature OnAllWavesSpawned;

	// ---------- Data ----------

	/** DT_EnemyCardsCPP (row type Enemy Spawn Card). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Data", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.EnemySpawnCard"))
	TObjectPtr<UDataTable> EnemyCardTable;

	/** DT_SquadsCPP (row type Squad Card). Optional: without it the director only buys single cards. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Data", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.SquadCard"))
	TObjectPtr<UDataTable> SquadTable;

	// ---------- Budget ----------

	/** Credits each wave gets at Difficulty Level 1. Only used by stages without Room Budgets in DT_StagesCPP.
	 *  Scaling by stage / room now lives in Project Settings → Game → Difficulty (Credits Per Level). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Budget", meta = (ClampMin = "1"))
	int32 BaseCreditsPerWave = 60;

	// ---------- Wave make-up ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Make-up", meta = (ClampMin = "1"))
	int32 MinEnemiesPerWave = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Make-up", meta = (ClampMin = "1"))
	int32 MaxEnemiesPerWave = 8;

	/** Most enemies of a role alive at once. Roles that aren't listed have no limit of their own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Make-up")
	TMap<EEnemyRole, int32> MaxAlivePerRole;

	/** Roles every room must have. They are bought in the first wave. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Make-up")
	TArray<EEnemyRole> RequiredRoles;

	/** What a Champion costs compared with the normal enemy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Make-up", meta = (ClampMin = "1.0"))
	float ChampionCostMultiplier = 2.5f;

	// ---------- Pacing ----------

	/** Next wave starts when the current wave's living enemies are worth this fraction of its cost or less (0.5 = half left). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Pacing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NextWaveThreshold = 0.5f;

	/** Waves never start closer together than this (seconds), so they can't all dump at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Pacing", meta = (ClampMin = "0.0"))
	float MinTimeBetweenWaves = 2.f;

	/** Most enemies alive (plus telegraphing) at once. Extra spawns wait until there's room. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Pacing", meta = (ClampMin = "1"))
	int32 MaxAliveEnemies = 10;

	/** Seconds between individual spawns, so a wave pours in instead of popping in on one frame. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Pacing", meta = (ClampMin = "0.01"))
	float SpawnInterval = 0.15f;

	// ---------- Telegraph ----------

	/** Seconds the warning shows before the enemy appears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Telegraph", meta = (ClampMin = "0.0"))
	float TelegraphTime = 1.f;

	/** Optional Niagara effect played at each spawn spot during the telegraph (e.g. a glowing ground circle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Telegraph")
	TObjectPtr<UNiagaraSystem> TelegraphEffect;

	/** Development builds: draw a red debug sphere at each telegraph (placeholder until the VFX exists). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Telegraph")
	bool bDrawDebugTelegraph = true;

	// ---------- Spawn points ----------

	/** Spawn points closer than this (cm) to the player are skipped when any farther point exists. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves|Spawn Points", meta = (ClampMin = "0.0"))
	float MinPlayerDistance = 800.f;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	URoomFlowSubsystem* GetRoomFlow() const;
	FRandomStream& GetStream();

	void BuildPools(FName StageId, int32 RoomInStage);
	void OnClassesLoaded();

	void StartNextWave();
	int32 BuyWave(int32 WaveNumber);

	void ProcessQueue();
	void FinishSpawn(FWavePendingSpawn Entry, FVector Location);

	/** Alive plus telegraphing enemies of a role. */
	int32 GetFieldCount(EEnemyRole Role);

	/** Index of the first queued enemy whose role still has room on the field, or INDEX_NONE. */
	int32 FindSpawnableIndex();

	EEnemyRole GetRole(FName CardId) const;

	/** Picks the spawn point for a group. The one function the EQS upgrade will replace. */
	ASpawnPoint* ChooseSpawnPoint(ESpawnPointType Type);

	void CheckProgress();
	void EvaluateNextWave();
	void FinishEncounter();

	int32 GetAliveCount();
	int32 GetAliveCreditsInWave(int32 WaveNumber);
	static bool IsEnemyAlive(const AActor* Enemy);

	bool bEncounterActive = false;
	bool bClassesLoaded = false;
	bool bWaitingForArena = false;

	int32 WaveCount = 0;
	int32 CurrentWave = 0;
	int32 CurrentWaveSpent = 0;
	int32 ChampionWave = 0; // 0 = no champion in this room
	int32 Telegraphing = 0;
	TMap<EEnemyRole, int32> TelegraphingRoles;
	int32 NextGroupId = 0;
	float WaveBudget = 0.f;
	float LastWaveStartTime = 0.f;

	/** Every card this room may spawn (singles + squad members). */
	TMap<FName, FEnemySpawnCard> Cards;

	/** Cards the director may buy on their own in this room. */
	TArray<FName> SingleCards;

	TArray<FWaveSquadEntry> Squads;
	TArray<FWavePendingSpawn> Queue;
	TArray<FWaveSpawnedEnemy> Spawned;

	TArray<TWeakObjectPtr<ASpawnPoint>> SpawnPoints;
	TMap<int32, TWeakObjectPtr<ASpawnPoint>> GroupPoints;

	FTimerHandle QueueTimer;
	FTimerHandle NextWaveTimer;

	/** Keeps the enemy classes loaded while the room is running. */
	TSharedPtr<FStreamableHandle> LoadHandle;

	/** Only used if there's no Room Flow Subsystem. */
	FRandomStream FallbackStream;
};
