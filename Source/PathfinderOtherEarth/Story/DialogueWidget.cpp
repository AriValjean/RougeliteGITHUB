// DialogueWidget.cpp

#include "Story/DialogueWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/AudioComponent.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/RichTextBlock.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Story/DialogueSubsystem.h"
#include "Story/StorySettings.h"

namespace DialogueLook
{
	// UI style guide (hex codes are sRGB).
	FLinearColor Panel()  { return FLinearColor(FColor::FromHex(TEXT("313531"))); }
	FLinearColor Raised() { return FLinearColor(FColor::FromHex(TEXT("393E41"))); }
	FLinearColor Border() { return FLinearColor(FColor::FromHex(TEXT("565E5C"))); }
	FLinearColor Linen()  { return FLinearColor(FColor::FromHex(TEXT("F7E9DE"))); }
	FLinearColor Muted()  { return FLinearColor(FColor::FromHex(TEXT("9EACB0"))); }
	FLinearColor Neon()   { return FLinearColor(FColor::FromHex(TEXT("0AFFEB"))); }

	const FName Hidden(TEXT("Hidden"));

	FSlateFontInfo Font(const FSoftObjectPath& Path, float Size, FName Weight = TEXT("Regular"))
	{
		FSlateFontInfo Info = UTextBlock::StaticClass()->GetDefaultObject<UTextBlock>()->GetFont();
		if (const UObject* FontAsset = Path.TryLoad())
		{
			Info.FontObject = FontAsset;
			Info.TypefaceFontName = Weight;
		}
		Info.Size = Size;
		return Info;
	}

	FSlateBrush Box(const FLinearColor& Fill, float Radius, float Outline = 0.f)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = Fill;
		Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(Radius, Radius, Radius, Radius), Border(), Outline);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		return Brush;
	}
}

// ---------------------------------------------------------------- Dialogue screen

UPathfinderDialogueWidget::UPathfinderDialogueWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InputConfig = EPathfinderWidgetInputMode::Menu; // the player can't move, the game keeps running
	bIsBackHandler = true;                          // Escape / gamepad B = skip
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::Visible);       // so a click anywhere continues
}

void UPathfinderDialogueWidget::NativeOnInitialized()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	Super::NativeOnInitialized();
	SetUpLineStyles();
}

UWidget* UPathfinderDialogueWidget::BuildPortrait(TObjectPtr<UImage>& OutImage, TObjectPtr<UTextBlock>& OutLetter)
{
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
	Size->SetWidthOverride(360.f);
	Size->SetHeightOverride(460.f);

	UOverlay* Stack = WidgetTree->ConstructWidget<UOverlay>();
	Size->AddChild(Stack);

	// Card with a letter, until there is portrait art.
	UBorder* Card = WidgetTree->ConstructWidget<UBorder>();
	Card->SetBrush(DialogueLook::Box(DialogueLook::Raised(), 12.f, 2.f));
	Card->SetHorizontalAlignment(HAlign_Center);
	Card->SetVerticalAlignment(VAlign_Center);
	UOverlaySlot* CardSlot = Stack->AddChildToOverlay(Card);
	CardSlot->SetHorizontalAlignment(HAlign_Fill);
	CardSlot->SetVerticalAlignment(VAlign_Fill);

	OutLetter = WidgetTree->ConstructWidget<UTextBlock>();
	OutLetter->SetFont(DialogueLook::Font(UPathfinderStorySettings::Get()->NameFont, 120.f, TEXT("Bold")));
	OutLetter->SetColorAndOpacity(DialogueLook::Muted());
	Card->SetContent(OutLetter);

	OutImage = WidgetTree->ConstructWidget<UImage>();
	UOverlaySlot* ImageSlot = Stack->AddChildToOverlay(OutImage);
	ImageSlot->SetHorizontalAlignment(HAlign_Fill);
	ImageSlot->SetVerticalAlignment(VAlign_Fill);
	return Size;
}

