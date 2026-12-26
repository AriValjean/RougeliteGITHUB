// PlayerVitalsViewModel.h
// Viewmodel for the player's health and barrier. The HUD binds to these fields in UMG (View Bindings)
// and never touches UHealthComponent itself.
// Fed by UPathfinderViewModelSubsystem; widgets find it in the Global Viewmodel Collection under "PlayerVitals".
//
// Drop into: Source/PathfinderOtherEarth/UI/ViewModels/PlayerVitalsViewModel.h

#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "PlayerVitalsViewModel.generated.h"

UCLASS(BlueprintType)
class PATHFINDEROTHEREARTH_API UPlayerVitalsViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	// ---- Setters (C++ only; the viewmodel subsystem calls these) ----
	void SetHealth(float InCurrent, float InMax);
	void SetBarrier(float InBarrier);

	// ---- Raw values ----
	float GetCurrentHealth() const { return CurrentHealth; }
	float GetMaxHealth() const { return MaxHealth; }
	float GetBarrier() const { return Barrier; }

	// ---- Ready-to-show values (bind these in UMG) ----

	/** Current / Max (0..1) for the health bar fill. */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Vitals")
	float GetHealthPercent() const;

	/** Barrier / Max Health (0..1), so the barrier segment lines up with the health bar. */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Vitals")
	float GetBarrierPercent() const;

	/** "143 / 180", whole numbers (Format Health Pair). */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Vitals")
	FText GetHealthText() const;

	/** "Barrier 36", empty when there is no barrier. */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Vitals")
	FText GetBarrierText() const;

	/** True while any barrier is up (show/hide the barrier segment). */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Vitals")
	bool HasBarrier() const { return Barrier > 0.f; }

private:
	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Vitals", meta = (AllowPrivateAccess = "true"))
	float CurrentHealth = 0.f;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Vitals", meta = (AllowPrivateAccess = "true"))
	float MaxHealth = 0.f;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Vitals", meta = (AllowPrivateAccess = "true"))
	float Barrier = 0.f;
};
