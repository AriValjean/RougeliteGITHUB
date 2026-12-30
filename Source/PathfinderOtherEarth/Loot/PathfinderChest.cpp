// PathfinderChest.cpp

#include "Loot/PathfinderChest.h"

#include "Accessory/AccessoryManagerComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/PointLightComponent.h"
#include "Combat/HealthComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/OutlineSubsystem.h"
#include "Currency/CurrencyManagerComponent.h"
#include "Currency/CurrencyStatics.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Loot/ChestChoiceWidget.h"
#include "Loot/PathfinderLootStatics.h"
#include "Loot/RoomRewardSettings.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Sound/SoundBase.h"
#include "UI/PathfinderUIStyleLibrary.h"
#include "UI/PathfinderUISubsystem.h"
#include "UI/PathfinderUITypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogChest, Log, All);

#define LOCTEXT_NAMESPACE "PathfinderChest"

APathfinderChest::APathfinderChest()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // only ticks while the lid opens

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(Root);

	LidMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LidMesh"));
	LidMesh->SetupAttachment(Root);
	LidMesh->SetRelativeLocation(FVector(-35.1f, 0.f, 43.2f)); // hinge of the placeholder chest (SourceArt/Scripts/Props/chests.py)
	LidMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Range = CreateDefaultSubobject<USphereComponent>(TEXT("Range"));
	Range->SetupAttachment(Root);
	Range->InitSphereRadius(200.f);
	Range->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Range->SetCollisionResponseToAllChannels(ECR_Ignore);
	Range->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Range->SetCanEverAffectNavigation(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(40.f, 0.f, 90.f));
	Glow->SetLightColor(FLinearColor(1.f, 0.62f, 0.12f));
	Glow->SetIntensity(6000.f);
	Glow->SetAttenuationRadius(450.f);
	Glow->SetCastShadows(false);
	Glow->SetVisibility(false);
}

void APathfinderChest::BeginPlay()
{
	Super::BeginPlay();
	UOutlineSubsystem::MarkActor(this, EOutlineKind::Loot);

	const UPathfinderRoomRewardSettings* Settings = UPathfinderRoomRewardSettings::Get();
	KeptLoaded = { Settings->ChestTable.LoadSynchronous(), Settings->RarityTable.LoadSynchronous(), Settings->AccessoryPopupClass.LoadSynchronous(),
		Settings->ChoiceWidgetClass.LoadSynchronous(), Settings->ChestOpenSound.LoadSynchronous(), Settings->ChestRefusedSound.LoadSynchronous() };
	if (!BaseMesh->GetStaticMesh())
	{
		BaseMesh->SetStaticMesh(Settings->PlaceholderBase.LoadSynchronous());
		LidMesh->SetStaticMesh(Settings->PlaceholderLid.LoadSynchronous());
	}
	LidClosedRotation = LidMesh->GetRelativeRotation();

	const UDataTable* RarityTable = Settings->RarityTable.LoadSynchronous();
	bOffersLowHealthDeal = GetRow().HealthCost > 0.f && RarityTable && RarityTable->GetRowMap().Contains(GetLowHealthRow());

	if (!bStartsLocked)
	{
		Unlock();
	}
}

int32 APathfinderChest::GetStage() const
{
	const UGameInstance* GI = GetGameInstance();
	const URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr;
	return RoomFlow && RoomFlow->IsRunActive() ? FMath::Max(1, RoomFlow->GetOverallStageNumber()) : 1;
}

const FChestRow& APathfinderChest::GetRow() const
{
	static const FChestRow Free;
	const FChestRow* Row = UPathfinderRoomRewardSettings::Get()->FindChest(ChestType);
	return Row ? *Row : Free;
}

int32 APathfinderChest::GetAccessoriesShown(bool bLowHealthDeal) const
{
	return FMath::Clamp(bLowHealthDeal ? GetRow().LowHealthAccessoriesShown : GetRow().AccessoriesShown, 1, 3);
}

FName APathfinderChest::GetLowHealthRow() const
{
	return FName(*(UPathfinderRoomRewardSettings::GetChestRowName(ChestType).ToString() + TEXT("_LowHealth")));
}

