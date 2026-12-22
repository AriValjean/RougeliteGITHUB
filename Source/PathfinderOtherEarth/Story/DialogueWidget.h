// DialogueWidget.h
// The conversation screen, and the "!" above NPCs.
//
// Layout rule: the PLAYER's portrait is on the left with the dialogue box to its right; an NPC's portrait is on the right
// with the dialogue box to its left. Only the portrait of whoever is speaking is shown.
//
// The look is built in C++. To design your own: make a Widget Blueprint with this parent class, put
// [Panel_Player] [dialogue box (Fill)] [Panel_NPC] in a Horizontal Box, use the widget names below, and pick it in
// Project Settings > Game > Story > Dialogue Widget Class.

#pragma once

#include "CoreMinimal.h"
#include "Story/StoryTypes.h"
#include "UI/PathfinderActivatableWidget.h"
#include "Blueprint/UserWidget.h"
#include "DialogueWidget.generated.h"

class UAudioComponent;
class UImage;
class URichTextBlock;
class UTextBlock;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderDialogueWidget : public UPathfinderActivatableWidget
{
	GENERATED_BODY()

public:
	UPathfinderDialogueWidget(const FObjectInitializer& ObjectInitializer);

	/** Shows this conversation from its first line. */
	void Play(const FDialogueConversationRow& Conversation);

	/** Finishes the current line if it's still typing, otherwise goes to the next one (or closes after the last). */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void Advance();

	/** Closes the conversation now. It counts as heard. */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void Skip();

	bool IsTyping() const { return RevealedLength < FullLine.Len(); }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnDeactivated() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual bool NativeOnHandleBackAction() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** For animations and sounds in a Blueprint child. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dialogue")
	void OnLineStarted(bool bPlayerSpeaking);

	/** Everything on the player's side (left): shown only while the player speaks. */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel_Player;

	/** Everything on the NPC's side (right): shown only while the NPC speaks. */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel_NPC;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Player;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_NPC;

	/** Stand-ins (first letter of the name) shown while a speaker has no portrait. */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_PlayerLetter;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_NPCLetter;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Name;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Title;

	/** Rich text, so the part that isn't typed yet can be invisible: words never jump to the next line while typing. */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<URichTextBlock> Txt_Line;

	/** Shown when the line is complete. */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Icon_Continue;

private:
	void BuildDefaultLayout();
	UWidget* BuildPortrait(TObjectPtr<UImage>& OutImage, TObjectPtr<UTextBlock>& OutLetter);
	void SetUpLineStyles();
	void ShowLine(int32 Index);
	void ShowRevealed();

	TArray<FDialogueLine> Lines;
	FName NPCId;
	int32 LineIndex = INDEX_NONE;

	FString FullLine;
	int32 RevealedLength = 0;
	float RevealProgress = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Voice;

	/** Portraits of this conversation, loaded when it starts so no line has to wait. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> LoadedAssets;
};

/** The "!" above an NPC with something new to say. */
UCLASS()
class PATHFINDEROTHEREARTH_API UPathfinderDialogueMarker : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	float Time = 0.f;
};
