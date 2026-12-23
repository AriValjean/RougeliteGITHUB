// ChestChoiceWidget.cpp

#include "Loot/ChestChoiceWidget.h"

#include "Accessory/AccessoryManagerComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Loot/PathfinderChest.h"
#include "Story/StorySettings.h"
#include "UI/PathfinderCodeLook.h"
#include "UI/PathfinderUIStyleLibrary.h"

#define LOCTEXT_NAMESPACE "ChestChoice"

namespace
{
	constexpr float CardWidth = 340.f;
	constexpr float CardHeight = 470.f;
}

UPathfinderChestChoiceWidget::UPathfinderChestChoiceWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InputConfig = EPathfinderWidgetInputMode::Menu;
	bPauseGameWhileActive = true;
	bIsBackHandler = true; // Escape / gamepad B = decide later
	SetIsFocusable(true);
}

void UPathfinderChestChoiceWidget::NativeOnInitialized()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	Super::NativeOnInitialized();
}

void UPathfinderChestChoiceWidget::BuildDefaultLayout()
{
	const UPathfinderStorySettings* Fonts = UPathfinderStorySettings::Get();

	FLinearColor Shade = PathfinderCodeLook::Panel();
	Shade.A = 0.88f;
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(Shade);
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Column);

	auto AddText = [&](const FText& Text, const FSlateFontInfo& Font, const FLinearColor& Color, const FMargin& Space)
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
		Block->SetText(Text);
		Block->SetFont(Font);
		Block->SetColorAndOpacity(Color);
		UVerticalBoxSlot* BlockSlot = Column->AddChildToVerticalBox(Block);
		BlockSlot->SetHorizontalAlignment(HAlign_Center);
		BlockSlot->SetPadding(Space);
	};
	AddText(LOCTEXT("Title", "Choose one"), PathfinderCodeLook::Font(Fonts->NameFont, 40.f, TEXT("Bold")), PathfinderCodeLook::Linen(), FMargin(0.f, 0.f, 0.f, 36.f));

	CardRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(CardRow)->SetHorizontalAlignment(HAlign_Center);

	AddText(LOCTEXT("Later", "Esc: decide later. The chest stays open."), PathfinderCodeLook::Font(Fonts->TextFont, 15.f), PathfinderCodeLook::Muted(), FMargin(0.f, 32.f, 0.f, 0.f));
}

void UPathfinderChestChoiceWidget::ShowChest(APathfinderChest* InChest, AActor* InOpener)
{
	Chest = InChest;
	Opener = InOpener;

	if (CardRow)
	{
		CardRow->ClearChildren();
		Cards.Reset();
		CardColors.Reset();
		SelectedCard = INDEX_NONE;
		const TArray<FName> Choices = GetChoices();
		for (int32 Index = 0; Index < Choices.Num(); ++Index)
		{
			AddCard(Index, Choices[Index]);
		}
		RequestRefreshFocus(); // the screen was opened before it had any cards
	}
	OnChoicesReady();
}

