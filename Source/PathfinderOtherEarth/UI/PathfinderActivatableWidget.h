// Base class for every menu screen. Set Input Config and Pause Game While Active in Class Defaults
// instead of calling Set Input Mode / Set Game Paused by hand.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "UI/PathfinderUITypes.h"
#include "PathfinderActivatableWidget.generated.h"

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderActivatableWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual void NativeDestruct() override;

	/** Input mode applied while this widget is the active one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	EPathfinderWidgetInputMode InputConfig = EPathfinderWidgetInputMode::Default;

	/** Mouse capture used when Input Config is Game or Game and Menu. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	EMouseCaptureMode GameMouseCaptureMode = EMouseCaptureMode::CapturePermanently;

	/** Pauses the world while this widget is active (pause menu, options in a run, run summary). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pause")
	bool bPauseGameWhileActive = false;

private:
	void ReleasePause();

	bool bHoldingPause = false;
};