void UPathfinderDialogueWidget::BuildDefaultLayout()
{
	const UPathfinderStorySettings* Settings = UPathfinderStorySettings::Get();

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Root;

	// [player portrait] [dialogue box] [NPC portrait]. The side that isn't speaking is collapsed, and the box takes its room.
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UOverlaySlot* RowSlot = Root->AddChildToOverlay(Row);
	RowSlot->SetHorizontalAlignment(HAlign_Fill);
	RowSlot->SetVerticalAlignment(VAlign_Bottom);
	RowSlot->SetPadding(FMargin(120.f, 0.f, 120.f, 60.f));

	Panel_Player = BuildPortrait(Img_Player, Txt_PlayerLetter);
	UHorizontalBoxSlot* PlayerSlot = Row->AddChildToHorizontalBox(Panel_Player);
	PlayerSlot->SetVerticalAlignment(VAlign_Bottom);
	PlayerSlot->SetPadding(FMargin(0.f, 0.f, 24.f, 0.f));

	USizeBox* BoxSize = WidgetTree->ConstructWidget<USizeBox>();
	BoxSize->SetMinDesiredHeight(260.f);
	UHorizontalBoxSlot* BoxSlot = Row->AddChildToHorizontalBox(BoxSize);
	BoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	BoxSlot->SetVerticalAlignment(VAlign_Bottom);

	Panel_NPC = BuildPortrait(Img_NPC, Txt_NPCLetter);
	UHorizontalBoxSlot* NPCSlot = Row->AddChildToHorizontalBox(Panel_NPC);
	NPCSlot->SetVerticalAlignment(VAlign_Bottom);
	NPCSlot->SetPadding(FMargin(24.f, 0.f, 0.f, 0.f));

	FLinearColor PanelColor = DialogueLook::Panel();
	PanelColor.A = 0.96f;
	UBorder* Box = WidgetTree->ConstructWidget<UBorder>();
	Box->SetBrush(DialogueLook::Box(PanelColor, 12.f, 2.f));
	Box->SetPadding(FMargin(40.f, 26.f, 40.f, 26.f));
	Box->SetHorizontalAlignment(HAlign_Fill);
	Box->SetVerticalAlignment(VAlign_Fill);
	BoxSize->AddChild(Box);

	UOverlay* BoxStack = WidgetTree->ConstructWidget<UOverlay>();
	Box->SetContent(BoxStack);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UOverlaySlot* ColumnSlot = BoxStack->AddChildToOverlay(Column);
	ColumnSlot->SetHorizontalAlignment(HAlign_Fill);
	ColumnSlot->SetVerticalAlignment(VAlign_Top);

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Header)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	Txt_Name = WidgetTree->ConstructWidget<UTextBlock>();
	Txt_Name->SetFont(DialogueLook::Font(Settings->NameFont, 28.f, TEXT("Bold")));
	Txt_Name->SetColorAndOpacity(DialogueLook::Linen());
	Header->AddChildToHorizontalBox(Txt_Name)->SetVerticalAlignment(VAlign_Bottom);
	Txt_Title = WidgetTree->ConstructWidget<UTextBlock>();
	Txt_Title->SetFont(DialogueLook::Font(Settings->TextFont, 15.f));
	Txt_Title->SetColorAndOpacity(DialogueLook::Muted());
	UHorizontalBoxSlot* TitleSlot = Header->AddChildToHorizontalBox(Txt_Title);
	TitleSlot->SetVerticalAlignment(VAlign_Bottom);
	TitleSlot->SetPadding(FMargin(16.f, 0.f, 0.f, 5.f));

	FTextBlockStyle LineStyle = FTextBlockStyle::GetDefault();
	LineStyle.SetFont(DialogueLook::Font(Settings->TextFont, 22.f));
	LineStyle.SetColorAndOpacity(DialogueLook::Linen());
	Txt_Line = WidgetTree->ConstructWidget<URichTextBlock>();
	Txt_Line->SetDefaultTextStyle(LineStyle);
	Txt_Line->SetAutoWrapText(true);
	Column->AddChildToVerticalBox(Txt_Line)->SetPadding(FMargin(0.f, 0.f, 30.f, 0.f));

	UImage* Continue = WidgetTree->ConstructWidget<UImage>();
	Continue->SetBrush(DialogueLook::Box(DialogueLook::Neon(), 2.f));
	Continue->SetDesiredSizeOverride(FVector2D(12.f, 12.f));
	Continue->SetRenderTransformAngle(45.f);
	Icon_Continue = Continue;
	UOverlaySlot* ContinueSlot = BoxStack->AddChildToOverlay(Continue);
	ContinueSlot->SetHorizontalAlignment(HAlign_Right);
	ContinueSlot->SetVerticalAlignment(VAlign_Bottom);
}

