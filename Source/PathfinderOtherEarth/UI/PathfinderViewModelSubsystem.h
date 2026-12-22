// PathfinderViewModelSubsystem.h
// Creates the HUD viewmodels once per local player, registers them in the Global Viewmodel Collection and keeps
// them fed from gameplay. Widgets never cast to the player or find components: in each widget's Viewmodels panel,
// add the viewmodel with Creation Type = Global Viewmodel Collection and the matching name:
//
//   "PlayerVitals" -> UPlayerVitalsViewModel (health, barrier, level, XP)
//   "Currency"     -> UCurrencyViewModel     (gold, Memoria)
//
// Health/XP come from the player pawn's components, so call Bind HUD To Player Pawn once the pawn exists
// (BP_PlayerCharacter → Event BeginPlay, Self). Currency comes from the Meta subsystem and binds automatically.
//
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderViewModelSubsystem.h

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "PathfinderViewModelSubsystem.generated.h"

class UPlayerVitalsViewModel;
class UCurrencyViewModel;
class UHealthComponent;
class UProgressionComponent;

UCLASS()
class PATHFINDEROTHEREARTH_API UPathfinderViewModelSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Points the HUD viewmodels at this pawn's health and progression components. Safe to call again
	 *  (new level, respawn): it unbinds the old pawn first. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|UI", meta = (DisplayName = "Bind HUD To Player Pawn"))
	void BindPlayerPawn(APawn* Pawn);

	/** Same as Bind HUD To Player Pawn, callable from the pawn itself (its controller may not be set yet at
	 *  BeginPlay). Uses the world's first local player — this is a single-player game. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|UI", meta = (DisplayName = "Bind HUD To Pawn (Static)"))
	static void BindHUDToPawn(APawn* Pawn);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI")
	UPlayerVitalsViewModel* GetPlayerVitals() const { return PlayerVitals; }

	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI")
	UCurrencyViewModel* GetCurrency() const { return Currency; }

	static const FName PlayerVitalsContextName;
	static const FName CurrencyContextName;

private:
	void RegisterInGlobalCollection();
	void BindMetaCurrencies();
	void UnbindPawn();

	UFUNCTION()
	void HandleHealthChanged(UHealthComponent* HealthComponent, float CurrentHealth, float MaxHealth);

	UFUNCTION()
	void HandleBarrierChanged(float CurrentBarrier, float MaxBarrier);

	UFUNCTION()
	void HandleXPChanged(float CurrentXP, float XPToNextLevel, int32 Level);

	UFUNCTION()
	void HandleCurrencyChanged(FName CurrencyId, int32 NewAmount, int32 Delta);

	UPROPERTY(Transient)
	TObjectPtr<UPlayerVitalsViewModel> PlayerVitals;

	UPROPERTY(Transient)
	TObjectPtr<UCurrencyViewModel> Currency;

	TWeakObjectPtr<UHealthComponent> BoundHealth;
	TWeakObjectPtr<UProgressionComponent> BoundProgression;

	/** Row names in DT_CurrenciesCPP. */
	FName GoldCurrencyId = TEXT("Gold");
	FName MemoriaCurrencyId = TEXT("Memoria");
};
