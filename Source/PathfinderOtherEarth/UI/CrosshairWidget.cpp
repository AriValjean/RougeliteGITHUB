// CrosshairWidget.cpp

#include "CrosshairWidget.h"

#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Items/WeaponBase.h"
#include "TimerManager.h"

void UCrosshairWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (CrosshairImage && !bShowingBlocked)
	{
		NormalColor = CrosshairImage->GetColorAndOpacity();
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(BlockedTimerHandle, this, &UCrosshairWidget::UpdateBlocked, 0.05f, true);
	}
}

void UCrosshairWidget::SetCrosshair(UTexture2D* Texture, FVector2D Size)
{
	WeaponTexture = Texture;
	WeaponSize = Size;
	RefreshImage();
}

void UCrosshairWidget::RefreshImage()
{
	if (!CrosshairImage)
	{
		return;
	}

	if (!WeaponTexture)
	{
		CrosshairImage->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const bool bUseBlockedTexture = bShowingBlocked && BlockedTexture;
	CrosshairImage->SetBrushFromTexture(bUseBlockedTexture ? BlockedTexture : WeaponTexture, false);

	const FVector2D Size = bUseBlockedTexture ? BlockedSize : WeaponSize;
	if (Size.X > 0.f && Size.Y > 0.f)
	{
		CrosshairImage->SetDesiredSizeOverride(Size);
	}

	CrosshairImage->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCrosshairWidget::UpdateBlocked()
{
	// Only with the weapon out: no X while exploring or sprinting (the weapon is put away then).
	const AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(GetOwningPlayerPawn());
	const bool bBlocked = Weapon && Weapon->IsDrawn() && Weapon->IsRangedShotBlocked();
	BlockedChecks = bBlocked ? BlockedChecks + 1 : 0;

	const bool bShow = BlockedChecks >= 2;
	if (bShow == bShowingBlocked)
	{
		return;
	}
	bShowingBlocked = bShow;

	if (CrosshairImage)
	{
		if (bShow)
		{
			NormalColor = CrosshairImage->GetColorAndOpacity();
		}
		CrosshairImage->SetColorAndOpacity(bShow ? BlockedColor : NormalColor);
	}
	RefreshImage();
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
		World->GetTimerManager().ClearTimer(BlockedTimerHandle);
	}

	Super::NativeDestruct();
}
