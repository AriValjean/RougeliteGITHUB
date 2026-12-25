// BossFightComponent.h
// Makes an enemy fight in patterns: fixed chains of moves with a warning each, and an opening for the player at the end.
// Add it to a boss or elite Blueprint (child of BP_EnemyBase) and pick its row and tables. The enemy's own Attacks list is
// then ignored; its StateTree (ST_EnemyMelee) keeps doing the walking.
//
// The fight:
//   Waiting       stands still (underground if it has an intro) and can't be hurt until the player enters the arena (Arena Trigger).
//   Starting      the intro (Boss Cinematic component), or Start Delay without one.
//   Ready         walks up to the player until a pattern fits (rules: BossPatternPicker.h).
//   Move          one move after another: warning, hit. The shapes and hits are Boss Strike actors.
//   Opening       stands open. The pressure meter doesn't fill, so attacking now is always safe.
//   Phase change  at Phase 2 Health: throws the player back, can't be hurt, then uses its phase 2 patterns.
// It never starts a move while the player is knocked down, so standing up is always fair.
// A stun, a stagger or a player in stealth cuts a pattern short, like any enemy attack.
//
// Sounds, effects, camera shakes and music: the Boss Cue component (BossCueComponent.h), fed by DT_BossCuesCPP.
// Blueprint hooks for anything else: the On ... events below. A mesh component with the tag PressureGlow gets the
// material parameter "Glow" (0 to 1) from the pressure meter, so the player sees the push coming.
//
// Console (debug builds): Boss.Start, Boss.Phase2, Boss.Move <row in DT_BossMovesCPP>, Boss.Print,
// Boss.Moment <Intro|PhaseChange|FinalBlow> (replays a cinematic), Boss.Cues <0|1> (BossCueComponent.h),
// Boss.DebugText <0|1> (what it is casting, top left corner: BossDebugText.h)

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/PathfinderCombatTypes.h"
#include "EnemyAI/BossTypes.h"
#include "BossFightComponent.generated.h"

class AAIController;
class ABossStrike;
class ACharacter;
class AEnemyCharacterBase;
class UBossCinematicComponent;
class UHealthComponent;
class UMaterialInterface;
enum class EBossMoment : uint8;

