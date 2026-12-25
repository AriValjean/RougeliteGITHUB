// BossCinematicComponent.h
// The three big moments of a boss fight: the intro, the phase change and the final blow.
// Add it next to the Boss Fight component, which starts each moment at the right time. How long they last is in DT_BossesCPP.
//
// Who does what:
//   Level Sequences   the camera. They are filmed around the boss: 0, 0, 0 is the ground under its feet and +X is where it
//                     looks, so they work wherever it stands. They are sped up or slowed down to last as long as the table says.
//                     They can also hold his animations, effects and sounds: tag his binding in the sequence "Boss" and it is
//                     swapped for the real boss when it plays. Then tick "... Sequence Moves Body", so the code leaves his body alone.
//   DT_BossCuesCPP    sounds, effects and shakes that don't need a timeline (Boss Cue component).
//   This component    everything that stays after the camera is back (night sky, broken shell) and everything that has to
//                     be right: the player can't act or be hurt during a moment and always gets the controls back.
//
// Every part is optional: a boss without an Intro Sequence simply has no intro, and so on.
// The first time a player meets a boss its intro can't be skipped; after that it can (saved in the meta save).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnemyAI/BossTypes.h"
#include "BossCinematicComponent.generated.h"

class ACharacter;
class ALevelSequenceActor;
class APlayerController;
class SWidget;
class UAnimSequenceBase;
class UDecalComponent;
class UExponentialHeightFogComponent;
class ULevelSequence;
class ULevelSequencePlayer;
class ULightComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraSystem;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EBossMoment : uint8
{
	None,
	Intro,
	PhaseChange UMETA(DisplayName = "Phase Change"),
	FinalBlow   UMETA(DisplayName = "Final Blow")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossMomentSignature, EBossMoment, Moment, float, Seconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossMomentEndedSignature, EBossMoment, Moment, bool, bSkipped);

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UBossCinematicComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBossCinematicComponent();

	// ---------- Used by the Boss Fight component ----------

	void SetBossRow(const FBossRow& Row) { Boss = Row; }

	bool HasIntro() const { return IntroSequence != nullptr && Boss.IntroTime > 0.f; }
	bool HasFinalBlow() const { return FinalBlowSequence != nullptr && Boss.FinalBlowTime > 0.f; }

	float GetFinalBlowTime() const { return Boss.FinalBlowTime; }

	/** Each returns false if this boss doesn't have that moment. */
	bool PlayIntro();
	bool PlayPhaseChange();
	bool PlayFinalBlow();

	/** Debug: plays the intro or the final blow again on a living boss, and puts everything back afterwards. */
	bool Replay(EBossMoment Which);

	/** True while a moment is running. */
	UFUNCTION(BlueprintPure, Category = "Boss|Cinematic")
	bool IsPlaying() const { return Moment != EBossMoment::None; }

	UFUNCTION(BlueprintPure, Category = "Boss|Cinematic")
	EBossMoment GetMoment() const { return Moment; }

	/** How far the running moment is, 0 to 1. */
	UFUNCTION(BlueprintPure, Category = "Boss|Cinematic")
	float GetProgress() const;

	/** True if the player has seen this boss's intro before. */
	UFUNCTION(BlueprintPure, Category = "Boss|Cinematic")
	bool CanSkip() const;

	/** Ends the running intro now, with everything in its final state. */
	UFUNCTION(BlueprintCallable, Category = "Boss|Cinematic")
	void SkipIntro();

	/** 0 = day, 1 = night. */
	UFUNCTION(BlueprintPure, Category = "Boss|Cinematic")
	float GetNight() const { return Night; }

	/** A moment started: sound, music and extra effects go here. */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossMomentSignature OnMomentStarted;

	/** A moment is over. Skipped = it was cut short. */
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events")
	FOnBossMomentEndedSignature OnMomentEnded;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---------- Cameras ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Cameras")
	TObjectPtr<ULevelSequence> IntroSequence;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Cameras")
	TObjectPtr<ULevelSequence> PhaseChangeSequence;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Cameras")
	TObjectPtr<ULevelSequence> FinalBlowSequence;

	/** The Intro Sequence animates his body: he is on the ground from its first frame, and he doesn't rise by himself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Cameras")
	bool bIntroSequenceMovesBody = false;

	/** The Final Blow Sequence animates his body: the Kneel Animation isn't played. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Cameras")
	bool bFinalBlowSequenceMovesBody = false;

	// ---------- Intro ----------

	/** Star pattern that spreads over the ground under the boss (domain Deferred Decal). Parameters: Progress, Opacity (0 to 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Intro")
	TObjectPtr<UMaterialInterface> MandalaMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Intro", meta = (ClampMin = "100.0", Units = "cm"))
	float MandalaRadius = 900.f;

	/** Before the fight the body waits this far under the ground, out of sight. The intro brings it up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Intro", meta = (ClampMin = "0.0", Units = "cm"))
	float RiseDepth = 650.f;

	// ---------- Night sky ----------

	/** A big dome of stars around the arena. Parameter: Night (0 to 1). None = the lights still change. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Night")
	TObjectPtr<UMaterialInterface> StarDomeMaterial;

	/** A sphere 100 cm wide. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Night")
	TObjectPtr<UStaticMesh> StarDomeMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Night", meta = (ClampMin = "1000.0", Units = "cm"))
	float StarDomeRadius = 30000.f;

	/** Sun, sky light and fog at night, compared with the level's own strength. They have to be Movable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Night", meta = (ClampMin = "0.0"))
	float NightSun = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Night", meta = (ClampMin = "0.0"))
	float NightSkyLight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Night", meta = (ClampMin = "0.0"))
	float NightFog = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Night")
	FLinearColor NightColor = FLinearColor(0.45f, 0.55f, 1.f);

	// ---------- Phase change ----------

	/** What is under the stone shell: these materials replace the body's when it shatters, in slot order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Phase Change")
	TArray<TObjectPtr<UMaterialInterface>> Phase2Materials;

	// ---------- Final blow ----------

	/** Falling to his knees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Final Blow")
	TObjectPtr<UAnimSequenceBase> KneelAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Final Blow")
	FName AnimationSlot = TEXT("DefaultSlot");

	// ---------- Effects (all optional) ----------

	/** Dust and light where he comes up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Effects")
	TObjectPtr<UNiagaraSystem> RiseEffect;

	/** The stone shell shatters, and the chest star breaks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Effects")
	TObjectPtr<UNiagaraSystem> BurstEffect;

	/** Starlight rising from the body. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Effects")
	TObjectPtr<UNiagaraSystem> StarlightEffect;

private:
	/** A light and what it was like by day. */
	struct FDayLight
	{
		TWeakObjectPtr<ULightComponent> Light;
		float Intensity = 0.f;
		FLinearColor Color = FLinearColor::White;
	};

	void Begin(EBossMoment NewMoment, float Seconds, ULevelSequence* Sequence);
	void Finish(bool bSkipped = false);
	void UpdateIntro(float Alpha);
	void UpdatePhaseChange(float Alpha);
	void UpdateFinalBlow(float Alpha);

	/** True once per moment, when Alpha passes At. Index = a different number per use inside a moment. */
	bool Passed(int32 Index, float Alpha, float At);

	void StartCamera(ULevelSequence* Sequence, float Seconds);
	void StopCamera();
	void LockPlayer();
	void UnlockPlayer();
	void ShowSkipHint();
	void HideSkipHint();
	bool IsSkipPressed() const;

	void SetRise(float Alpha);
	void SetGlow(float Glow) const;
	void ShatterShell();
	void SpawnEffect(UNiagaraSystem* Effect, const FVector& Location) const;
	FVector GetFeet() const;
	FVector GetChest() const;
	FName GetBossId() const;

	void FindDayLights();
	void UpdateNight(float DeltaTime);
	void ApplyNight();
	void UpdateMandala(float DeltaTime);

	void StartSlowMotion();
	void EndSlowMotion();

	double Now() const;

	UPROPERTY(Transient)
	FBossRow Boss;

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Body;

	UPROPERTY(Transient)
	TObjectPtr<ALevelSequenceActor> SequenceActor;

	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> SequencePlayer;

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> Mandala;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MandalaMID;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> StarDome;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StarDomeMID;

	EBossMoment Moment = EBossMoment::None;
	double MomentStart = 0.0;
	float MomentTime = 0.f;
	uint32 PassedMarks = 0;
	bool bReplay = false;

	FVector MeshHome = FVector::ZeroVector;
	bool bUnderground = false;

	// ---------- Night ----------
	TArray<FDayLight> DayLights;
	TWeakObjectPtr<USkyLightComponent> SkyLight;
	float DaySkyLight = 1.f;
	TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
	float DayFog = 0.f;
	float Night = 0.f;
	float NightTarget = 0.f;
	float NightFadeTime = 1.f;

	float MandalaOpacity = 0.f;
	bool bMandalaFading = false;

	// ---------- What was taken from the player ----------
	bool bPlayerLocked = false;
	TWeakObjectPtr<APlayerController> LockedController;
	TWeakObjectPtr<ACharacter> LockedPlayer;

	bool bSlowMotion = false;
	double SlowMotionEnds = 0.0;

	TSharedPtr<SWidget> SkipHint;
};