void UPathfinderDialogueWidget::SetUpLineStyles()
{
	if (!Txt_Line)
	{
		return;
	}

	// "Default" = the look of the text block, "Hidden" = the same but invisible, for the part that isn't typed yet.
	FRichTextStyleRow Shown;
	if (const UDataTable* Existing = Txt_Line->GetTextStyleSet())
	{
		if (const FRichTextStyleRow* Row = Existing->FindRow<FRichTextStyleRow>(TEXT("Default"), TEXT("Dialogue"), false))
		{
			Shown = *Row;
		}
	}
	else
	{
		// No public getter for the style set on the widget itself.
		const FStructProperty* Style = FindFProperty<FStructProperty>(URichTextBlock::StaticClass(), TEXT("DefaultTextStyleOverride"));
		Shown.TextStyle = *Style->ContainerPtrToValuePtr<FTextBlockStyle>(Txt_Line);
	}
	FRichTextStyleRow Hidden = Shown;
	Hidden.TextStyle.SetColorAndOpacity(FLinearColor::Transparent);
	Hidden.TextStyle.SetShadowColorAndOpacity(FLinearColor::Transparent);
	Hidden.TextStyle.Font.OutlineSettings.OutlineColor = FLinearColor::Transparent;

	UDataTable* Styles = NewObject<UDataTable>(this);
	Styles->RowStruct = FRichTextStyleRow::StaticStruct();
	Styles->AddRow(TEXT("Default"), Shown);
	Styles->AddRow(DialogueLook::Hidden, Hidden);
	Txt_Line->SetTextStyleSet(Styles);
}

void UPathfinderDialogueWidget::Play(const FDialogueConversationRow& Conversation)
{
	Lines = Conversation.Lines;
	NPCId = Conversation.NPC;

	LoadedAssets.Reset();
	for (const FDialogueLine& Line : Lines)
	{
		LoadedAssets.Add(Line.Portrait.LoadSynchronous());
		LoadedAssets.Add(Line.Voice.LoadSynchronous());
	}
	ShowLine(0);
}

