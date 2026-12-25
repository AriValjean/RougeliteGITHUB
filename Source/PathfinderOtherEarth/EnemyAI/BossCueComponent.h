// BossCueComponent.h
// Everything you hear and see around a boss fight that isn't gameplay: sounds, effects, camera shakes, extra animations, music.
// Add it next to the Boss Fight component and pick DT_BossCuesCPP. One row = one cue: when it plays, what, and where.
// It only listens to the fight and never changes it.
//
// Where to put what:
//   DT_BossCuesCPP     anything that belongs to a moment: a warning growl, an impact, a roar halfway through the intro.
//   Montage notifies   anything that belongs to a frame of an animation: footsteps, the swing of the sword, its trail.
//   Level Sequence     anything in a cinematic you want to place on a timeline (BossCinematicComponent.h).
//   DT_BossesCPP       the music.
//
// A cut short move (stagger, stun, phase change) also stops its warning sounds and the cues that were still to come. A skipped
// intro does the same with the intro's cues.
//
// Console (debug builds): Boss.Cues 1 = show on the right side which cue plays, and which moments have none. Log: LogBossCue.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/PathfinderCombatTypes.h"
#include "EnemyAI/BossTypes.h"
#include "BossCueComponent.generated.h"

class ACharacter;
class APlayerController;
class UAudioComponent;
class UBossCinematicComponent;
class UBossFightComponent;
class UCanvas;
class UDataTable;
class UHealthComponent;
class USoundAttenuation;
class USoundClass;
class USoundConcurrency;
enum class EBossMoment : uint8;
enum class EHitDirection : uint8;

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UBossCueComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBossCueComponent();

	/** Plays every cue of this boss that fits. Move = row in DT_BossMovesCPP, or None. */
	UFUNCTION(BlueprintCallable, Category = "Boss|Cues")
	void PlayCues(EBossCueTrigger Trigger, FName Move, FVector MarkLocation);

	/** How many cues have played in this fight. */
	UFUNCTION(BlueprintPure, Category = "Boss|Cues")
	int32 GetPlayedCount() const { return PlayedCount; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Cues", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.BossCueRow"))
	TObjectPtr<UDataTable> CuesTable;

	/** How sounds get quieter with distance. None = the sound's own setting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Sound")
	TObjectPtr<USoundAttenuation> Attenuation;

	/** Volume group of cues with Voice ticked. The other sounds and the music use the groups in Project Settings -> Game -> Pathfinder UI. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Sound")
	TObjectPtr<USoundClass> VoiceClass;

	/** Limits how many sounds of the same kind play at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Sound")
	TObjectPtr<USoundConcurrency> VoiceConcurrency;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Sound")
	TObjectPtr<USoundConcurrency> EffectConcurrency;

private:
	struct FCue
	{
		FName Id;
		FBossCueRow Row;
		double ReadyTime = 0.0;
		int32 LastSound = INDEX_NONE;
	};

	/** A cue that still has to play: after its Delay, or when its cinematic gets to Moment At. */
	struct FPendingCue
	{
		int32 Cue = INDEX_NONE;
		double Time = 0.0;
		FVector Mark = FVector::ZeroVector;
	};

	struct FRunningSound
	{
		TWeakObjectPtr<UAudioComponent> Audio;
		EBossCueTrigger Trigger = EBossCueTrigger::Start;
	};

	struct FDebugLine
	{
		FString Text;
		double Time = 0.0;
		bool bNothing = false;
	};

	UFUNCTION() void HandleFightStarted();
	UFUNCTION() void HandleMoveStarted(FName Move, float Seconds);
	UFUNCTION() void HandleMarkShown(FName Move, FVector Location);
	UFUNCTION() void HandleMoveHit(FName Move, FVector Location);
	UFUNCTION() void HandlePlayerHit(FName Move, FVector Location);
	UFUNCTION() void HandleOpening(float Seconds);
	UFUNCTION() void HandlePatternCut();
	UFUNCTION() void HandlePhaseChanging(int32 Phase);
	UFUNCTION() void HandleMomentStarted(EBossMoment Moment, float Seconds);
	UFUNCTION() void HandleMomentEnded(EBossMoment Moment, bool bSkipped);
	UFUNCTION() void HandlePoiseBroken(EHitDirection Direction, AActor* Attacker);
	UFUNCTION() void HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage);
	UFUNCTION() void HandleDeath(AActor* Killer);
	UFUNCTION() void HandlePlayerDeath(AActor* Killer);

	static bool IsMoment(EBossCueTrigger Trigger);
	static EBossCueTrigger GetTrigger(EBossMoment Moment);

	void PlayCue(int32 Index, const FVector& Mark);
	void PlayCueSound(FCue& Cue, const FVector& Mark);
	void PlayCueEffect(const FCue& Cue, const FVector& Mark);
	void PlayCueShake(const FCue& Cue, const FVector& Mark);

	/** Drops what is still to come and fades what is playing. */
	void CutShort(TFunctionRef<bool(EBossCueTrigger)> Which);

	/** The component to stick to (null = stay at the location) and the location in the world. */
	USceneComponent* FindPlace(const FBossCueRow& Row, const FVector& Mark, FVector& OutLocation) const;

	/** At null = without distance. The sound isn't owned by the boss, so it can finish when his body is gone. */
	UAudioComponent* PlaySound(USoundBase* Sound, USoundClass* SoundClass, float Volume, float Pitch, const FVector* At, USceneComponent* Follow,
		FName Socket, USoundConcurrency* Concurrency, float FadeIn);

	void UpdateMusic();
	void StartMusic(USoundBase* Sound);
	void StopMusic();
	ACharacter* GetPlayer() const;
	double Now() const;

	void Report(const FString& Text, bool bNothing);
	void DrawDebug(UCanvas* Canvas, APlayerController* PlayerController);

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Body;

	UPROPERTY(Transient)
	TObjectPtr<UBossFightComponent> Fight;

	UPROPERTY(Transient)
	TObjectPtr<UBossCinematicComponent> Cinematic;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> EffectClass;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> MusicClass;

	TArray<FCue> Cues;
	TArray<FPendingCue> Pending;
	TArray<FRunningSound> Running;
	TWeakObjectPtr<UAudioComponent> Voice;
	TWeakObjectPtr<UAudioComponent> Music;
	TWeakObjectPtr<UHealthComponent> PlayerHealth;

	bool bMusicWaiting = false;
	bool bVictoryWaiting = false;
	int32 PlayedCount = 0;

	TArray<FDebugLine> DebugLines; // newest first
	FDelegateHandle DrawHandle;
};