int32 APathfinderChest::GetGoldCost() const
{
	const int32 Base = GetRow().GoldCost;
	return Base > 0 ? UCurrencyStatics::GetScaledCost(Base, GetStage()) : 0;
}

bool APathfinderChest::IsTooWeak(const AActor* Opener) const
{
	const float Part = GetRow().HealthCost;
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Opener);
	return Part > 0.f && Health && Health->GetCurrentHealth() - FMath::CeilToInt(Health->GetMaxHealth() * Part) < 1.f;
}

bool APathfinderChest::IsLowHealthDeal(const AActor* Opener) const
{
	return bOffersLowHealthDeal && IsTooWeak(Opener);
}

int32 APathfinderChest::GetHealthCost(const AActor* Opener) const
{
	const float Part = GetRow().HealthCost;
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Opener);
	if (Part <= 0.f || !Health)
	{
		return 0;
	}
	return IsLowHealthDeal(Opener) ? FMath::Max(0, FMath::CeilToInt(Health->GetCurrentHealth()) - 1) : FMath::CeilToInt(Health->GetMaxHealth() * Part);
}

void APathfinderChest::SetState(EChestState NewState)
{
	State = NewState;
	Glow->SetVisibility(State == EChestState::Ready || State == EChestState::Choosing);
	OnStateChanged.Broadcast(this, State);
}

void APathfinderChest::Unlock()
{
	if (State == EChestState::Locked)
	{
		SetState(EChestState::Ready);
		OnChestUnlocked();
	}
}

// ---------------------------------------------------------------- Interaction

FInteractionOption APathfinderChest::GetInteractionOption_Implementation(AActor* Interactor)
{
	FInteractionOption Option;
	Option.bIsAvailable = State == EChestState::Ready || State == EChestState::Choosing;
	if (State == EChestState::Choosing)
	{
		Option.Prompt = LOCTEXT("ChooseLater", "choose an accessory");
	}
	else if (State == EChestState::Ready)
	{
		const UCurrencyManagerComponent* Wallet = UCurrencyManagerComponent::FindCurrencyManager(Interactor);
		const int32 Shown = GetAccessoriesShown(IsLowHealthDeal(Interactor));
		const FText Verb = Shown > 1
			? FText::Format(LOCTEXT("OpenChoice", "open and choose 1 of {0}"), Shown) : LOCTEXT("Open", "open");
		if (IsLowHealthDeal(Interactor))
		{
			EItemRarity Lowest = EItemRarity::Common;
			UPathfinderLootStatics::RollRarityRow(GetLowHealthRow(), UPathfinderRoomRewardSettings::Get()->RarityTable.LoadSynchronous(), &Lowest);
			Option.Prompt = FText::Format(LOCTEXT("Deal", "{0} (leaves you at 1 health, {1} or better)"), Verb, UPathfinderUIStyleLibrary::GetRarityDisplayName(Lowest));
		}
		else
		{
			const FText Cost = DescribeCost(Interactor);
			Option.Prompt = Cost.IsEmpty() ? Verb : FText::Format(LOCTEXT("OpenCost", "{0} ({1})"), Verb, Cost);
		}
		if (Wallet && !Wallet->HasEnoughGold(GetGoldCost()))
		{
			Option.Prompt = FText::Format(LOCTEXT("TooExpensive", "{0} - you have {1}"), Option.Prompt, Wallet->GetGoldAmount());
		}
		else if (IsTooWeak(Interactor) && !bOffersLowHealthDeal)
		{
			Option.Prompt = FText::Format(LOCTEXT("TooWeak", "{0} - not enough health"), Option.Prompt);
		}
	}
	return Option;
}

FText APathfinderChest::DescribeCost(const AActor* Opener) const
{
	const int32 Gold = GetGoldCost();
	const int32 Health = GetHealthCost(Opener);
	const FText GoldText = FText::Format(LOCTEXT("Gold", "{0} gold"), Gold);
	const FText HealthText = FText::Format(LOCTEXT("Health", "costs {0} health"), Health);
	if (Gold > 0 && Health > 0)
	{
		return FText::Format(LOCTEXT("Both", "{0}, {1}"), GoldText, HealthText);
	}
	return Gold > 0 ? GoldText : Health > 0 ? HealthText : FText::GetEmpty();
}

