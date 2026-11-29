// CrosshairWidget.h
// Base class for the HUD crosshair (W_Crosshair). There is ONE crosshair widget; the HUD keeps it on screen and calls
// Set Crosshair with the equipped weapon's Ranged Slot → Crosshair Texture / Crosshair Size whenever the weapon changes.
// The character calls Notify Ranged Fired when the ranged slot fires (optional firing look + timer back to idle).
// The Widget Blueprint child must contain an Image named exactly "CrosshairImage" (BindWidget).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CrosshairWidget.generated.h"

class UImage;
class UTexture2D;

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UCrosshairWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Shows this texture at this size (pixels before DPI scaling). Size 0 = keep the image's current size.
	 * Texture None = hide the crosshair.
	 */
	UFUNCTION(BlueprintCallable, Category = "Crosshair")
	void SetCrosshair(UTexture2D* Texture, FVector2D Size);

	/**
	 * Call when the ranged slot fires. Runs On Fired now, then On Return To Idle after Firing Display Time.
	 * Firing again restarts the countdown.
	 */
	UFUNCTION(BlueprintCallable, Category = "Crosshair")
	void NotifyRangedFired();

protected:
	/** The crosshair image. The Widget Blueprint needs an Image with exactly this name. */
	UPROPERTY(BlueprintReadOnly, Category = "Crosshair", meta = (BindWidget))
	TObjectPtr<UImage> CrosshairImage;

	/** How long the firing look stays up after the last shot. 0 = never return to idle automatically. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crosshair", meta = (ClampMin = "0.0", Units = "s"))
	float FiringDisplayTime = 3.5f;

	/** Blueprint: firing look (scale up, tint, play an animation...). Optional. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Crosshair", meta = (DisplayName = "On Fired"))
	void BP_OnFired();

	/** Blueprint: back to the idle look. Optional. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Crosshair", meta = (DisplayName = "On Return To Idle"))
	void BP_OnReturnToIdle();

	/** Clears the timer so it can't fire on a removed widget. */
	virtual void NativeDestruct() override;

private:
	void HandleFiringTimeout();

	FTimerHandle FiringTimerHandle;
};
