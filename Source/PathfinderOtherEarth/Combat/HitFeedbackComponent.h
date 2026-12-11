// HitFeedbackComponent.h
// The "juice" a character shows when it takes a hit: a HIT FLASH on its mesh and HITSTOP (a brief freeze).
// Add it to BP_EnemyBase (elites / bosses inherit it). It also works on the player for a flash when hit.
//
// HIT FLASH: an Overlay Material drawn on top of the mesh for Flash Duration, fading out. It uses the mesh's
//   Overlay Material slot, so no enemy material has to change: one M_HitFlash works on every enemy.
//   Hit Flash Material needs a scalar parameter "FlashAmount" (1 = full flash, 0 = invisible) and, optionally, a
//   vector parameter "FlashColor". Crits flash in Critical Flash Color.
// HITSTOP: the freeze length comes with the hit (weapons: the attack slot's Hitstop, melee default 0.06 s).
//   This character freezes; on melee hits the attacker freezes too. Crits and killing blows freeze longer.
//   Min Time Between Hitstops stops rapid hits (full-auto) from freezing this character over and over.
//
// CAMERA SHAKE: when the player's hit lands (melee), crits, kills or staggers this character, the player's
//   camera shakes (Combat Shake Subsystem; shakes set in Project Settings → Game → Pathfinder Combat Feedback).
//   On the player, it shakes the camera when the player gets hit. Camera Shake Multiplier = per character
//   (a boss can shake harder). Everything follows the player's Camera Shake option (0 = off).
//
// Impact VFX and big "kill" effects can hook into the same On Damaged moment later.
//
// Drop into: Source/PathfinderOtherEarth/Combat/HitFeedbackComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/PathfinderCombatTypes.h"
#include "Combat/HitReactionComponent.h"
#include "HitFeedbackComponent.generated.h"

class UHealthComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UMeshComponent;

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UHitFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHitFeedbackComponent();

	/** Plays the hit flash now (Blueprints / skills can call it for non-damage effects too). */
	UFUNCTION(BlueprintCallable, Category = "Hit Feedback")
	void PlayHitFlash(bool bCritical = false);

	// ------------------------------------------------------------------
	// Hit flash
	// ------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Flash")
	bool bEnableHitFlash = true;

	/** Translucent, unlit overlay material with a "FlashAmount" scalar parameter (and optional "FlashColor" vector). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Flash")
	TObjectPtr<UMaterialInterface> HitFlashMaterial;

	/** How long the flash takes to fade out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Flash", meta = (ClampMin = "0.01", ClampMax = "1.0", Units = "s"))
	float FlashDuration = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Flash")
	FLinearColor FlashColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Flash")
	FLinearColor CriticalFlashColor = FLinearColor(1.f, 0.45f, 0.1f);

	// ------------------------------------------------------------------
	// Hitstop
	// ------------------------------------------------------------------

	/** Off = this character never freezes from hits (the attacker can still be frozen by other targets). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Hitstop")
	bool bEnableHitstop = true;

	/** Hitstop length multiplier on critical hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Hitstop", meta = (ClampMin = "1.0", ClampMax = "4.0"))
	float CriticalHitstopMultiplier = 1.5f;

	/** Hitstop length multiplier on the killing blow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Hitstop", meta = (ClampMin = "1.0", ClampMax = "4.0"))
	float KillHitstopMultiplier = 2.f;

	/** Longest freeze any single hit can cause, after multipliers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Hitstop", meta = (ClampMin = "0.0", ClampMax = "0.5", Units = "s"))
	float MaxHitstop = 0.2f;

	/** A new hitstop can't start on this character sooner than this after the last one (no freeze-lock from fast hits). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Hitstop", meta = (ClampMin = "0.0", Units = "s"))
	float MinTimeBetweenHitstops = 0.12f;

	/** How slow frozen actors run (0.02 = almost stopped). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Hitstop", meta = (ClampMin = "0.001", ClampMax = "1.0"))
	float HitstopTimeDilation = 0.02f;

	// ------------------------------------------------------------------
	// Camera shake
	// ------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Camera Shake")
	bool bEnableCameraShake = true;

	/** Scales every shake this character causes (or feels, on the player). Bosses ~1.5. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Feedback|Camera Shake", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float CameraShakeMultiplier = 1.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION()
	void HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage);

	UFUNCTION()
	void HandlePoiseBroken(EHitDirection Direction, AActor* Attacker);

	void ApplyHitstopForHit(const FDamageInfo& DamageInfo, bool bKillingBlow);
	void PlayCameraShakeForHit(const FDamageInfo& DamageInfo, bool bKillingBlow);
	static bool IsPlayerPawn(const AActor* Actor);
	void EndFlash();
	UMeshComponent* GetFlashMesh() const;

	UPROPERTY(Transient)
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(Transient)
	TObjectPtr<UHitReactionComponent> HitReactions;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FlashMID;

	/** The mesh's own overlay material, put back when the flash ends. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> PreviousOverlay;

	bool bFlashing = false;
	float FlashElapsed = 0.f;
	double LastHitstopTime = -1000.0;
};
