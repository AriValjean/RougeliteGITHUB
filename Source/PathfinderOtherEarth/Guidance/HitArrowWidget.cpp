// HitArrowWidget.cpp

#include "Guidance/HitArrowWidget.h"

#include "Camera/PlayerCameraManager.h"
#include "Combat/HealthComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Guidance/GuidanceSettings.h"
#include "Rendering/DrawElements.h"

void UPathfinderHitArrowWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Numbers = UPathfinderGuidanceSettings::GetNumbers();
	Picture = UPathfinderGuidanceSettings::Get()->HitArrow.LoadSynchronous();
	if (APlayerController* Player = GetOwningPlayer())
	{
		Player->OnPossessedPawnChanged.AddUniqueDynamic(this, &UPathfinderHitArrowWidget::HandlePawnChanged);
		ListenToPawn(Player->GetPawn());
	}
}

void UPathfinderHitArrowWidget::NativeDestruct()
{
	ListenToPawn(nullptr);
	if (APlayerController* Player = GetOwningPlayer())
	{
		Player->OnPossessedPawnChanged.RemoveDynamic(this, &UPathfinderHitArrowWidget::HandlePawnChanged);
	}
	Super::NativeDestruct();
}

void UPathfinderHitArrowWidget::ListenToPawn(const APawn* Pawn)
{
	if (UHealthComponent* Old = ListenedHealth.Get())
	{
		Old->OnDamaged.RemoveDynamic(this, &UPathfinderHitArrowWidget::HandleDamaged);
	}
	ListenedHealth = UHealthComponent::FindHealthComponent(Pawn);
	if (UHealthComponent* Health = ListenedHealth.Get())
	{
		Health->OnDamaged.AddUniqueDynamic(this, &UPathfinderHitArrowWidget::HandleDamaged);
	}
}

void UPathfinderHitArrowWidget::HandlePawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	ListenToPawn(NewPawn);
}

void UPathfinderHitArrowWidget::HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage)
{
	const AActor* Attacker = DamageInfo.Instigator;
	if (!IsValid(Attacker) || Attacker == GetOwningPlayerPawn() || IsOnScreen(Attacker->GetActorLocation()))
	{
		return;
	}
	AttackOrigin = Attacker->GetActorLocation();
	TimeLeft = Numbers.HitArrowTime;
	UpdateAngle();
}

bool UPathfinderHitArrowWidget::IsOnScreen(const FVector& Location) const
{
	const APlayerController* Player = GetOwningPlayer();
	FVector2D Point;
	int32 Width = 0, Height = 0;
	if (!Player || !Player->ProjectWorldLocationToScreen(Location, Point)) // false when it is behind the camera
	{
		return false;
	}
	Player->GetViewportSize(Width, Height);
	return Point.X >= 0.0 && Point.Y >= 0.0 && Point.X <= Width && Point.Y <= Height;
}

void UPathfinderHitArrowWidget::UpdateAngle()
{
	const APlayerController* Player = GetOwningPlayer();
	const APawn* Pawn = GetOwningPlayerPawn();
	if (Player && Player->PlayerCameraManager && Pawn)
	{
		Angle = FMath::FindDeltaAngleDegrees(Player->PlayerCameraManager->GetCameraRotation().Yaw, (AttackOrigin - Pawn->GetActorLocation()).Rotation().Yaw);
	}
}

void UPathfinderHitArrowWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (TimeLeft <= 0.f)
	{
		return;
	}
	TimeLeft -= InDeltaTime;
	if (IsOnScreen(AttackOrigin))
	{
		TimeLeft = FMath::Min(TimeLeft, Numbers.HitArrowFadeTime);
	}
	UpdateAngle();
	Invalidate(EInvalidateWidgetReason::Paint);
}

int32 UPathfinderHitArrowWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	if (TimeLeft <= 0.f || !Picture)
	{
		return LayerId;
	}

	const FVector2f Center = FVector2f(FGuidanceMath::EdgePoint(Angle, FVector2D(AllottedGeometry.GetLocalSize()), Numbers.HitArrowMargin));
	const float Alpha = FMath::Clamp(TimeLeft / FMath::Max(0.01f, Numbers.HitArrowFadeTime), 0.f, 1.f) * InWidgetStyle.GetColorAndOpacityTint().A;

	FSlateBrush Brush;
	Brush.SetResourceObject(Picture);
	Brush.ImageSize = FVector2D(Numbers.HitArrowSize);
	const FPaintGeometry Place = AllottedGeometry.ToPaintGeometry(FVector2f(Numbers.HitArrowSize),
		FSlateLayoutTransform(Center - FVector2f(Numbers.HitArrowSize * 0.5f)),
		FSlateRenderTransform(FQuat2f(FMath::DegreesToRadians(Angle))), FVector2f(0.5f, 0.5f));
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1, Place, &Brush, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Alpha));
	return LayerId + 1;
}