void UPathfinderChestChoiceWidget::AddCard(int32 Index, FName AccessoryId)
{
	const UPathfinderStorySettings* Fonts = UPathfinderStorySettings::Get();
	const UAccessoryManagerComponent* Accessories = Opener.IsValid() ? Opener->FindComponentByClass<UAccessoryManagerComponent>() : nullptr;
	FAccessoryData Data;
	if (!Accessories || !Accessories->GetAccessoryData(AccessoryId, Data))
	{
		Data.DisplayName = FText::FromName(AccessoryId);
	}

	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
	Size->SetWidthOverride(CardWidth);
	Size->SetHeightOverride(CardHeight);
	CardRow->AddChildToHorizontalBox(Size)->SetPadding(FMargin(14.f, 0.f));

	UButton* Card = WidgetTree->ConstructWidget<UButton>();
	Size->AddChild(Card);
	Cards.Add(Card);
	CardColors.Add(UPathfinderUIStyleLibrary::GetRarityFrameColor(Data.Rarity));
	StyleCard(Index, false);
	switch (Index)
	{
	case 0: Card->OnClicked.AddDynamic(this, &UPathfinderChestChoiceWidget::HandleCard0); break;
	case 1: Card->OnClicked.AddDynamic(this, &UPathfinderChestChoiceWidget::HandleCard1); break;
	default: Card->OnClicked.AddDynamic(this, &UPathfinderChestChoiceWidget::HandleCard2); break;
	}

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UButtonSlot* ColumnSlot = Cast<UButtonSlot>(Card->AddChild(Column));
	ColumnSlot->SetHorizontalAlignment(HAlign_Fill);
	ColumnSlot->SetVerticalAlignment(VAlign_Fill);
	ColumnSlot->SetPadding(FMargin(24.f, 28.f, 24.f, 20.f));

	USizeBox* IconSize = WidgetTree->ConstructWidget<USizeBox>();
	IconSize->SetWidthOverride(128.f);
	IconSize->SetHeightOverride(128.f);
	UVerticalBoxSlot* IconSlot = Column->AddChildToVerticalBox(IconSize);
	IconSlot->SetHorizontalAlignment(HAlign_Center);
	IconSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 20.f));
	if (UTexture2D* Texture = Data.Icon.LoadSynchronous())
	{
		UImage* Icon = WidgetTree->ConstructWidget<UImage>();
		Icon->SetBrushFromTexture(Texture);
		IconSize->AddChild(Icon);
	}

	auto AddText = [&](const FText& Text, const FSlateFontInfo& Font, const FLinearColor& Color, float Below, bool bFill = false)
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
		Block->SetText(Text);
		Block->SetFont(Font);
		Block->SetColorAndOpacity(Color);
		Block->SetJustification(ETextJustify::Center);
		Block->SetAutoWrapText(true);
		UVerticalBoxSlot* BlockSlot = Column->AddChildToVerticalBox(Block);
		BlockSlot->SetHorizontalAlignment(HAlign_Fill);
		BlockSlot->SetPadding(FMargin(0.f, 0.f, 0.f, Below));
		if (bFill)
		{
			BlockSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	};
	const FLinearColor RarityColor = UPathfinderUIStyleLibrary::GetRarityTextColor(Data.Rarity);
	AddText(Data.DisplayName, PathfinderCodeLook::Font(Fonts->NameFont, 22.f, TEXT("Bold")), RarityColor, 4.f);
	AddText(UPathfinderUIStyleLibrary::GetRarityDisplayName(Data.Rarity), PathfinderCodeLook::Font(Fonts->TextFont, 14.f), RarityColor, 18.f);
	AddText(Data.Description, PathfinderCodeLook::Font(Fonts->TextFont, 17.f), PathfinderCodeLook::Linen(), 8.f, true);

	const int32 Held = Accessories ? Accessories->GetStackCount(AccessoryId) : 0;
	AddText(Held > 0 ? FText::Format(LOCTEXT("Held", "You have {0}"), Held) : LOCTEXT("New", "New"),
		PathfinderCodeLook::Font(Fonts->TextFont, 14.f), PathfinderCodeLook::Muted(), 0.f);
}

void UPathfinderChestChoiceWidget::StyleCard(int32 Index, bool bSelected)
{
	FLinearColor Frame = CardColors[Index];
	FButtonStyle Style;
	const FSlateBrush Brush = PathfinderCodeLook::Box(PathfinderCodeLook::Raised(), 12.f, bSelected ? 4.f : 2.f, bSelected ? PathfinderCodeLook::Neon() : Frame);
	Style.SetNormal(Brush);
	Style.SetHovered(Brush);
	Style.SetPressed(Brush);
	Style.SetDisabled(Brush);
	Style.SetNormalPadding(FMargin(0.f));
	Style.SetPressedPadding(FMargin(0.f));
	Cards[Index]->SetStyle(Style);
}

void UPathfinderChestChoiceWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// The mouse wins over the keyboard / gamepad selection.
	int32 Selected = Cards.IndexOfByPredicate([](const UButton* Card) { return Card->IsHovered(); });
	if (Selected == INDEX_NONE)
	{
		Selected = Cards.IndexOfByPredicate([](const UButton* Card) { return Card->HasKeyboardFocus(); });
	}
	if (Selected != SelectedCard)
	{
		if (Cards.IsValidIndex(SelectedCard))
		{
			StyleCard(SelectedCard, false);
		}
		if (Cards.IsValidIndex(Selected))
		{
			StyleCard(Selected, true);
		}
		SelectedCard = Selected;
	}
}

TArray<FName> UPathfinderChestChoiceWidget::GetChoices() const
{
	return Chest.IsValid() ? Chest->GetChoices() : TArray<FName>();
}

void UPathfinderChestChoiceWidget::Choose(int32 Index)
{
	// Close first, so the popup for the new accessory isn't behind this screen and the game isn't paused.
	APathfinderChest* ChosenChest = Chest.Get();
	if (!IsActivated() || !ChosenChest || !ChosenChest->GetChoices().IsValidIndex(Index))
	{
		return;
	}
	Chest.Reset();
	DeactivateWidget();
	ChosenChest->TakeChoice(Index, Opener.Get());
}

void UPathfinderChestChoiceWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
	Chest.Reset(); // the widget is kept and used again for the next chest
}

bool UPathfinderChestChoiceWidget::NativeOnHandleBackAction()
{
	DeactivateWidget();
	return true;
}

UWidget* UPathfinderChestChoiceWidget::NativeGetDesiredFocusTarget() const
{
	return Cards.Num() > 0 ? static_cast<UWidget*>(Cards[0]) : const_cast<UPathfinderChestChoiceWidget*>(this);
}

FReply UPathfinderChestChoiceWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Numbers); ++Index)
	{
		if (InKeyEvent.GetKey() == Numbers[Index] && !InKeyEvent.IsRepeat())
		{
			Choose(Index);
			return FReply::Handled();
		}
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

#undef LOCTEXT_NAMESPACE
