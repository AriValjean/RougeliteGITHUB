#include "UI/PathfinderMessageLog.h"

#include "Accessory/AccessoryManagerComponent.h"
#include "Accessory/AccessoryTypes.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/InventoryManagerComponent.h"
#include "Meta/MetaTypes.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "Story/LoreSubsystem.h"
#include "UI/PathfinderLogLine.h"
#include "UI/PathfinderUIStyleLibrary.h"

DEFINE_LOG_CATEGORY_STATIC(LogPathfinderMessageLog, Log, All);

#define LOCTEXT_NAMESPACE "PathfinderMessageLog"

UPathfinderMessageLog::UPathfinderMessageLog(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ObtainedText = LOCTEXT("Obtained", "You obtained");
	LoreNameColor = FLinearColor(FColor::FromHex(TEXT("0AFFEB")));     // UI style guide: Neon Ice
	CurrencyNameColor = FLinearColor(FColor::FromHex(TEXT("F7E9DE"))); // UI style guide: Linen
}

void UPathfinderMessageLog::NativeConstruct()
{
	Super::NativeConstruct();

	if (!LineClass)
	{
		UE_LOG(LogPathfinderMessageLog, Warning, TEXT("%s: Line Class is empty, so nothing will be shown. Set it to W_LogLine in Class Defaults."), *GetName());
	}

	if (APlayerController* Player = GetOwningPlayer())
	{
		Player->OnPossessedPawnChanged.AddUniqueDynamic(this, &UPathfinderMessageLog::NativeHandlePawnChanged);
		ListenToPawn(Player->GetPawn());
	}
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (ULoreSubsystem* Lore = GI->GetSubsystem<ULoreSubsystem>())
		{
			Lore->OnLoreItemFound.AddUniqueDynamic(this, &UPathfinderMessageLog::NativeHandleLore);
		}
		if (UPathfinderMetaSubsystem* Meta = GI->GetSubsystem<UPathfinderMetaSubsystem>())
		{
			Meta->OnCurrencyEarned.AddUniqueDynamic(this, &UPathfinderMessageLog::NativeHandleCurrency);
		}
	}
}

void UPathfinderMessageLog::NativeDestruct()
{
	ListenToPawn(nullptr);
	if (APlayerController* Player = GetOwningPlayer())
	{
		Player->OnPossessedPawnChanged.RemoveDynamic(this, &UPathfinderMessageLog::NativeHandlePawnChanged);
	}
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (ULoreSubsystem* Lore = GI->GetSubsystem<ULoreSubsystem>())
		{
			Lore->OnLoreItemFound.RemoveDynamic(this, &UPathfinderMessageLog::NativeHandleLore);
		}
		if (UPathfinderMetaSubsystem* Meta = GI->GetSubsystem<UPathfinderMetaSubsystem>())
		{
			Meta->OnCurrencyEarned.RemoveDynamic(this, &UPathfinderMessageLog::NativeHandleCurrency);
		}
	}
	Super::NativeDestruct();
}

void UPathfinderMessageLog::ListenToPawn(const APawn* Pawn)
{
	if (UInventoryManagerComponent* Old = ListenedInventory.Get())
	{
		Old->OnItemAdded.RemoveDynamic(this, &UPathfinderMessageLog::NativeHandleMaterial);
	}
	if (UAccessoryManagerComponent* Old = ListenedAccessories.Get())
	{
		Old->OnAccessoryObtained.RemoveDynamic(this, &UPathfinderMessageLog::NativeHandleAccessory);
	}

	ListenedInventory = Pawn ? Pawn->FindComponentByClass<UInventoryManagerComponent>() : nullptr;
	ListenedAccessories = Pawn ? Pawn->FindComponentByClass<UAccessoryManagerComponent>() : nullptr;

	if (UInventoryManagerComponent* Inventory = ListenedInventory.Get())
	{
		Inventory->OnItemAdded.AddUniqueDynamic(this, &UPathfinderMessageLog::NativeHandleMaterial);
	}
	if (UAccessoryManagerComponent* Accessories = ListenedAccessories.Get())
	{
		Accessories->OnAccessoryObtained.AddUniqueDynamic(this, &UPathfinderMessageLog::NativeHandleAccessory);
	}
}

// ---------------------------------------------------------------- What was obtained

void UPathfinderMessageLog::NativeHandlePawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	ListenToPawn(NewPawn);
}

void UPathfinderMessageLog::NativeHandleAccessory(FName AccessoryID)
{
	FAccessoryData Data;
	const UAccessoryManagerComponent* Accessories = ListenedAccessories.Get();
	if (Accessories && Accessories->GetAccessoryData(AccessoryID, Data))
	{
		AddObtainedLine(AccessoryID, Data.DisplayName, UPathfinderUIStyleLibrary::GetRarityTextColor(Data.Rarity));
	}
}

void UPathfinderMessageLog::NativeHandleMaterial(TSubclassOf<UItemDefinition> ItemDefinition, int32 Count)
{
	if (const UItemDefinition* Item = ItemDefinition ? ItemDefinition.GetDefaultObject() : nullptr)
	{
		AddObtainedLine(ItemDefinition->GetFName(), Item->ItemName, UPathfinderUIStyleLibrary::GetRarityTextColor(Item->Rarity), Count);
	}
}

void UPathfinderMessageLog::NativeHandleLore(FName LoreId)
{
	const UGameInstance* GI = GetGameInstance();
	const ULoreSubsystem* Lore = GI ? GI->GetSubsystem<ULoreSubsystem>() : nullptr;
	FLoreItemRow Row;
	if (Lore && Lore->GetLoreItemData(LoreId, Row))
	{
		AddObtainedLine(LoreId, Row.DisplayName, LoreNameColor);
	}
}

void UPathfinderMessageLog::NativeHandleCurrency(FName CurrencyId, int32 Amount)
{
	const UGameInstance* GI = GetGameInstance();
	const UPathfinderMetaSubsystem* Meta = GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
	FCurrencyRow Row;
	// Run currencies (gold) have a counter on the HUD, so they get no line.
	if (Meta && Meta->GetCurrencyData(CurrencyId, Row) && !Row.bResetsOnRunEnd)
	{
		AddObtainedLine(CurrencyId, Row.DisplayName, CurrencyNameColor, Amount);
	}
}

// ---------------------------------------------------------------- Lines

void UPathfinderMessageLog::AddObtainedLine(FName Key, const FText& ItemName, FLinearColor NameColor, int32 Count)
{
	if (!LogBox || !LineClass || Count <= 0)
	{
		return;
	}

	// The same item again (enemies often drop several): raise the count on its line.
	for (UWidget* Child : LogBox->GetAllChildren())
	{
		UPathfinderLogLine* Line = Cast<UPathfinderLogLine>(Child);
		if (Line && Line->GetKey() == Key)
		{
			Line->AddCount(Count);
			return;
		}
	}

	while (LogBox->GetChildrenCount() >= FMath::Max(1, MaxLines))
	{
		LogBox->RemoveChildAt(0);
	}

	if (UPathfinderLogLine* Line = CreateWidget<UPathfinderLogLine>(this, LineClass))
	{
		Line->SetLine(Key, ObtainedText, ItemName, NameColor, Count);
		LogBox->AddChildToVerticalBox(Line)->SetPadding(FMargin(0.f, LineSpacing, 0.f, 0.f));
	}
}

#undef LOCTEXT_NAMESPACE
