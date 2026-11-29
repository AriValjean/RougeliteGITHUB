// Main menu screen (Menu layer of L_MainMenu). Child Widget Blueprint needs four WBP_MenuButton named
// Btn_Continue, Btn_NewGame, Btn_Options, Btn_Quit. Continue hides itself when there is no save.

#pragma once

#include "CoreMinimal.h"
#include "UI/PathfinderActivatableWidget.h"
#include "PathfinderMainMenuWidget.generated.h"

class UCommonActivatableWidget;
class UPathfinderButtonBase;

UCLASS(Abstract)
class PATHFINDEROTHEREARTH_API UPathfinderMainMenuWidget : public UPathfinderActivatableWidget
{
	GENERATED_BODY()

public:
	UPathfinderMainMenuWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	/** Options screen pushed on the Menu layer. Leave empty until the options screen exists. */
	UPROPERTY(EditDefaultsOnly, Category = "Main Menu")
	TSubclassOf<UCommonActivatableWidget> OptionsScreenClass;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_Continue;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_NewGame;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_Options;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_Quit;

private:
	void HandleContinue();
	void HandleNewGame();
	void HandleOptions();
	void HandleQuit();

	UFUNCTION()
	void HandleNewGameConfirmed(bool bConfirmed);

	UFUNCTION()
	void HandleQuitConfirmed(bool bConfirmed);

	bool bHasSave = false;
};
