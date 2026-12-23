// RunSummarySubsystem.h
// Counts what happens during a run and shows the run-end screen (Defeated / Victory) before the player goes back to camp.
// Lives as long as the Game Instance, so the numbers survive every level change.
//
//   Room Flow calls BeginRun when a run starts, FreezeRun when the player dies, and ShowScreen from End Run.
//   Giving up from the pause menu shows no screen: the player goes straight to camp.
//
// Run.ShowSummary [Won] in the console opens the screen with sample numbers (nothing is saved, Continue just closes it).

#pragma once

#include "CoreMinimal.h"
#include "Items/ItemDefinition.h"
#include "Story/StoryTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "RunSummarySubsystem.generated.h"

struct FDamageInfo;
enum class EEnemyTier : uint8;
class APawn;
class UHealthComponent;
class UInventoryManagerComponent;
class UPathfinderRunSummaryWidget;
class UTexture2D;
class UUserWidget;

/** An accessory or material on the run-end screen. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FRunSummaryItem
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") FText Name;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") TSoftObjectPtr<UTexture2D> Icon;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") EItemRarity Rarity = EItemRarity::None;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") int32 Count = 1;
};

/** Everything the run-end screen shows. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FRunSummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") ERunResult Result = ERunResult::Abandoned;

	/** Empty if the player won, or if it wasn't an enemy. */
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") FText KillerName;

	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") FText ClassName;
	/** Empty without a subclass. */
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") FText SubclassName;

	/** Without pauses and loading. */
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") float Seconds = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") int32 StageNumber = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") FText StageName;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") int32 RoomsCleared = 0;

	/** Normal enemies and champions. Elites and bosses have their own numbers. */
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") int32 EnemiesKilled = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") int32 ElitesKilled = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") int32 BossesKilled = 0;

	/** After the target's Defense. Double: a long run adds up many small hits. */
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") double DamageDealt = 0.0;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") float BiggestHit = 0.f;
	/** After Defense. Health paid for skills or the Blood chest doesn't count. */
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") double DamageTaken = 0.0;

	/** Everything earned, also what was spent again. */
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") int32 GoldEarned = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") int32 MemoriaEarned = 0;

	/** Highest rarity first. */
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") TArray<FRunSummaryItem> Accessories;
	UPROPERTY(BlueprintReadOnly, Category = "Run Summary") TArray<FRunSummaryItem> Materials;
};

UCLASS()
class PATHFINDEROTHEREARTH_API URunSummarySubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	static URunSummarySubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- Called by Room Flow ----

	/** A run started: every number back to 0. */
	void BeginRun();

	/** The run is decided (the player died or used the last portal): the numbers don't change any more. Safe to call twice. */
	void FreezeRun();

	/** The run is over and its numbers were used. */
	void StopRun() { bTracking = false; }

	/** Opens the run-end screen and calls OnContinue when the player presses Continue. False if it couldn't open. */
	bool ShowScreen(const FRunSummary& InSummary, TFunction<void()> OnContinue);

	/** True from opening until Continue. */
	UFUNCTION(BlueprintPure, Category = "Run Summary")
	bool IsScreenOpen() const { return Screen.IsValid(); }

	/** The numbers so far. */
	UFUNCTION(BlueprintPure, Category = "Run Summary")
	const FRunSummary& GetSummary() const { return Summary; }

	FRunSummary& EditSummary() { return Summary; }

	/** Called by the enemy's Enemy Info component. */
	void RecordEnemyKilled(EEnemyTier Tier);

	const APawn* GetPlayerPawn() const;

	/** Made-up numbers to look at the screen with. */
	static FRunSummary MakeSample(ERunResult Result, const AActor* Player);

	// ---- FTickableGameObject: the clock ----
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return bTracking && !bFrozen; }
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual ETickableTickType GetTickableTickType() const override { return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional; }
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(URunSummarySubsystem, STATGROUP_Tickables); }

private:
	/** Listens to this pawn's hits and materials, and stops listening to the previous one. Null = only stop. */
	void ListenToPawn(const APawn* Pawn);
	void HandleContinue();
	void HideOtherScreens(const UUserWidget* Layout);

	UFUNCTION()
	void HandleDealtDamage(AActor* Target, const FDamageInfo& DamageInfo, float FinalDamage);
	UFUNCTION()
	void HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage);
	UFUNCTION()
	void HandleMaterial(TSubclassOf<UItemDefinition> ItemDefinition, int32 Count);
	UFUNCTION()
	void HandleCurrencyEarned(FName CurrencyId, int32 Amount);

	UPROPERTY()
	FRunSummary Summary;

	UPROPERTY()
	TMap<TSubclassOf<UItemDefinition>, int32> MaterialCounts;

	TWeakObjectPtr<const APawn> ListenedPawn;
	TWeakObjectPtr<UHealthComponent> ListenedHealth;
	TWeakObjectPtr<UInventoryManagerComponent> ListenedInventory;

	TWeakObjectPtr<UPathfinderRunSummaryWidget> Screen;
	TFunction<void()> ContinueAction;
	TArray<TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>> HiddenScreens;

	bool bTracking = false;
	bool bFrozen = false;
};