FVector APathfinderChest::GetInteractionLocation_Implementation()
{
	return GetActorLocation() + FVector(0.f, 0.f, 100.f);
}

void APathfinderChest::Interact_Implementation(AActor* Interactor)
{
	if (State == EChestState::Choosing)
	{
		OpenChoiceScreen(Interactor);
		return;
	}
	if (State != EChestState::Ready)
	{
		return;
	}

	UCurrencyManagerComponent* Wallet = UCurrencyManagerComponent::FindCurrencyManager(Interactor);
	UAccessoryManagerComponent* Accessories = Interactor ? Interactor->FindComponentByClass<UAccessoryManagerComponent>() : nullptr;
	if (!Wallet || !Accessories)
	{
		UE_LOG(LogChest, Warning, TEXT("%s: %s has no gold or accessory component."), *GetName(), *GetNameSafe(Interactor));
		return;
	}

	const int32 Gold = GetGoldCost();
	const bool bDeal = IsLowHealthDeal(Interactor);
	if (!Wallet->HasEnoughGold(Gold) || (IsTooWeak(Interactor) && !bDeal))
	{
		Refuse();
		return;
	}

	// Rolled before paying, so the player never pays for an empty chest.
	const TArray<FName> Contents = RollContents(*Accessories, bDeal ? GetLowHealthRow() : UPathfinderRoomRewardSettings::GetChestRowName(ChestType), GetAccessoriesShown(bDeal));
	if (Contents.IsEmpty())
	{
		UE_LOG(LogChest, Warning, TEXT("%s: no accessory left that the player can get. Nothing was paid."), *GetName());
		Refuse();
		return;
	}
	if (Gold > 0 && !Wallet->TrySpendGold(Gold))
	{
		Refuse();
		return;
	}
	const int32 HealthCost = GetHealthCost(Interactor);
	if (HealthCost > 0)
	{
		UHealthComponent::FindHealthComponent(Interactor)->SpendHealth(HealthCost); // stops at 1 by itself
	}

	UE_LOG(LogChest, Log, TEXT("%s: %s chest opened for %d gold and %d health%s."), *GetName(),
		*UPathfinderRoomRewardSettings::GetChestRowName(ChestType).ToString(), Gold, HealthCost, bDeal ? TEXT(" (low health deal)") : TEXT(""));
	if (USoundBase* Sound = UPathfinderRoomRewardSettings::Get()->ChestOpenSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
	SetActorTickEnabled(true); // the lid

	// With a single accessory left there is nothing to choose.
	if (Contents.Num() > 1)
	{
		Choices = Contents;
		SetState(EChestState::Choosing);
		OnChestOpened();
		OpenChoiceScreen(Interactor);
	}
	else
	{
		SetState(EChestState::Opened);
		OnChestOpened();
		Give(Contents[0], Interactor);
	}
}

void APathfinderChest::Refuse()
{
	if (USoundBase* Sound = UPathfinderRoomRewardSettings::Get()->ChestRefusedSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
	OnChestRefused();
}

// ---------------------------------------------------------------- Contents

TArray<FName> APathfinderChest::RollContents(UAccessoryManagerComponent& Accessories, FName RarityRow, int32 Count) const
{
	const UDataTable* RarityTable = UPathfinderRoomRewardSettings::Get()->RarityTable.LoadSynchronous();

	TArray<FName> Contents;
	for (int32 Item = 0; Item < Count; ++Item)
	{
		// Every accessory rolls its own rarity, and no accessory is shown twice.
		EItemRarity Lowest = EItemRarity::Common;
		const EItemRarity Rarity = UPathfinderLootStatics::RollRarityRow(RarityRow, RarityTable, &Lowest);

		// Roll Chest Accessory steps down when a rarity is empty. Never below what this chest promises: look higher instead.
		FName Found;
		for (int32 Tier = static_cast<int32>(Rarity); Found.IsNone() && Tier <= static_cast<int32>(EItemRarity::Legendary); ++Tier)
		{
			const FName Id = Accessories.RollChestAccessory(static_cast<EItemRarity>(Tier), Contents);
			FAccessoryData Data;
			if (!Id.IsNone() && Accessories.GetAccessoryData(Id, Data) && Data.Rarity >= Lowest)
			{
				Found = Id;
			}
		}
		if (Found.IsNone())
		{
			break;
		}
		Contents.Add(Found);
	}
	return Contents;
}

bool APathfinderChest::TakeChoice(int32 Index, AActor* Opener)
{
	if (State != EChestState::Choosing || !Choices.IsValidIndex(Index) || !Opener)
	{
		return false;
	}
	const FName Picked = Choices[Index];
	SetState(EChestState::Opened);
	Give(Picked, Opener);
	return true;
}

void APathfinderChest::Give(FName AccessoryId, AActor* Opener)
{
	UAccessoryManagerComponent* Accessories = Opener ? Opener->FindComponentByClass<UAccessoryManagerComponent>() : nullptr;
	if (!Accessories || !Accessories->AddAccessory(AccessoryId))
	{
		UE_LOG(LogChest, Warning, TEXT("%s: could not give '%s'."), *GetName(), *AccessoryId.ToString());
		return;
	}
	UE_LOG(LogChest, Log, TEXT("%s: gave '%s'."), *GetName(), *AccessoryId.ToString());
	OnAccessoryGiven(AccessoryId, Opener);

	// The popup is a Blueprint with a function SetUp(AccesoryID), its spelling. Found by name, the way BP_BasicChest calls it.
	const APawn* Pawn = Cast<APawn>(Opener);
	APlayerController* Player = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	UClass* PopupClass = UPathfinderRoomRewardSettings::Get()->AccessoryPopupClass.LoadSynchronous();
	if (!Player || !PopupClass)
	{
		return;
	}
	UUserWidget* Popup = CreateWidget<UUserWidget>(Player, PopupClass);
	UFunction* SetUp = Popup ? Popup->FindFunction(TEXT("SetUp")) : nullptr;
	if (SetUp && SetUp->NumParms == 1 && SetUp->ParmsSize == sizeof(FName) && CastField<FNameProperty>(SetUp->PropertyLink))
	{
		Popup->AddToViewport();
		Popup->ProcessEvent(SetUp, &AccessoryId);
	}
	else
	{
		UE_LOG(LogChest, Warning, TEXT("No accessory popup: %s needs a function SetUp with one Name input."), *PopupClass->GetName());
	}
}

void APathfinderChest::OpenChoiceScreen(AActor* Opener)
{
	// Interact still works while the screen fades in: don't open a second one.
	if (ChoiceScreen.IsValid() && ChoiceScreen->IsShowing(this))
	{
		return;
	}

	const APawn* Pawn = Cast<APawn>(Opener);
	APlayerController* Player = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	UPathfinderUISubsystem* UI = LocalPlayer ? LocalPlayer->GetSubsystem<UPathfinderUISubsystem>() : nullptr;
	if (!UI || !UI->InitializeLayout(Player))
	{
		return;
	}

	TSubclassOf<UPathfinderChestChoiceWidget> ScreenClass = UPathfinderRoomRewardSettings::Get()->ChoiceWidgetClass.LoadSynchronous();
	if (!ScreenClass)
	{
		ScreenClass = UPathfinderChestChoiceWidget::StaticClass();
	}
	if (UPathfinderChestChoiceWidget* Screen = Cast<UPathfinderChestChoiceWidget>(UI->PushWidgetToLayer(PathfinderUITags::Layer_GameMenu, ScreenClass)))
	{
		ChoiceScreen = Screen;
		Screen->ShowChest(this, Opener);
	}
	else
	{
		UE_LOG(LogChest, Warning, TEXT("%s: the choice screen could not be opened."), *GetName());
	}
}

void APathfinderChest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	LidAlpha = FMath::Min(1.f, LidAlpha + DeltaSeconds / LidOpenTime);
	LidMesh->SetRelativeRotation(LidClosedRotation + FRotator(LidOpenAngle * FMath::InterpEaseOut(0.f, 1.f, LidAlpha, 2.f), 0.f, 0.f));
	if (LidAlpha >= 1.f)
	{
		SetActorTickEnabled(false);
	}
}

#undef LOCTEXT_NAMESPACE
