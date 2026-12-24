// CompassWidget.cpp

#include "Guidance/CompassWidget.h"

#include "Camera/PlayerCameraManager.h"
#include "Enemies/EncounterSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Guidance/ExitSymbol.h"
#include "Guidance/GuidanceSettings.h"
#include "Loot/PathfinderChest.h"
#include "Loot/RoomRewardsComponent.h"
#include "Rendering/DrawElements.h"
#include "RoomFlow/RoomDirector.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "UI/PathfinderCodeLook.h"

void UPathfinderCompassWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Numbers = UPathfinderGuidanceSettings::GetNumbers();
	ChestIcon = UPathfinderGuidanceSettings::Get()->ChestIcon.LoadSynchronous();
}

const ARoomDirector* UPathfinderCompassWidget::FindDirector()
{
	if (!Director.IsValid())
	{
		for (TActorIterator<ARoomDirector> It(GetWorld()); It; ++It)
		{
			Director = *It;
			break;
		}
	}
	return Director.Get();
}

bool UPathfinderCompassWidget::ShouldShow() const
{
	const UGameInstance* GI = GetGameInstance();
	const URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr;
	const UEncounterSubsystem* Encounter = UEncounterSubsystem::Get(this);
	return RoomFlow && RoomFlow->IsRunActive() && !(Encounter && Encounter->GetScreenBarEnemy());
}

void UPathfinderCompassWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	bShown = ShouldShow();
	Markers.Reset();

	const APlayerController* Player = GetOwningPlayer();
	if (bShown && Player && Player->PlayerCameraManager && Player->GetPawn())
	{
		ViewLocation = Player->PlayerCameraManager->GetCameraLocation();
		ViewYaw = Player->PlayerCameraManager->GetCameraRotation().Yaw;
		PlayerLocation = Player->GetPawn()->GetActorLocation();
		GatherMarkers();
	}
	Invalidate(EInvalidateWidgetReason::Paint);
}

void UPathfinderCompassWidget::GatherMarkers()
{
	if (const ARoomDirector* Room = FindDirector())
	{
		const bool bFight = Room->IsFightActive();
		if (bFight)
		{
			for (const AActor* Enemy : Room->GetAliveEnemies())
			{
				AddMarker(ECompassMarkerKind::Enemy, nullptr, Enemy->GetActorLocation());
			}
		}
		for (const APathfinderChest* Chest : Room->GetRoomRewards()->GetChests())
		{
			if (IsValid(Chest) && Chest->GetState() != EChestState::Opened)
			{
				AddMarker(ECompassMarkerKind::Chest, ChestIcon, Chest->GetActorLocation(), bFight ? Numbers.ChestFightOpacity : 1.f);
			}
		}
	}
	for (TActorIterator<AExitSymbol> It(GetWorld()); It; ++It)
	{
		if (It->IsOpenExit())
		{
			AddMarker(ECompassMarkerKind::Exit, It->GetIcon(), It->GetGuideLocation(PlayerLocation));
		}
	}

	// Exits on top of chests on top of enemies, and near on top of far.
	Markers.StableSort([](const FCompassMarker& A, const FCompassMarker& B)
	{
		return A.Kind != B.Kind ? A.Kind < B.Kind : A.Distance > B.Distance;
	});
}

void UPathfinderCompassWidget::AddMarker(ECompassMarkerKind Kind, const UTexture2D* Icon, const FVector& Target, float Opacity)
{
	FCompassMarker& Marker = Markers.AddDefaulted_GetRef();
	Marker.Kind = Kind;
	Marker.Icon = Icon;
	// Seen from the camera, so the middle of the bar is the middle of the screen.
	Marker.Position = FGuidanceMath::CompassPosition(ViewYaw, (Target - ViewLocation).Rotation().Yaw, Numbers.CompassHalfAngle);
	Marker.Distance = FVector::Dist2D(PlayerLocation, Target);
	Marker.Scale = FGuidanceMath::DistanceScale(Marker.Distance, Numbers);
	Marker.Opacity = Opacity;
}

