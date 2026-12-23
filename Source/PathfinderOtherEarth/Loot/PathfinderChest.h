// PathfinderChest.h
// One chest: Basic, Enchanted, Choice or Blood (DT_ChestsCPP). Spawned by the room (Room Rewards component), or placed by hand.
//
//   Locked   the room isn't cleared yet: visible, but no prompt
//   Ready    can be bought. The prompt always shows the price first
//   Choosing Choice chest only: paid and open, but nothing taken yet. Closing the screen keeps it open for later
//   Opened   empty
//
// Health cost (Blood): never kills. With less health than the cost, the player can still open it when the chest offers the
// Low Health Deal: it leaves them at 1 health and uses the better "Blood_LowHealth" rarity odds.
//
// Works without a Blueprint (placeholder model). For real models: make a Blueprint child, set its meshes and use the
// On Chest ... events for effects, then pick it in DT_ChestsCPP, column Chest Class.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/InteractableInterface.h"
#include "Loot/PathfinderLootTypes.h"
#include "PathfinderChest.generated.h"

class UAccessoryManagerComponent;
class UPathfinderChestChoiceWidget;
class UPointLightComponent;
class USphereComponent;
class UStaticMeshComponent;
struct FChestRow;

UENUM(BlueprintType)
enum class EChestState : uint8
{
	Locked,
	Ready,
	Choosing,
	Opened
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnChestStateChanged, APathfinderChest*, Chest, EChestState, NewState);

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API APathfinderChest : public AActor, public IInteractableInterface
{
	GENERATED_BODY()

public:
	APathfinderChest();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (ExposeOnSpawn = "true"))
	EChestType ChestType = EChestType::Basic;

	/** Rooms spawn their chests locked. Untick for a chest placed by hand that can be opened right away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (ExposeOnSpawn = "true"))
	bool bStartsLocked = true;

	/** Lets the player buy the chest. The room calls this when it is cleared. */
	UFUNCTION(BlueprintCallable, Category = "Chest")
	void Unlock();

	UFUNCTION(BlueprintPure, Category = "Chest")
	EChestState GetState() const { return State; }

	/** Gold price in this stage. */
	UFUNCTION(BlueprintPure, Category = "Chest")
	int32 GetGoldCost() const;

	/** Health the player would lose. With the Low Health Deal that is everything except the last point. */
	UFUNCTION(BlueprintPure, Category = "Chest")
	int32 GetHealthCost(const AActor* Opener) const;

	/** True if opening the chest now would leave this player at 1 health, for better odds. */
	UFUNCTION(BlueprintPure, Category = "Chest")
	bool IsLowHealthDeal(const AActor* Opener) const;

	/** Choice chest: the accessories on offer. Empty until it has been paid for. */
	UFUNCTION(BlueprintPure, Category = "Chest")
	const TArray<FName>& GetChoices() const { return Choices; }

	/** Choice chest: takes one of the offered accessories. The others are gone. */
	UFUNCTION(BlueprintCallable, Category = "Chest")
	bool TakeChoice(int32 Index, AActor* Opener);

	/** The compass will listen to this (only chests that aren't Opened are shown). */
	UPROPERTY(BlueprintAssignable, Category = "Chest")
	FOnChestStateChanged OnStateChanged;

	// Interactable
	virtual FInteractionOption GetInteractionOption_Implementation(AActor* Interactor) override;
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FVector GetInteractionLocation_Implementation() override;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	/** For effects in a Blueprint child. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chest")
	void OnChestUnlocked();

	/** Paid for: the lid starts to open. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chest")
	void OnChestOpened();

	UFUNCTION(BlueprintImplementableEvent, Category = "Chest")
	void OnAccessoryGiven(FName AccessoryId, AActor* Opener);

	/** The player can't pay, or there is nothing left to give. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chest")
	void OnChestRefused();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	/** Its pivot must be the hinge: opening turns it by Lid Open Angle. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> LidMesh;

	/** How close the player must be for the prompt. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<USphereComponent> Range;

	/** Gold light while the chest can be bought. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	float LidOpenAngle = 100.f;

	/** Seconds the lid takes to open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "0.01"))
	float LidOpenTime = 0.5f;

private:
	void SetState(EChestState NewState);

	/** Would paying the full health cost kill this player? */
	bool IsTooWeak(const AActor* Opener) const;

	/** The price as text, e.g. "200 gold". */
	FText DescribeCost(const AActor* Opener) const;

	/** 1 = a random accessory, more = the player chooses. Has its own number for the Low Health Deal. */
	int32 GetAccessoriesShown(bool bLowHealthDeal) const;

	const FChestRow& GetRow() const;
	FName GetLowHealthRow() const;

	/** What the player gets: one accessory, or the offer of a Choice chest. Empty = the player can't get anything any more. */
	TArray<FName> RollContents(UAccessoryManagerComponent& Accessories, FName RarityRow, int32 Count) const;

	void Give(FName AccessoryId, AActor* Opener);
	void Refuse();
	void OpenChoiceScreen(AActor* Opener);
	int32 GetStage() const;

	UPROPERTY(Transient)
	TArray<FName> Choices;

	/** Tables, popup and sounds stay loaded as long as the chest exists, so opening it never waits for the disk. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> KeptLoaded;

	TWeakObjectPtr<UPathfinderChestChoiceWidget> ChoiceScreen;
	EChestState State = EChestState::Locked;
	bool bOffersLowHealthDeal = false;
	FRotator LidClosedRotation = FRotator::ZeroRotator;
	float LidAlpha = 0.f;
};
