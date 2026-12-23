// RunSummaryWidget.cpp

#include "RoomFlow/RunSummaryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "RoomFlow/RoomFlowSettings.h"
#include "Story/StorySettings.h"
#include "UI/PathfinderCodeLook.h"
#include "UI/PathfinderFormatLibrary.h"
#include "UI/PathfinderUIStyleLibrary.h"

#define LOCTEXT_NAMESPACE "RunSummary"

namespace
{
	constexpr float RowHeight = 46.f;
	constexpr float IconSize = 68.f;

	FLinearColor WithAlpha(FLinearColor Color, float Alpha)
	{
		Color.A = Alpha;
		return Color;
	}

	/** Small helpers so the layout below reads top to bottom. */
	struct FBuilder
	{
		UWidgetTree* Tree;
		const UPathfinderStorySettings* Fonts = UPathfinderStorySettings::Get();

		UTextBlock* Text(const FText& Content, bool bDisplayFont, float Size, const FLinearColor& Color, FName Weight = TEXT("Regular")) const
		{
			UTextBlock* Block = Tree->ConstructWidget<UTextBlock>();
			Block->SetText(Content);
			Block->SetFont(PathfinderCodeLook::Font(bDisplayFont ? Fonts->NameFont : Fonts->TextFont, Size, Weight));
			Block->SetColorAndOpacity(Color);
			return Block;
		}

		UBorder* Panel(const FLinearColor& Fill, const FMargin& Padding, float Radius = 0.f) const
		{
			UBorder* Border = Tree->ConstructWidget<UBorder>();
			Border->SetBrush(PathfinderCodeLook::Box(Fill, Radius));
			Border->SetPadding(Padding);
			return Border;
		}

		/** One stat: name on the left half, number on the right half. */
		void Stat(UVerticalBox* Column, const FText& Name, const FText& Value, bool bNewGroup = false) const
		{
			USizeBox* Size = Tree->ConstructWidget<USizeBox>();
			Size->SetHeightOverride(RowHeight);
			Column->AddChildToVerticalBox(Size)->SetPadding(FMargin(0.f, bNewGroup ? 20.f : 4.f, 0.f, 0.f));
			UBorder* Bar = Panel(WithAlpha(PathfinderCodeLook::Raised(), 0.78f), FMargin(20.f, 0.f));
			Bar->SetVerticalAlignment(VAlign_Center);
			Size->AddChild(Bar);

			UHorizontalBox* Row = Tree->ConstructWidget<UHorizontalBox>();
			Bar->SetContent(Row);
			UTextBlock* NameText = Text(Name, false, 18.f, PathfinderCodeLook::Linen());
			NameText->SetJustification(ETextJustify::Right);
			UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(NameText);
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			NameSlot->SetPadding(FMargin(0.f, 0.f, 28.f, 0.f));
			UTextBlock* ValueText = Text(Value, false, 18.f, PathfinderCodeLook::Neon());
			UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(ValueText);
			ValueSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ValueSlot->SetPadding(FMargin(28.f, 0.f, 0.f, 0.f));
		}

		/** "Class   Rogue, Assassin" */
		void Fact(UVerticalBox* Column, const FText& Name, const FText& Value) const
		{
			UHorizontalBox* Row = Tree->ConstructWidget<UHorizontalBox>();
			Column->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
			USizeBox* NameWidth = Tree->ConstructWidget<USizeBox>();
			NameWidth->SetWidthOverride(130.f);
			NameWidth->AddChild(Text(Name, false, 18.f, PathfinderCodeLook::Muted()));
			Row->AddChildToHorizontalBox(NameWidth);
			Row->AddChildToHorizontalBox(Text(Value, false, 18.f, PathfinderCodeLook::Linen()));
		}

		void Header(UVerticalBox* Column, const FText& Name, float Above) const
		{
			UBorder* Bar = Panel(PathfinderCodeLook::Raised(), FMargin(16.f, 6.f));
			Bar->SetContent(Text(Name, true, 18.f, PathfinderCodeLook::Linen(), TEXT("Bold")));
			Column->AddChildToVerticalBox(Bar)->SetPadding(FMargin(0.f, Above, 0.f, 14.f));
		}