int32 UPathfinderCompassWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	if (!bShown && !IsDesignTime())
	{
		return LayerId;
	}

	const FVector2f Size = FVector2f(AllottedGeometry.GetLocalSize());
	const FVector2f Middle = Size * 0.5f;
	const float WidgetAlpha = InWidgetStyle.GetColorAndOpacityTint().A;
	const FLinearColor Dark(0.f, 0.f, 0.f, 0.45f * WidgetAlpha);

	// White on top of a slightly thicker dark line, so it reads against both sky and forest.
	auto DrawLine = [&](const FVector2f& From, const FVector2f& To, float Thickness, float Alpha)
	{
		const TArray<FVector2f> Points = { From, To };
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None,
			Dark.CopyWithNewOpacity(Dark.A * Alpha), true, Thickness + 2.f);
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None,
			FLinearColor(1.f, 1.f, 1.f, 0.85f * Alpha * WidgetAlpha), true, Thickness);
	};
	DrawLine(FVector2f(0.f, Middle.Y), FVector2f(Size.X, Middle.Y), 2.f, 1.f);

	// The tick marks belong to the world, so they slide along as the camera turns.
	const float Spacing = FMath::Max(5.f, Numbers.CompassTickSpacing);
	const float HalfAngle = FMath::Max(1.f, Numbers.CompassHalfAngle);
	for (float Yaw = FMath::CeilToFloat((ViewYaw - HalfAngle) / Spacing) * Spacing; Yaw <= ViewYaw + HalfAngle; Yaw += Spacing)
	{
		const float Position = (Yaw - ViewYaw) / HalfAngle;
		const float X = Middle.X + Position * Middle.X;
		DrawLine(FVector2f(X, Middle.Y - 5.f), FVector2f(X, Middle.Y + 5.f), 1.f, 0.7f * (1.f - 0.7f * FMath::Abs(Position)));
	}
	DrawLine(FVector2f(Middle.X, Middle.Y - 9.f), FVector2f(Middle.X, Middle.Y + 9.f), 2.f, 1.f);

	const UPathfinderGuidanceSettings* Look = UPathfinderGuidanceSettings::Get();
	for (int32 Index = 0; Index < Markers.Num(); ++Index)
	{
		const FCompassMarker& Marker = Markers[Index];
		const int32 Layer = LayerId + 3 + Index * 2;
		const float X = Middle.X + Marker.Position * Middle.X;
		const float Alpha = Marker.Opacity * WidgetAlpha;

		auto DrawBox = [&](const FSlateBrush& Brush, int32 BoxLayer, float BoxSize, const FVector2f& Offset, const FLinearColor& Tint)
		{
			const FVector2f Corner = FVector2f(X, Middle.Y) + Offset - FVector2f(BoxSize * 0.5f);
			FSlateDrawElement::MakeBox(OutDrawElements, BoxLayer, AllottedGeometry.ToPaintGeometry(FVector2f(BoxSize), FSlateLayoutTransform(Corner)),
				&Brush, ESlateDrawEffect::None, Tint);
		};

		if (Marker.Kind == ECompassMarkerKind::Enemy)
		{
			const float Dot = Numbers.EnemyDotSize * Marker.Scale;
			DrawBox(PathfinderCodeLook::Box(FLinearColor::White, 0.5f * Dot + 2.f), Layer, Dot + 4.f, FVector2f::ZeroVector, FLinearColor(0.f, 0.f, 0.f, 0.7f * Alpha));
			DrawBox(PathfinderCodeLook::Box(FLinearColor::White, 0.5f * Dot), Layer + 1, Dot, FVector2f::ZeroVector, Look->EnemyColor.CopyWithNewOpacity(Alpha));
		}
		else if (Marker.Icon)
		{
			const bool bExit = Marker.Kind == ECompassMarkerKind::Exit;
			const float IconSize = (bExit ? Numbers.ExitIconSize : Numbers.ChestIconSize) * Marker.Scale;
			FSlateBrush Brush;
			Brush.SetResourceObject(const_cast<UTexture2D*>(Marker.Icon));
			Brush.ImageSize = FVector2D(IconSize);
			DrawBox(Brush, Layer, IconSize, FVector2f(1.5f, 1.5f), FLinearColor(0.f, 0.f, 0.f, 0.7f * Alpha));
			DrawBox(Brush, Layer + 1, IconSize, FVector2f::ZeroVector, (bExit ? Look->ExitColor : Look->ChestColor).CopyWithNewOpacity(Alpha));
		}
	}
	return LayerId + 3 + Markers.Num() * 2;
}
