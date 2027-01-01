// PathfinderSubclassChoiceWidget.cpp
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderSubclassChoiceWidget.cpp

#include "UI/PathfinderSubclassChoiceWidget.h"

#include "Classes/ClassNameLibrary.h"
#include "CommonTextBlock.h"
#include "Components/Image.h"
#include "GameFramework/Pawn.h"
#include "Skills/SkillComponent.h"
#include "Skills/SubclassTypes.h"
#include "Stats/StatsManagerComponent.h"
#include "UI/PathfinderButtonBase.h"
#include "UI/PathfinderConfirmDialog.h"
#include "UI/PathfinderFrontEndStatics.h"

#define LOCTEXT_NAMESPACE "PathfinderSubclassChoice"

UPathfinderSubclassChoiceWidget::UPathfinderSubclassChoiceWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InputConfig = EPathfinderWidgetInputMode::Menu;
	bPauseGameWhileActive = true;
	bIsBackHandler = true; // Escape / gamepad B = close without choosing
}

void UPathfinderSubclassChoiceWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Btn_OptionA->OnClicked().AddUObject(this, &ThisClass::HandleOptionA);
	Btn_OptionB->OnClicked().AddUObject(this, &ThisClass::HandleOptionB);
	Btn_Stay->OnClicked().AddUObject(this, &ThisClass::HandleStay);
}

void UPathfinderSubclassChoiceWidget::NativeOnActivated()
{
	OptionA = ESubclass::None;
	OptionB = ESubclass::None;

	if (const USkillComponent* Skills = GetPlayerSkills())
	{
		const TArray<ESubclass> Options = Skills->GetSubclassOptions();
		if (Options.IsValidIndex(0)) { OptionA = Options[0]; }
		if (Options.IsValidIndex(1)) { OptionB = Options[1]; }
		if (Options.Num() > 2)
		{
			UE_LOG(LogTemp, Warning, TEXT("Subclass choice: the class has %d subclass rows; only the first 2 are shown."), Options.Num());
		}
	}

	FillCard(0, OptionA);
	FillCard(1, OptionB);

	const FText ClassName = GetClassName();
	Btn_Stay->SetButtonText(FText::Format(LOCTEXT("StayLabel", "Stay {0}"), ClassName));
	if (Txt_Title)
	{
		Txt_Title->SetText(FText::Format(LOCTEXT("Title", "Choose your path, {0}"), ClassName));
	}

	Super::NativeOnActivated();
}

bool UPathfinderSubclassChoiceWidget::NativeOnHandleBackAction()
{
	DeactivateWidget(); // close without choosing; the NPC still offers
	return true;
}

UWidget* UPathfinderSubclassChoiceWidget::NativeGetDesiredFocusTarget() const
{
	return (OptionA != ESubclass::None) ? Btn_OptionA.Get() : Btn_Stay.Get();
}

// ---------------------------------------------------------------- Cards

