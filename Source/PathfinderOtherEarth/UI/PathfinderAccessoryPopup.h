// PathfinderAccessoryPopup.h
// Base class for W_AccessoryAcquired: the card that shows what a new accessory does (icon, name, rarity, description).
// It stays for Hold Time, fades out and removes itself. A newer popup replaces the one on screen.
//
// Widgets in the Blueprint (see PathfinderItemTooltip.h): NameText (required), RarityText, DescriptionText, ItemIcon.
//
// To show one: Create Widget (W_AccessoryAcquired) → Add to Viewport → Set Up. Chests do this by themselves.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "UI/PathfinderItemTooltip.h"
#include "PathfinderAccessoryPopup.generated.h"

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderAccessoryPopup : public UPathfinderItemTooltip
{
	GENERATED_BODY()

public:
	/** Fills the card from the accessory table. The input keeps the spelling the chests already use. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Accessory Popup")
	void SetUp(FName AccesoryID);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Seconds the card stays fully visible. Long enough to read the description. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory Popup", meta = (ClampMin = "0.1"))
	float HoldTime = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory Popup", meta = (ClampMin = "0.01"))
	float FadeTime = 0.4f;

private:
	void StartFade();
	void StepFade();

	FTimerHandle Timer;
	float FadeLeft = 0.f;
};
