// HitArrowWidget.h
// Red arrow at the edge of the screen after the player was hit by something off screen (parent of W_HitArrow, which fills the
// whole of W_MasterHUD). It points to where the last such attack came from.
//   - never more than one: a newer hit from off screen takes the arrow over
//   - it keeps pointing at that place while the camera turns, and fades once the place comes into view
//   - no arrow for hits from enemies the player can see, dodged hits, or damage without an attacker (costs, status effects)
// Up = ahead of the player, down = behind. Numbers: DT_GuidanceCPP. Picture: Project Settings → Game → Guidance.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Combat/PathfinderCombatTypes.h"
#include "Guidance/GuidanceTypes.h"
#include "HitArrowWidget.generated.h"

class APawn;
class UHealthComponent;
class UTexture2D;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderHitArrowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Hit Arrow")
	bool IsArrowShown() const { return TimeLeft > 0.f; }

	/** 0 = up (ahead), 90 = right, 180 or -180 = down (behind). */
	UFUNCTION(BlueprintPure, Category = "Hit Arrow")
	float GetArrowAngle() const { return Angle; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	/** Listens to this pawn's health, and stops listening to the previous pawn. Null = only stop. */
	void ListenToPawn(const APawn* Pawn);

	UFUNCTION()
	void HandlePawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage);

	bool IsOnScreen(const FVector& Location) const;
	void UpdateAngle();

	FGuidanceRow Numbers;
	FVector AttackOrigin = FVector::ZeroVector;
	float TimeLeft = 0.f;
	float Angle = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Picture;

	TWeakObjectPtr<UHealthComponent> ListenedHealth;
};
