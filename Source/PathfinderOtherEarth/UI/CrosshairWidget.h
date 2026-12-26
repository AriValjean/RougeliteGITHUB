// CrosshairWidget.h
// Base class for the HUD crosshair (W_Crosshair). There is ONE crosshair widget; the HUD keeps it on screen and calls
// Set Crosshair with the equipped weapon's Ranged Slot → Crosshair Texture / Crosshair Size whenever the weapon changes.
// The character calls Notify Ranged Fired when the ranged slot fires (optional firing look + timer back to idle).
// While the equipped weapon is out and its shot would hit cover first (Is Ranged Shot Blocked), the crosshair turns into
// Blocked Texture in Blocked Color.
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

	/** Shown while a shot is blocked by cover (a small X). None = keep the weapon's crosshair and only change its color. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crosshair|Blocked")
	TObjectPtr<UTexture2D> BlockedTexture;

	/** Size of Blocked Texture (pixels before DPI scaling). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crosshair|Blocked")
	FVector2D BlockedSize = FVector2D(32.f, 32.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crosshair|Blocked")
	FLinearColor BlockedColor = FLinearColor(1.f, 0.05f, 0.05f, 1.f);

	/** Blueprint: firing look (scale up, tint, play an animation...). Optional. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Crosshair", meta = (DisplayName = "On Fired"))
	void BP_OnFired();

	/** Blueprint: back to the idle look. Optional. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Crosshair", meta = (DisplayName = "On Return To Idle"))
	void BP_OnReturnToIdle();

	virtual void NativeConstruct() override;

	/** Clears the timers so they can't fire on a removed widget. */
	virtual void NativeDestruct() override;

private:
	void HandleFiringTimeout();

	/** Runs 20 times a second: asks the weapon whether its shot is blocked. */
	void UpdateBlocked();

	/** Puts the weapon's crosshair or the blocked look on the image. */
	void RefreshImage();

	FTimerHandle FiringTimerHandle;
	FTimerHandle BlockedTimerHandle;

	/** The weapon's own crosshair, from Set Crosshair. */
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> WeaponTexture;

	FVector2D WeaponSize = FVector2D::ZeroVector;
	FLinearColor NormalColor = FLinearColor::White;

	bool bShowingBlocked = false;

	/** Checks in a row that said blocked. Two are needed, so running past a tree doesn't flicker. */
	int32 BlockedChecks = 0;
};