UENUM(BlueprintType)
enum class EBossState : uint8
{
	Waiting,
	Starting,
	Ready,
	Move,
	Opening,
	PhaseChange UMETA(DisplayName = "Phase Change"),
	Dead
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossEventSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossMoveSignature, FName, Move, float, Seconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossStrikeSignature, FName, Move, FVector, Location);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossOpeningSignature, float, Seconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossPhaseSignature, int32, Phase);

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UBossFightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBossFightComponent();

	/** Starts the fight. Called by itself when the player enters the arena. */
	UFUNCTION(BlueprintCallable, Category = "Boss")
	void StartFight();

	UFUNCTION(BlueprintPure, Category = "Boss")
	EBossState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Boss")
	int32 GetPhase() const { return Phase; }

	/** 0 to 1. At 1 the push comes after the current pattern. */
	UFUNCTION(BlueprintPure, Category = "Boss")
	float GetPressure() const { return Pressure; }

	/** The pattern running now, or the last one. */
	UFUNCTION(BlueprintPure, Category = "Boss")
	FName GetCurrentPattern() const { return CurrentPattern; }

	/** Row name in DT_BossesCPP. */
	FName GetBossName() const { return BossRow.RowName; }

	/** Loaded when the fight component begins play. */
	const FBossRow& GetBossRow() const { return Boss; }

	// ---------- Used by the enemy (AEnemyCharacterBase) ----------

	/** True if a pattern fits right now. */
	bool WantsToAttack() const;

	/** Starts the pattern that fits. */
	bool StartPattern();

	/** The attack was cut short (stun, stagger, death, player in stealth, phase change). */
	void HandleInterrupted();

	// ---------- Debug ----------

	/** The next pattern is just this move. */
	bool ForceMove(FName Move);

	/** Plays a cinematic again. After a final blow the boss gets back up. */
	bool ReplayMoment(EBossMoment Moment);
	FString Describe() const;

	// ---------- Events ----------

	/** The player entered the arena. */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossEventSignature OnFightStarted;

	/** A move's warning began. Seconds = until the hit. */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossMoveSignature OnMoveStarted;

	/** One hit of the move shows where it will land. A move with three hits does this three times. */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossStrikeSignature OnMarkShown;

	/** One hit landed, whether or not it caught the player. A Growing Ring starts to grow. */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossStrikeSignature OnMoveHit;

	/** The player was hurt by a move. */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossStrikeSignature OnPlayerHit;

	/** The running move or opening was cut short: stagger, stun, player in stealth, phase change, death. */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossEventSignature OnPatternCut;

	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossOpeningSignature OnOpeningStarted;

	/** The phase change began (Phase = the new one). */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossPhaseSignature OnPhaseChanging;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Row in DT_BossesCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (RowType = "/Script/PathfinderOtherEarth.BossRow"))
	FDataTableRowHandle BossRow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.BossMoveRow"))
	TObjectPtr<UDataTable> MovesTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.BossPatternRow"))
	TObjectPtr<UDataTable> PatternsTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss")
	TSubclassOf<ABossStrike> StrikeClass;

	/** Laid over the boss during the warning of moves without a mark on the ground (weapon swings). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Look")
	TObjectPtr<UMaterialInterface> WarningOverlay;

	/** Laid over the boss while it stands open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Look")
	TObjectPtr<UMaterialInterface> OpeningOverlay;

private:
	struct FPattern
	{
		FName Id;
		FBossPatternRow Row;
		double ReadyTime = 0.0;
	};

	UFUNCTION()
	void HandleArenaEntered();

	UFUNCTION()
	void HandleHealthChanged(UHealthComponent* HealthComponent, float CurrentHealth, float MaxHealth);

	UFUNCTION()
	void HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage);

	UFUNCTION()
	void HandleDeath(AActor* Killer);

	void FindArena();
	void LoadRows();

	double Now() const;
	void SetState(EBossState NewState);
	AAIController* GetAI() const;
	ACharacter* GetTarget() const;
	float GetTargetDistance() const;
	bool IsPlayerDown() const;
	void SetAIPaused(bool bPause);
	void UpdateSituation(float DeltaTime);
	FName PickPattern() const;

	void StartNextMove();
	void SpawnStrike();
	void HandleStrikeResolved(bool bHit, FName MoveId, FVector Location);
	void HandleStrikeHitPlayer(FName MoveId, FVector Location);
	void FinishMove();
	void StartOpening(float Seconds);
	void FinishPattern();
	void StartPhaseChange();

	void StartStep();
	void StartLeap(const FVector& Ground);
	void UpdateLeap();
	void EndLeap();
	void StopStep();
	void PlayMoveMontage();
	void SetOverlay(UMaterialInterface* Material);
	void UpdateGlow() const;
	FVector FindGround(const FVector& Near) const;

	UPROPERTY(Transient)
	TObjectPtr<AEnemyCharacterBase> Enemy;

	UPROPERTY(Transient)
	TObjectPtr<UHealthComponent> Health;

	/** Optional: intro, phase change and final blow. */
	UPROPERTY(Transient)
	TObjectPtr<UBossCinematicComponent> Cinematic;

	UPROPERTY(Transient)
	FBossRow Boss;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ABossStrike>> Strikes;

	TArray<FPattern> Patterns;
	mutable FRandomStream Random;

	EBossState State = EBossState::Waiting;
	double StateTime = 0.0;
	bool bIntroPlayed = false;
	int32 Phase = 1;
	bool bPhaseChangePending = false;
	bool bAIPaused = false;

	float Pressure = 0.f;
	float SecondsFar = 0.f;
	float SecondsNotClose = 0.f;
	double LastHitTime = -100.0;
	double NextPatternTime = 0.0;
	double OpeningEnds = 0.0;

	// ---------- The running pattern ----------
	FName CurrentPattern;
	FBossPatternRow Pattern;
	int32 MoveIndex = INDEX_NONE;
	bool bFirstMoveHit = false;
	FName ForcedMove;

	// ---------- The running move ----------
	FBossMoveRow Move;
	double MoveStart = 0.0;
	double MoveHitDone = -1.0;
	int32 StrikesSpawned = 0;
	int32 StrikesResolved = 0;
	bool bMoveHit = false;
	FVector LastMark = FVector::ZeroVector;

	// ---------- Movement during a move ----------
	uint16 StepId = 0;
	bool bLeaping = false;
	FVector LeapFrom = FVector::ZeroVector;
	FVector LeapTo = FVector::ZeroVector;
};
