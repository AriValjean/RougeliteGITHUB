// PathfinderSubclassChoiceWidget.h
// Stage 3 subclass choice (Menu layer). Opened by BP_SubclassNPC.
// Shows the current class's subclasses from DT_SubclassesCPP (usually 2) plus a "Stay <Class>" button.
// Every pick asks for confirmation (it's final for the run), then calls the player's Skill Component
// (Choose Subclass / Decline Subclass) and closes. Escape / gamepad B closes without choosing
// (talk to the NPC again to reopen).
//
// Child Widget Blueprint (WBP_SubclassChoice) needs:
//   Btn_OptionA, Btn_OptionB, Btn_Stay       (WBP_MenuButton)
//   Txt_NameA, Txt_DescA, Txt_BonusA         (Common Text)
//   Txt_NameB, Txt_DescB, Txt_BonusB         (Common Text)
// Optional: Card_A, Card_B (the box holding each card, hidden if that option doesn't exist),
//           Img_IconA, Img_IconB (Image), Txt_Title (Common Text)
//
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderSubclassChoiceWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/PathfinderActivatableWidget.h"
#include "Items/PathfinderTypes.h"
#include "Skills/SubclassTypes.h"     // FSubclassDefinition (used in a UFUNCTION)
#include "PathfinderSubclassChoiceWidget.generated.h"

class UCommonTextBlock;
class UImage;
class UPathfinderButtonBase;
class USkillComponent;

UCLASS(Abstract)
class PATHFINDEROTHEREARTH_API UPathfinderSubclassChoiceWidget : public UPathfinderActivatableWidget
{
	GENERATED_BODY()

public:
	UPathfinderSubclassChoiceWidget(const FObjectInitializer& ObjectInitializer);

	/** "+10% Movement Speed" lines for a subclass's stat bonus. Also handy for tooltips. */
	UFUNCTION(BlueprintPure, Category = "Subclass")
	static FText BuildBonusText(const FSubclassDefinition& Data);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual bool NativeOnHandleBackAction() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	/** Called after the player confirmed a pick (Subclass) or Stay (None), just before the screen closes. Optional (sound, FX). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Subclass")
	void OnChoiceConfirmed(ESubclass ChosenSubclass);

	// ---- Card A ----
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_OptionA;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Txt_NameA;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Txt_DescA;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Txt_BonusA;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_IconA;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Card_A;

	// ---- Card B ----
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_OptionB;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Txt_NameB;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Txt_DescB;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Txt_BonusB;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_IconB;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Card_B;

	// ---- Shared ----
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_Stay;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_Title;

private:
	void HandleOptionA();
	void HandleOptionB();
	void HandleStay();

	/** Opens the "final for this run" confirm dialog for Subclass (None = Stay). */
	void AskConfirm(ESubclass Subclass);

	UFUNCTION()
	void HandleConfirmResult(bool bConfirmed);

	/** Fills one card (or hides it when there's no option for it). */
	void FillCard(int32 CardIndex, ESubclass Subclass);

	USkillComponent* GetPlayerSkills() const;
	FText GetClassName() const;

	/** Subclass shown on card A / B (None = card hidden). */
	ESubclass OptionA = ESubclass::None;
	ESubclass OptionB = ESubclass::None;

	/** What the open confirm dialog is about (None = Stay). */
	ESubclass PendingChoice = ESubclass::None;
};
