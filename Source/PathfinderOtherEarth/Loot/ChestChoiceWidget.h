// ChestChoiceWidget.h
// The Choice chest's screen: the accessories side by side, the player takes one. Pauses the game while it is open.
// Mouse: click a card. Keyboard: 1 / 2 / 3, or arrows and Enter. Escape or gamepad B: decide later, the chest stays open.
//
// The look is built in C++. To design your own: make a Widget Blueprint with this parent class, build the cards from
// Get Choices (On Choices Ready event), call Choose, and pick it in Project Settings > Game > Room Rewards > Choice Widget Class.

#pragma once

#include "CoreMinimal.h"
#include "UI/PathfinderActivatableWidget.h"
#include "ChestChoiceWidget.generated.h"

class APathfinderChest;
class UButton;
class UHorizontalBox;
class UTexture2D;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderChestChoiceWidget : public UPathfinderActivatableWidget
{
	GENERATED_BODY()

public:
	UPathfinderChestChoiceWidget(const FObjectInitializer& ObjectInitializer);

	void ShowChest(APathfinderChest* InChest, AActor* InOpener);

	/** True from opening until it is closed, including while it fades in. */
	bool IsShowing(const APathfinderChest* InChest) const { return InChest && Chest.Get() == InChest; }

	/** Accessory row names on offer. */
	UFUNCTION(BlueprintPure, Category = "Chest")
	TArray<FName> GetChoices() const;

	/** Takes this accessory and closes the screen. */
	UFUNCTION(BlueprintCallable, Category = "Chest")
	void Choose(int32 Index);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnDeactivated() override;
	virtual bool NativeOnHandleBackAction() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** The chest is known: fill your own layout here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chest")
	void OnChoicesReady();

private:
	void BuildDefaultLayout();
	void AddCard(int32 Index, FName AccessoryId);
	void StyleCard(int32 Index, bool bSelected);

	UFUNCTION()
	void HandleCard0() { Choose(0); }
	UFUNCTION()
	void HandleCard1() { Choose(1); }
	UFUNCTION()
	void HandleCard2() { Choose(2); }

	TWeakObjectPtr<APathfinderChest> Chest;
	TWeakObjectPtr<AActor> Opener;

	/** Only with the built-in look. */
	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> CardRow;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> Cards;

	TArray<FLinearColor> CardColors;
	int32 SelectedCard = INDEX_NONE;
};
