// RunSummaryWidget.h
// The run-end screen: Defeated or Victory, the run's numbers on the left, class, killer and items on the right.
// One button, Continue (mouse, Enter, Space or gamepad A). Pauses the game, which stays visible behind it.
//
// The look is built in C++. To design your own: make a Widget Blueprint with this parent class, fill it from Get Summary in the
// On Summary Ready event, call Continue from your button, and pick it in
// Project Settings > Game > Room Flow > Run End Screen > Run Summary Widget Class.
// Console: Run.ShowSummary [Won] opens it with sample numbers.

#pragma once

#include "CoreMinimal.h"
#include "RoomFlow/RunSummarySubsystem.h"
#include "UI/PathfinderActivatableWidget.h"
#include "RunSummaryWidget.generated.h"

class UButton;
class UVerticalBox;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderRunSummaryWidget : public UPathfinderActivatableWidget
{
	GENERATED_BODY()

public:
	UPathfinderRunSummaryWidget(const FObjectInitializer& ObjectInitializer);

	void ShowSummary(const FRunSummary& InSummary, FSimpleDelegate InOnContinue);

	UFUNCTION(BlueprintPure, Category = "Run Summary")
	const FRunSummary& GetSummary() const { return Summary; }

	/** Goes to camp. Does nothing in the first moment (Run Summary Continue Delay), and only works once. */
	UFUNCTION(BlueprintCallable, Category = "Run Summary")
	void Continue();

	UFUNCTION(BlueprintPure, Category = "Run Summary")
	bool CanContinue() const;

	/** 65 -> "1:05", 3723 -> "1:02:03". */
	UFUNCTION(BlueprintPure, Category = "Run Summary")
	static FText FormatRunTime(float Seconds);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual bool NativeOnHandleBackAction() override { return true; } // Escape does nothing here
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** The numbers are known: fill your own layout here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Run Summary")
	void OnSummaryReady();

private:
	void FillDefaultLayout();

	UFUNCTION()
	void HandleContinueClicked() { Continue(); }

	FRunSummary Summary;
	FSimpleDelegate OnContinue;

	/** Real time: the game is paused. */
	double OpenedAt = 0.0;

	/** Only with the built-in look. */
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Page;
	UPROPERTY(Transient)
	TObjectPtr<UButton> ContinueButton;
};