		void Items(UVerticalBox* Column, const TArray<FRunSummaryItem>& List) const
		{
			if (List.IsEmpty())
			{
				Column->AddChildToVerticalBox(Text(LOCTEXT("NoItems", "None"), false, 16.f, PathfinderCodeLook::Muted()));
				return;
			}
			UWrapBox* Grid = Tree->ConstructWidget<UWrapBox>();
			Grid->SetInnerSlotPadding(FVector2D(10.f, 10.f));
			Column->AddChildToVerticalBox(Grid);
			for (const FRunSummaryItem& Item : List)
			{
				USizeBox* Size = Tree->ConstructWidget<USizeBox>();
				Size->SetWidthOverride(IconSize);
				Size->SetHeightOverride(IconSize);
				Size->SetToolTipText(Item.Name);
				Grid->AddChildToWrapBox(Size);

				UBorder* Frame = Tree->ConstructWidget<UBorder>();
				Frame->SetBrush(PathfinderCodeLook::Box(PathfinderCodeLook::Raised(), 8.f, 2.f, UPathfinderUIStyleLibrary::GetRarityFrameColor(Item.Rarity)));
				Frame->SetPadding(FMargin(6.f));
				Size->AddChild(Frame);
				UOverlay* Stack = Tree->ConstructWidget<UOverlay>();
				Frame->SetContent(Stack);
				if (UTexture2D* Texture = Item.Icon.LoadSynchronous())
				{
					UImage* Icon = Tree->ConstructWidget<UImage>();
					Icon->SetBrushFromTexture(Texture);
					UOverlaySlot* IconSlot = Stack->AddChildToOverlay(Icon);
					IconSlot->SetHorizontalAlignment(HAlign_Fill);
					IconSlot->SetVerticalAlignment(VAlign_Fill);
				}
				else // no icon yet: the first letter, so it isn't an empty box
				{
					UOverlaySlot* LetterSlot = Stack->AddChildToOverlay(Text(FText::FromString(Item.Name.ToString().Left(1)), true, 26.f, PathfinderCodeLook::Muted(), TEXT("Bold")));
					LetterSlot->SetHorizontalAlignment(HAlign_Center);
					LetterSlot->SetVerticalAlignment(VAlign_Center);
				}
				if (Item.Count > 1)
				{
					UTextBlock* Count = Text(FText::Format(LOCTEXT("Count", "x{0}"), Item.Count), false, 14.f, PathfinderCodeLook::Linen(), TEXT("Bold"));
					Count->SetShadowOffset(FVector2D(1.f, 1.f));
					Count->SetShadowColorAndOpacity(FLinearColor::Black);
					UOverlaySlot* CountSlot = Stack->AddChildToOverlay(Count);
					CountSlot->SetHorizontalAlignment(HAlign_Right);
					CountSlot->SetVerticalAlignment(VAlign_Bottom);
				}
			}
		}
	};
}

UPathfinderRunSummaryWidget::UPathfinderRunSummaryWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InputConfig = EPathfinderWidgetInputMode::Menu;
	bPauseGameWhileActive = true;
	bIsBackHandler = true;
	SetIsFocusable(true);
}

void UPathfinderRunSummaryWidget::NativeOnInitialized()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
		Background->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.62f)); // the game stays visible behind it
		Background->SetPadding(FMargin(110.f, 40.f, 110.f, 48.f));
		WidgetTree->RootWidget = Background;
		Page = WidgetTree->ConstructWidget<UVerticalBox>();
		Background->SetContent(Page);
	}
	Super::NativeOnInitialized();
}

void UPathfinderRunSummaryWidget::ShowSummary(const FRunSummary& InSummary, FSimpleDelegate InOnContinue)
{
	Summary = InSummary;
	OnContinue = MoveTemp(InOnContinue);
	OpenedAt = FPlatformTime::Seconds();
	if (Page)
	{
		FillDefaultLayout();
		RequestRefreshFocus(); // the screen was opened before it had its button
	}
	OnSummaryReady();
}

