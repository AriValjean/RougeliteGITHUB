// PathfinderPanelFrame.h
// Base class for W_PanelFrame: the shared frame every menu sits in (border, header, close button, content slot).
// The frame never closes anything itself: the screen that owns it binds On Close Requested and calls
// Deactivate Widget, so the close button and Back/Escape take the same path.
//
// Widgets in the Blueprint (names must match):
//   TitleText   (Common Text)                     : required, shows Title
//   CloseButton (any child of Common Button Base) : optional
// Add Named Slots called Body (and optionally Footer) in the Blueprint; screens fill those per instance.
//
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderPanelFrame.h

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PathfinderPanelFrame.generated.h"

class UCommonTextBlock;
class UCommonButtonBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPanelCloseRequested);

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderPanelFrame : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Panel")
	void SetTitle(const FText& InTitle);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|Panel")
	FText GetTitle() const { return Title; }

	/** The close button was clicked. The owning screen decides what closing means (usually Deactivate Widget). */
	UPROPERTY(BlueprintAssignable, Category = "Pathfinder|Panel")
	FOnPanelCloseRequested OnCloseRequested;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeOnInitialized() override;

	/** Header text; set per instance in the Details panel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	FText Title = NSLOCTEXT("Pathfinder", "PanelFrameDefaultTitle", "Title");

	/** Hides the close button (e.g. a screen that must be confirmed, not dismissed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	bool bShowCloseButton = true;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> TitleText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> CloseButton;

private:
	void HandleCloseClicked();
	void Refresh();
};
