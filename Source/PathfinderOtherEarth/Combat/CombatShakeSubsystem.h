// CombatShakeSubsystem.h
// Combat camera shakes: one place that plays the right shake for a combat moment on the player's camera.
//
// Which shake plays for which moment is set in Project Settings → Game → Pathfinder Combat Feedback
// (one Camera Shake Blueprint + a scale per moment). The shake classes are loaded when a level starts, so a
// hit never causes a loading hitch.
//
// Every shake is multiplied by the player's Camera Shake Scale option (Pathfinder Game User Settings,
// 0 = off, 1 = full), so the future Options slider / "reduce camera shake" toggle needs nothing else.
//
// Normally driven by the Hit Feedback component (hits, crits, kills, staggers, player getting hit);
// skills and Blueprints can call Play Combat Shake directly (e.g. a slam landing).
//
// Drop into: Source/PathfinderOtherEarth/Combat/CombatShakeSubsystem.h

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/DeveloperSettings.h"
#include "Camera/CameraShakeBase.h"
#include "CombatShakeSubsystem.generated.h"

/** The combat moments that can shake the camera. */
UENUM(BlueprintType)
enum class ECombatShake : uint8
{
	MeleeHit,      // the player's melee hit lands
	CriticalHit,   // any critical hit by the player
	Kill,          // the player's killing blow
	Stagger,       // the player broke an enemy's poise
	PlayerHit      // the player took damage
};

/** One shake setting: which Camera Shake Blueprint and how strong. */
USTRUCT(BlueprintType)
struct FCombatShakeEntry
{
	GENERATED_BODY()

	/** Camera Shake Blueprint (child of Camera Shake Base). Empty = no shake for this moment. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera Shake")
	TSoftClassPtr<UCameraShakeBase> Shake;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera Shake", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float Scale = 1.f;
};

/** Project Settings → Game → Pathfinder Combat Feedback. Saved to Config/DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Pathfinder Combat Feedback"))
class PATHFINDEROTHEREARTH_API UCombatFeedbackSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Small, quick shake when a melee hit lands (ranged hits don't shake unless they crit or kill). */
	UPROPERTY(Config, EditAnywhere, Category = "Camera Shake")
	FCombatShakeEntry MeleeHit;

	UPROPERTY(Config, EditAnywhere, Category = "Camera Shake")
	FCombatShakeEntry CriticalHit;

	UPROPERTY(Config, EditAnywhere, Category = "Camera Shake")
	FCombatShakeEntry Kill;

	UPROPERTY(Config, EditAnywhere, Category = "Camera Shake")
	FCombatShakeEntry Stagger;

	UPROPERTY(Config, EditAnywhere, Category = "Camera Shake")
	FCombatShakeEntry PlayerHit;

	/** Master multiplier for every combat shake (design-side; the player's own option multiplies on top). */
	UPROPERTY(Config, EditAnywhere, Category = "Camera Shake", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float GlobalShakeScale = 1.f;

	const FCombatShakeEntry& GetEntry(ECombatShake Type) const;
};

UCLASS()
class PATHFINDEROTHEREARTH_API UCombatShakeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Plays the shake for this moment on the camera of the player who controls ForActor (the player's pawn
	 * or controller). Does nothing for AI, or when the player's Camera Shake Scale option is 0.
	 * Scale Multiplier lets a big enemy or a heavy skill shake harder.
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat|Camera Shake", meta = (WorldContext = "WorldContextObject"))
	static void PlayCombatShake(const UObject* WorldContextObject, ECombatShake Type, AActor* ForActor, float ScaleMultiplier = 1.f);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void PlayShakeInternal(ECombatShake Type, AActor* ForActor, float ScaleMultiplier);

	/** Hard references to the loaded shake classes (index = ECombatShake), kept so they stay in memory. */
	UPROPERTY(Transient)
	TArray<TSubclassOf<UCameraShakeBase>> LoadedShakes;
};
