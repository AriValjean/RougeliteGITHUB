#include "UI/PathfinderViewModelSubsystem.h"

#include "Combat/HealthComponent.h"
#include "Combat/ProgressionComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "MVVMGameSubsystem.h"
#include "Types/MVVMViewModelCollection.h"
#include "UI/ViewModels/CurrencyViewModel.h"
#include "UI/ViewModels/PlayerVitalsViewModel.h"

const FName UPathfinderViewModelSubsystem::PlayerVitalsContextName = TEXT("PlayerVitals");
const FName UPathfinderViewModelSubsystem::CurrencyContextName = TEXT("Currency");

void UPathfinderViewModelSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	PlayerVitals = NewObject<UPlayerVitalsViewModel>(this);
	Currency = NewObject<UCurrencyViewModel>(this);

	RegisterInGlobalCollection();
	BindMetaCurrencies();
}

void UPathfinderViewModelSubsystem::Deinitialize()
{
	UnbindPawn();

	if (const UGameInstance* GameInstance = GetLocalPlayer() ? GetLocalPlayer()->GetGameInstance() : nullptr)
	{
		if (UPathfinderMetaSubsystem* Meta = GameInstance->GetSubsystem<UPathfinderMetaSubsystem>())
		{
			Meta->OnCurrencyChanged.RemoveDynamic(this, &ThisClass::HandleCurrencyChanged);
		}

		if (UMVVMGameSubsystem* MVVM = GameInstance->GetSubsystem<UMVVMGameSubsystem>())
		{
			if (UMVVMViewModelCollectionObject* Collection = MVVM->GetViewModelCollection())
			{
				Collection->RemoveAllViewModelInstance(PlayerVitals);
				Collection->RemoveAllViewModelInstance(Currency);
			}
		}
	}

	Super::Deinitialize();
}

void UPathfinderViewModelSubsystem::RegisterInGlobalCollection()
{
	const UGameInstance* GameInstance = GetLocalPlayer() ? GetLocalPlayer()->GetGameInstance() : nullptr;
	UMVVMGameSubsystem* MVVM = GameInstance ? GameInstance->GetSubsystem<UMVVMGameSubsystem>() : nullptr;
	UMVVMViewModelCollectionObject* Collection = MVVM ? MVVM->GetViewModelCollection() : nullptr;
	if (!Collection)
	{
		UE_LOG(LogTemp, Error, TEXT("Pathfinder UI: Global Viewmodel Collection not found. Is the UMG Viewmodel plugin enabled?"));
		return;
	}

	FMVVMViewModelContext VitalsContext;
	VitalsContext.ContextClass = UPlayerVitalsViewModel::StaticClass();
	VitalsContext.ContextName = PlayerVitalsContextName;
	Collection->AddViewModelInstance(VitalsContext, PlayerVitals);

	FMVVMViewModelContext CurrencyContext;
	CurrencyContext.ContextClass = UCurrencyViewModel::StaticClass();
	CurrencyContext.ContextName = CurrencyContextName;
	Collection->AddViewModelInstance(CurrencyContext, Currency);
}

void UPathfinderViewModelSubsystem::BindMetaCurrencies()
{
	const UGameInstance* GameInstance = GetLocalPlayer() ? GetLocalPlayer()->GetGameInstance() : nullptr;
	UPathfinderMetaSubsystem* Meta = GameInstance ? GameInstance->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
	if (!Meta)
	{
		return;
	}

	Meta->OnCurrencyChanged.AddUniqueDynamic(this, &ThisClass::HandleCurrencyChanged);
	Currency->SetGold(Meta->GetCurrency(GoldCurrencyId));
	Currency->SetMemoria(Meta->GetCurrency(MemoriaCurrencyId));
}

void UPathfinderViewModelSubsystem::BindPlayerPawn(APawn* Pawn)
{
	UnbindPawn();
	if (!Pawn)
	{
		return;
	}

	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(Pawn))
	{
		BoundHealth = Health;
		Health->OnHealthChanged.AddUniqueDynamic(this, &ThisClass::HandleHealthChanged);
		Health->OnBarrierChanged.AddUniqueDynamic(this, &ThisClass::HandleBarrierChanged);
		PlayerVitals->SetHealth(Health->GetCurrentHealth(), Health->GetMaxHealth());
		PlayerVitals->SetBarrier(Health->GetBarrier());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Pathfinder UI: %s has no Health Component; HUD health won't update."), *Pawn->GetName());
	}

	if (UProgressionComponent* Progression = Pawn->FindComponentByClass<UProgressionComponent>())
	{
		BoundProgression = Progression;
		Progression->OnXPChanged.AddUniqueDynamic(this, &ThisClass::HandleXPChanged);
		PlayerVitals->SetProgress(Progression->GetLevel(), Progression->GetCurrentXP(), Progression->GetXPToNextLevel());
	}

	// Gold can change between levels without an event reaching a destroyed HUD; refresh on every bind.
	BindMetaCurrencies();
}

void UPathfinderViewModelSubsystem::BindHUDToPawn(APawn* Pawn)
{
	UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
	ULocalPlayer* LocalPlayer = World ? World->GetFirstLocalPlayerFromController() : nullptr;
	if (UPathfinderViewModelSubsystem* Subsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UPathfinderViewModelSubsystem>() : nullptr)
	{
		Subsystem->BindPlayerPawn(Pawn);
	}
}

void UPathfinderViewModelSubsystem::UnbindPawn()
{
	if (UHealthComponent* Health = BoundHealth.Get())
	{
		Health->OnHealthChanged.RemoveDynamic(this, &ThisClass::HandleHealthChanged);
		Health->OnBarrierChanged.RemoveDynamic(this, &ThisClass::HandleBarrierChanged);
	}
	if (UProgressionComponent* Progression = BoundProgression.Get())
	{
		Progression->OnXPChanged.RemoveDynamic(this, &ThisClass::HandleXPChanged);
	}
	BoundHealth.Reset();
	BoundProgression.Reset();
}

void UPathfinderViewModelSubsystem::HandleHealthChanged(UHealthComponent* HealthComponent, float CurrentHealth, float MaxHealth)
{
	PlayerVitals->SetHealth(CurrentHealth, MaxHealth);
}

void UPathfinderViewModelSubsystem::HandleBarrierChanged(float CurrentBarrier, float MaxBarrier)
{
	PlayerVitals->SetBarrier(CurrentBarrier);
}

void UPathfinderViewModelSubsystem::HandleXPChanged(float CurrentXP, float XPToNextLevel, int32 Level)
{
	PlayerVitals->SetProgress(Level, CurrentXP, XPToNextLevel);
}

void UPathfinderViewModelSubsystem::HandleCurrencyChanged(FName CurrencyId, int32 NewAmount, int32 Delta)
{
	if (CurrencyId == GoldCurrencyId)
	{
		Currency->SetGold(NewAmount);
	}
	else if (CurrencyId == MemoriaCurrencyId)
	{
		Currency->SetMemoria(NewAmount);
	}
}
