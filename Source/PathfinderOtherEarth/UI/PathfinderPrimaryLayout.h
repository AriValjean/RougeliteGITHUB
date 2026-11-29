// The one root widget on screen. It owns a CommonUI widget stack per layer (Game, GameMenu, Menu, Modal).
// Make a Widget Blueprint from this class with four Common Activatable Widget Stacks named exactly:
// GameLayer, GameMenuLayer, MenuLayer, ModalLayer.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GameplayTagContainer.h"
#include "PathfinderPrimaryLayout.generated.h"

class UCommonActivatableWidget;
class UCommonActivatableWidgetStack;
class UCommonActivatableWidgetContainerBase;

UCLASS(Abstract)
class PATHFINDEROTHEREARTH_API UPathfinderPrimaryLayout : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** Creates WidgetClass on top of the layer's stack and activates it. Returns the new widget. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|UI", meta = (DeterminesOutputType = "WidgetClass"))
	UCommonActivatableWidget* PushWidgetToLayer(UPARAM(meta = (Categories = "UI.Layer")) FGameplayTag LayerTag,
		TSubclassOf<UCommonActivatableWidget> WidgetClass);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI")
	UCommonActivatableWidgetContainerBase* GetLayer(UPARAM(meta = (Categories = "UI.Layer")) FGameplayTag LayerTag) const;

	/** True if any menu is open on the GameMenu, Menu or Modal layers. */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI")
	bool IsAnyMenuOpen() const;

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> GameLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> GameMenuLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> MenuLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> ModalLayer;

private:
	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UCommonActivatableWidgetContainerBase>> Layers;
};
