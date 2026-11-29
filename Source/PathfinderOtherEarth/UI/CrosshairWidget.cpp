// CrosshairWidget.cpp

#include "CrosshairWidget.h"

#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UCrosshairWidget::SetCrosshair(UTexture2D* Texture, FVector2D Size)
{
	if (!CrosshairImage)
	{
		return;
	}

	if (!Texture)
	{
		CrosshairImage->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	CrosshairImage->SetBrushFromTexture(Texture, false);

	if (Size.X > 0.f && Size.Y > 0.f)
	{
		CrosshairImage->SetDesiredSizeOverride(Size);
	}

	CrosshairImage->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCrosshairWidget::NotifyRangedFired()
{
	BP_OnFired();

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(FiringTimerHandle);

		if (FiringDisplayTime > 0.f)
		{
			TimerManager.SetTimer(FiringTimerHandle, this, &UCrosshairWidget::HandleFiringTimeout, FiringDisplayTime, false);
		}
	}
}

void UCrosshairWidget::HandleFiringTimeout()
{
	BP_OnReturnToIdle();
}

void UCrosshairWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FiringTimerHandle);
	}

	Super::NativeDestruct();
}