void UPathfinderRunSummaryWidget::FillDefaultLayout()
{
	const FBuilder Build{ WidgetTree };
	const bool bWon = Summary.Result == ERunResult::Won;
	const auto Number = [](double Value) { return UPathfinderFormatLibrary::FormatWholeNumber(static_cast<float>(Value)); };
	Page->ClearChildren();

	// ---- Title, and what killed the player on the right ----
	UHorizontalBox* Top = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(Top);
	UTextBlock* Title = Build.Text(bWon ? LOCTEXT("Victory", "VICTORY") : LOCTEXT("Defeated", "DEFEATED"), true, 120.f,
		bWon ? PathfinderCodeLook::Neon() : PathfinderCodeLook::Linen(), TEXT("Bold"));
	FSlateFontInfo TitleFont = Title->GetFont();
	TitleFont.LetterSpacing = 160;
	Title->SetFont(TitleFont);
	Top->AddChildToHorizontalBox(Title)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	if (!Summary.KillerName.IsEmpty())
	{
		UHorizontalBoxSlot* SlainSlot = Top->AddChildToHorizontalBox(Build.Text(
			FText::Format(LOCTEXT("Slain", "Slain by {0}"), Summary.KillerName), false, 24.f, PathfinderCodeLook::Linen()));
		SlainSlot->SetVerticalAlignment(VAlign_Bottom);
		SlainSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 34.f));
	}

	UHorizontalBox* Middle = WidgetTree->ConstructWidget<UHorizontalBox>();
	UVerticalBoxSlot* MiddleSlot = Page->AddChildToVerticalBox(Middle);
	MiddleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	MiddleSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 24.f));

	// ---- Left: the numbers ----
	UVerticalBox* Stats = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBoxSlot* StatsSlot = Middle->AddChildToHorizontalBox(Stats);
	StatsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	StatsSlot->SetPadding(FMargin(0.f, 0.f, 50.f, 0.f));
	Build.Stat(Stats, LOCTEXT("Time", "Time"), FormatRunTime(Summary.Seconds));
	Build.Stat(Stats, LOCTEXT("Stage", "Furthest Stage"), FText::Format(LOCTEXT("StageValue", "{0} (Stage {1})"), Summary.StageName, Summary.StageNumber));
	Build.Stat(Stats, LOCTEXT("Rooms", "Rooms Cleared"), Number(Summary.RoomsCleared));
	Build.Stat(Stats, LOCTEXT("Enemies", "Enemies Killed"), Number(Summary.EnemiesKilled), true);
	Build.Stat(Stats, LOCTEXT("Elites", "Elites Killed"), Number(Summary.ElitesKilled));
	Build.Stat(Stats, LOCTEXT("Bosses", "Bosses Killed"), Number(Summary.BossesKilled));
	Build.Stat(Stats, LOCTEXT("Dealt", "Damage Dealt"), Number(Summary.DamageDealt), true);
	Build.Stat(Stats, LOCTEXT("Biggest", "Biggest Hit"), Number(Summary.BiggestHit));
	Build.Stat(Stats, LOCTEXT("Taken", "Damage Taken"), Number(Summary.DamageTaken));
	Build.Stat(Stats, LOCTEXT("Gold", "Gold Earned"), Number(Summary.GoldEarned), true);
	Build.Stat(Stats, LOCTEXT("Memoria", "Memoria Earned"), Number(Summary.MemoriaEarned));

	// ---- Right: class, killer and items ----
	UBorder* InfoPanel = Build.Panel(WithAlpha(PathfinderCodeLook::Panel(), 0.86f), FMargin(24.f, 20.f), 10.f);
	UHorizontalBoxSlot* InfoSlot = Middle->AddChildToHorizontalBox(InfoPanel);
	InfoSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	InfoSlot->SetPadding(FMargin(50.f, 4.f, 0.f, 0.f));
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	InfoPanel->SetContent(Scroll);
	UVerticalBox* Info = WidgetTree->ConstructWidget<UVerticalBox>();
	Scroll->AddChild(Info);
	Build.Header(Info, LOCTEXT("Info", "Info"), 0.f);
	Build.Fact(Info, LOCTEXT("Class", "Class"), Summary.ClassName);
	if (!Summary.SubclassName.IsEmpty())
	{
		Build.Fact(Info, LOCTEXT("Subclass", "Subclass"), Summary.SubclassName);
	}
	if (!Summary.KillerName.IsEmpty())
	{
		Build.Fact(Info, LOCTEXT("KilledBy", "Killed by"), Summary.KillerName);
	}
	Build.Header(Info, LOCTEXT("Accessories", "Accessories Collected"), 16.f);
	Build.Items(Info, Summary.Accessories);
	Build.Header(Info, LOCTEXT("Materials", "Materials Found"), 24.f);
	Build.Items(Info, Summary.Materials);

	// ---- Continue ----
	USizeBox* ButtonSize = WidgetTree->ConstructWidget<USizeBox>();
	ButtonSize->SetWidthOverride(320.f);
	ButtonSize->SetHeightOverride(64.f);
	Page->AddChildToVerticalBox(ButtonSize)->SetHorizontalAlignment(HAlign_Right);
	ContinueButton = WidgetTree->ConstructWidget<UButton>();
	ButtonSize->AddChild(ContinueButton);
	FButtonStyle Style;
	Style.SetNormal(PathfinderCodeLook::Box(PathfinderCodeLook::Raised(), 10.f, 2.f, PathfinderCodeLook::Linen()));
	Style.SetHovered(PathfinderCodeLook::Box(PathfinderCodeLook::Raised(), 10.f, 3.f, PathfinderCodeLook::Neon()));
	Style.SetPressed(PathfinderCodeLook::Box(PathfinderCodeLook::Panel(), 10.f, 3.f, PathfinderCodeLook::Neon()));
	Style.SetNormalPadding(FMargin(0.f));
	Style.SetPressedPadding(FMargin(0.f));
	ContinueButton->SetStyle(Style);
	ContinueButton->OnClicked.AddUniqueDynamic(this, &UPathfinderRunSummaryWidget::HandleContinueClicked);
	UButtonSlot* LabelSlot = Cast<UButtonSlot>(ContinueButton->AddChild(Build.Text(LOCTEXT("Continue", "Continue"), true, 24.f, PathfinderCodeLook::Linen(), TEXT("Bold"))));
	LabelSlot->SetHorizontalAlignment(HAlign_Center);
	LabelSlot->SetVerticalAlignment(VAlign_Center);
}

void UPathfinderRunSummaryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (ContinueButton)
	{
		ContinueButton->SetRenderOpacity(CanContinue() ? 1.f : 0.35f);
	}
}

bool UPathfinderRunSummaryWidget::CanContinue() const
{
	return OnContinue.IsBound() && FPlatformTime::Seconds() - OpenedAt >= GetDefault<UPathfinderRoomFlowSettings>()->RunSummaryContinueDelay;
}

void UPathfinderRunSummaryWidget::Continue()
{
	if (CanContinue())
	{
		const FSimpleDelegate Action = MoveTemp(OnContinue);
		OnContinue.Unbind();
		Action.Execute();
	}
}

FText UPathfinderRunSummaryWidget::FormatRunTime(float Seconds)
{
	const int32 Total = FMath::Max(0, FMath::FloorToInt(Seconds));
	const int32 Hours = Total / 3600, Minutes = Total / 60 % 60, Rest = Total % 60;
	return FText::FromString(Hours > 0 ? FString::Printf(TEXT("%d:%02d:%02d"), Hours, Minutes, Rest) : FString::Printf(TEXT("%d:%02d"), Minutes, Rest));
}

UWidget* UPathfinderRunSummaryWidget::NativeGetDesiredFocusTarget() const
{
	return ContinueButton ? static_cast<UWidget*>(ContinueButton) : const_cast<UPathfinderRunSummaryWidget*>(this);
}

FReply UPathfinderRunSummaryWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// The button handles these itself while it has the focus; this is for when a click elsewhere took it away.
	const FKey Key = InKeyEvent.GetKey();
	if (!InKeyEvent.IsRepeat() && (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom))
	{
		Continue();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

#undef LOCTEXT_NAMESPACE