void UPathfinderSubclassChoiceWidget::FillCard(int32 CardIndex, ESubclass Subclass)
{
	const bool bA = (CardIndex == 0);
	UPathfinderButtonBase* Button = bA ? Btn_OptionA.Get() : Btn_OptionB.Get();
	UCommonTextBlock* NameText = bA ? Txt_NameA.Get() : Txt_NameB.Get();
	UCommonTextBlock* DescText = bA ? Txt_DescA.Get() : Txt_DescB.Get();
	UCommonTextBlock* BonusText = bA ? Txt_BonusA.Get() : Txt_BonusB.Get();
	UImage* Icon = bA ? Img_IconA.Get() : Img_IconB.Get();
	UWidget* Card = bA ? Card_A.Get() : Card_B.Get();

	FSubclassDefinition Data;
	const USkillComponent* Skills = GetPlayerSkills();
	const bool bHasData = Subclass != ESubclass::None && Skills && Skills->GetSubclassData(Subclass, Data);

	const ESlateVisibility Shown = bHasData ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
	const ESlateVisibility ShownText = bHasData ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (Card)
	{
		Card->SetVisibility(bHasData ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	Button->SetVisibility(Shown);
	NameText->SetVisibility(ShownText);
	DescText->SetVisibility(ShownText);
	BonusText->SetVisibility(ShownText);
	if (Icon)
	{
		Icon->SetVisibility(bHasData && !Data.Icon.IsNull() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (!bHasData)
	{
		return;
	}

	NameText->SetText(Data.DisplayName);
	DescText->SetText(Data.Description);
	BonusText->SetText(Skills->PassiveCardText(Subclass));
	Button->SetButtonText(FText::Format(LOCTEXT("ChooseLabel", "Become {0}"), Data.DisplayName));
	if (Icon && !Data.Icon.IsNull())
	{
		Icon->SetBrushFromSoftTexture(Data.Icon);
	}
}

FText UPathfinderSubclassChoiceWidget::BuildBonusText(const FSubclassDefinition& Data)
{
	FNumberFormattingOptions NumberFormat;
	NumberFormat.MaximumFractionalDigits = 1;

	TArray<FString> Lines;
	for (const FStatModifier& Modifier : Data.StatModifiers)
	{
		if (FMath::IsNearlyZero(Modifier.BaseValue))
		{
			continue;
		}

		// Percent mode, and fraction stats (Crit Rate, Crit Damage, Cooldown Reduction), show as %.
		const bool bPercent = Modifier.Mode == EModifierMode::Percent || UStatsManagerComponent::IsPercentStat(Modifier.StatType);
		const float Shown = bPercent ? Modifier.BaseValue * 100.f : Modifier.BaseValue;
		const FText StatName = StaticEnum<ECharacterStatType>()->GetDisplayNameTextByValue(static_cast<int64>(Modifier.StatType));

		Lines.Add(FString::Printf(TEXT("%s%s%s %s"),
			Shown >= 0.f ? TEXT("+") : TEXT(""),
			*FText::AsNumber(Shown, &NumberFormat).ToString(),
			bPercent ? TEXT("%") : TEXT(""),
			*StatName.ToString()));
	}
	return FText::FromString(FString::Join(Lines, TEXT("\n")));
}

// ---------------------------------------------------------------- Buttons

void UPathfinderSubclassChoiceWidget::HandleOptionA()
{
	AskConfirm(OptionA);
}

void UPathfinderSubclassChoiceWidget::HandleOptionB()
{
	AskConfirm(OptionB);
}

void UPathfinderSubclassChoiceWidget::HandleStay()
{
	AskConfirm(ESubclass::None);
}

void UPathfinderSubclassChoiceWidget::AskConfirm(ESubclass Subclass)
{
	PendingChoice = Subclass;

	FText Title;
	FText Message;
	FText ConfirmLabel;
	if (Subclass == ESubclass::None)
	{
		Title = FText::Format(LOCTEXT("StayTitle", "Stay {0}?"), GetClassName());
		Message = LOCTEXT("StayMessage", "You won't be offered a subclass again this run.");
		ConfirmLabel = LOCTEXT("StayConfirm", "Stay");
	}
	else
	{
		FSubclassDefinition Data;
		const USkillComponent* Skills = GetPlayerSkills();
		const FText Name = (Skills && Skills->GetSubclassData(Subclass, Data)) ? Data.DisplayName : FText::GetEmpty();
		Title = FText::Format(LOCTEXT("ChooseTitle", "Become {0}?"), Name);
		Message = LOCTEXT("ChooseMessage", "This choice is final for this run.");
		ConfirmLabel = LOCTEXT("ChooseConfirm", "Confirm");
	}

	if (UPathfinderConfirmDialog* Dialog = UPathfinderFrontEndStatics::ShowConfirmDialog(GetOwningPlayer(),
		Title, Message, ConfirmLabel, LOCTEXT("Cancel", "Cancel")))
	{
		Dialog->OnDialogResult.AddDynamic(this, &ThisClass::HandleConfirmResult);
	}
}

void UPathfinderSubclassChoiceWidget::HandleConfirmResult(bool bConfirmed)
{
	if (!bConfirmed)
	{
		return; // back on the choice screen
	}

	USkillComponent* Skills = GetPlayerSkills();
	if (!Skills)
	{
		UE_LOG(LogTemp, Warning, TEXT("Subclass choice: the player has no Skill Component."));
		DeactivateWidget();
		return;
	}

	if (PendingChoice == ESubclass::None)
	{
		Skills->DeclineSubclass();
	}
	else if (!Skills->ChooseSubclass(PendingChoice))
	{
		// ChooseSubclass logged why (already chosen, wrong class...). Close anyway.
		DeactivateWidget();
		return;
	}

	OnChoiceConfirmed(PendingChoice);
	DeactivateWidget(); // closes and releases the pause
}

// ---------------------------------------------------------------- Helpers

USkillComponent* UPathfinderSubclassChoiceWidget::GetPlayerSkills() const
{
	const APawn* Pawn = GetOwningPlayerPawn();
	return Pawn ? Pawn->FindComponentByClass<USkillComponent>() : nullptr;
}

FText UPathfinderSubclassChoiceWidget::GetClassName() const
{
	const USkillComponent* Skills = GetPlayerSkills();
	const ECharacterClass Class = Skills ? Skills->GetCurrentClass() : ECharacterClass::None;
	return UPathfinderClassNameLibrary::GetClassDisplayName(Class);
}

#undef LOCTEXT_NAMESPACE
