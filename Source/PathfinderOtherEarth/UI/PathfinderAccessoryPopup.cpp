#include "UI/PathfinderAccessoryPopup.h"

#include "Accessory/AccessoryManagerComponent.h"
#include "Accessory/AccessoryTypes.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogAccessoryPopup, Log, All);

namespace
{
	/** The popup on screen, so a newer one can replace it. */
	TWeakObjectPtr<UPathfinderAccessoryPopup> CurrentPopup;
}

void UPathfinderAccessoryPopup::SetUp(FName AccesoryID)
{
	const APawn* Pawn = GetOwningPlayerPawn();
	if (!Pawn)
	{
		Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	}
	const UAccessoryManagerComponent* Accessories = Pawn ? Pawn->FindComponentByClass<UAccessoryManagerComponent>() : nullptr;
	FAccessoryData Data;
	if (!Accessories || !Accessories->GetAccessoryData(AccesoryID, Data))
	{
		UE_LOG(LogAccessoryPopup, Warning, TEXT("No popup for '%s': no such accessory, or no player."), *AccesoryID.ToString());
		RemoveFromParent();
		return;
	}
	SetItemDetails(Data.DisplayName, Data.Rarity, Data.Description, TArray<FPathfinderStatLine>(), Data.Icon);
}

void UPathfinderAccessoryPopup::NativeConstruct()
{
	Super::NativeConstruct();

	UPathfinderAccessoryPopup* Previous = CurrentPopup.Get();
	CurrentPopup = this;
	if (Previous && Previous != this)
	{
		Previous->RemoveFromParent();
	}

	SetRenderOpacity(1.f);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(Timer, this, &UPathfinderAccessoryPopup::StartFade, HoldTime, false);
	}
}

void UPathfinderAccessoryPopup::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPathfinderAccessoryPopup::StartFade()
{
	FadeLeft = FadeTime;
	StepFade();
}

void UPathfinderAccessoryPopup::StepFade()
{
	UWorld* World = GetWorld();
	FadeLeft -= World ? World->GetDeltaSeconds() : FadeTime;
	if (!World || FadeLeft <= 0.f)
	{
		RemoveFromParent();
		return;
	}
	SetRenderOpacity(FMath::Clamp(FadeLeft / FadeTime, 0.f, 1.f));
	Timer = World->GetTimerManager().SetTimerForNextTick(this, &UPathfinderAccessoryPopup::StepFade);
}