void UPathfinderDialogueWidget::ShowLine(int32 Index)
{
	LineIndex = Index;
	const FDialogueLine& Line = Lines[Index];
	const UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this);
	const bool bPlayer = Line.Speaker == EDialogueSpeaker::Player;
	const FDialogueSpeakerRow Speaker = Dialogue ? Dialogue->GetSpeaker(bPlayer ? FName(TEXT("Player")) : NPCId) : FDialogueSpeakerRow();

	// Whoever isn't speaking disappears, and the dialogue box moves next to whoever is.
	if (Panel_Player)
	{
		Panel_Player->SetVisibility(bPlayer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Panel_NPC)
	{
		Panel_NPC->SetVisibility(bPlayer ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	UTexture2D* Portrait = Line.Portrait.IsNull() ? Speaker.Portrait.LoadSynchronous() : Line.Portrait.LoadSynchronous();
	if (UImage* Image = bPlayer ? Img_Player : Img_NPC)
	{
		Image->SetBrushFromTexture(Portrait);
		Image->SetVisibility(Portrait ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (UTextBlock* Letter = bPlayer ? Txt_PlayerLetter : Txt_NPCLetter)
	{
		// "The Merchant" -> M
		FString Name = Speaker.DisplayName.ToString();
		Name.RemoveFromStart(TEXT("The "));
		Letter->SetText(FText::FromString(Name.Left(1).ToUpper()));
		// The stand-in card (the letter's parent) makes room for real art, which can then have any outline.
		UWidget* Card = Letter->GetParent() ? static_cast<UWidget*>(Letter->GetParent()) : Letter;
		Card->SetVisibility(Portrait ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (Txt_Name)
	{
		Txt_Name->SetText(Speaker.DisplayName);
	}
	if (Txt_Title)
	{
		Txt_Title->SetText(Speaker.Title);
	}

	FullLine = (Dialogue ? Dialogue->FormatLine(Line.Text) : Line.Text).ToString();
	RevealProgress = 0.f;
	// Lines with their own rich text tags can't be cut in half, so they appear at once.
	const bool bTypes = UPathfinderStorySettings::Get()->CharactersPerSecond > 0.f && !FullLine.Contains(TEXT("</>"));
	RevealedLength = bTypes ? 0 : FullLine.Len();
	ShowRevealed();

	if (Voice)
	{
		Voice->Stop();
		Voice = nullptr;
	}
	if (USoundBase* Sound = Line.Voice.LoadSynchronous())
	{
		Voice = UGameplayStatics::SpawnSound2D(this, Sound);
	}

	OnLineStarted(bPlayer);
}

void UPathfinderDialogueWidget::ShowRevealed()
{
	if (Txt_Line)
	{
		const FString Text = IsTyping()
			? FString::Printf(TEXT("%s<%s>%s</>"), *FullLine.Left(RevealedLength), *DialogueLook::Hidden.ToString(), *FullLine.Mid(RevealedLength))
			: FullLine;
		Txt_Line->SetText(FText::FromString(Text));
	}
	if (Icon_Continue)
	{
		Icon_Continue->SetVisibility(IsTyping() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	}
}

void UPathfinderDialogueWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (IsTyping())
	{
		RevealProgress += InDeltaTime * UPathfinderStorySettings::Get()->CharactersPerSecond;
		if (const int32 NewLength = FMath::Min(FMath::FloorToInt(RevealProgress), FullLine.Len()); NewLength != RevealedLength)
		{
			RevealedLength = NewLength;
			ShowRevealed();
		}
	}
}

void UPathfinderDialogueWidget::Advance()
{
	if (!Lines.IsValidIndex(LineIndex))
	{
		return;
	}
	if (IsTyping())
	{
		RevealedLength = FullLine.Len();
		ShowRevealed();
	}
	else if (Lines.IsValidIndex(LineIndex + 1))
	{
		ShowLine(LineIndex + 1);
	}
	else
	{
		Skip();
	}
}

void UPathfinderDialogueWidget::Skip()
{
	LineIndex = INDEX_NONE; // ignores input while the screen fades out
	DeactivateWidget();
}

void UPathfinderDialogueWidget::NativeOnDeactivated()
{
	if (Voice)
	{
		Voice->Stop();
		Voice = nullptr;
	}
	Super::NativeOnDeactivated();
	if (UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this))
	{
		Dialogue->HandleScreenClosed();
	}
}

bool UPathfinderDialogueWidget::NativeOnHandleBackAction()
{
	Skip();
	return true;
}

UWidget* UPathfinderDialogueWidget::NativeGetDesiredFocusTarget() const
{
	return const_cast<UPathfinderDialogueWidget*>(this);
}

FReply UPathfinderDialogueWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::E || Key == EKeys::F || Key == EKeys::SpaceBar || Key == EKeys::Enter
		|| Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Gamepad_FaceButton_Left)
	{
		// Not while the key is held: the press that started the conversation would skip through it.
		if (!InKeyEvent.IsRepeat())
		{
			Advance();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UPathfinderDialogueWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		Advance();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UPathfinderDialogueWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Fast clicking arrives here instead of in Mouse Button Down.
	return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

// ---------------------------------------------------------------- "!" marker

void UPathfinderDialogueMarker::NativeOnInitialized()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		FSlateFontInfo Font = DialogueLook::Font(UPathfinderStorySettings::Get()->NameFont, 48.f, TEXT("Bold"));
		Font.OutlineSettings = FFontOutlineSettings(3, DialogueLook::Panel());
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
		Text->SetText(INVTEXT("!"));
		Text->SetFont(Font);
		Text->SetColorAndOpacity(DialogueLook::Neon());
		WidgetTree->RootWidget = Text;
	}
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UPathfinderDialogueMarker::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Time += InDeltaTime;
	SetRenderTranslation(FVector2D(0.f, -6.f * FMath::Abs(FMath::Sin(Time * 2.5f)))); // small bounce
}
