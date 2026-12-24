// CompassWidget.h
// Thin bar at the top center of the HUD that shows which way to turn (parent of W_Compass, placed in W_MasterHUD).
//   chests    gold, from arrival until opened, dimmed during the fight
//   exits     their symbol, once the room is cleared
//   enemies   red dots, during the fight
// The middle is straight ahead. Whatever is behind the player waits at the nearer end.
// Secrets are never on it: that is what makes them secrets.
// Hidden outside runs, and while an elite or boss has the big health bar.
//
// Everything is drawn in code. Its size in the HUD is the size of the bar. Numbers: DT_GuidanceCPP. Pictures and colors:
// Project Settings → Game → Guidance.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Guidance/GuidanceTypes.h"
#include "CompassWidget.generated.h"

class ARoomDirector;
class UTexture2D;

enum class ECompassMarkerKind : uint8
{
	Enemy,
	Chest,
	Exit
};

/** One icon on the bar. */
struct FCompassMarker
{
	ECompassMarkerKind Kind = ECompassMarkerKind::Enemy;
	const UTexture2D* Icon = nullptr; // none = a dot
	float Position = 0.f;             // -1 left end, 1 right end
	float Scale = 1.f;
	float Opacity = 1.f;
	float Distance = 0.f;
};

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderCompassWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** False outside runs and during elite and boss fights. */
	UFUNCTION(BlueprintPure, Category = "Compass")
	bool IsCompassShown() const { return bShown; }

	/** What is on the bar right now, in drawing order. */
	const TArray<FCompassMarker>& GetMarkers() const { return Markers; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	bool ShouldShow() const;
	void GatherMarkers();
	void AddMarker(ECompassMarkerKind Kind, const UTexture2D* Icon, const FVector& Target, float Opacity = 1.f);

	/** The room the player is in. */
	const ARoomDirector* FindDirector();

	FGuidanceRow Numbers;
	TArray<FCompassMarker> Markers;
	bool bShown = false;
	float ViewYaw = 0.f;
	FVector ViewLocation = FVector::ZeroVector;
	FVector PlayerLocation = FVector::ZeroVector;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> ChestIcon;

	TWeakObjectPtr<const ARoomDirector> Director;
};
