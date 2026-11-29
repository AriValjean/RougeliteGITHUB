// In-run / camp pause menu (GameMenu layer). Pauses the game while open; Escape / gamepad B = Resume.
// Child Widget Blueprint needs five WBP_MenuButton: Btn_Resume, Btn_Options, Btn_AbandonRun, Btn_MainMenu, Btn_Quit.
// During a run Abandon Run shows and Main Menu hides (abandon first, then leave from camp).

#pragma once

#include "CoreMinimal.h"
#include "UI/PathfinderActivatableWidget.h"
#include "PathfinderPauseMenuWidget.generated.h"

class UCommonActivatableWidget;
class UPathfinderButtonBase;

UCLASS(Abstract)
class PATHFINDEROTHEREARTH_API UPathfinderPauseMenuWidget : public UPathfinderActivatableWidget
{
	GENERATED_BODY()

public:
	UPathfinderPauseMenuWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual bool NativeOnHandleBackAction() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	/**
	 * Called after the player confirms Abandon Run (menu already closed, game unpaused).
	 * Implement in the Widget Blueprint: end the run the same way death does.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Pause Menu")
	void OnAbandonRunConfirmed();

	/** Options screen pushed on the Menu layer. Leave empty until the options screen exists. */
	UPROPERTY(EditDefaultsOnly, Category = "Pause Menu")
	TSubclassOf<UCommonActivatableWidget> OptionsScreenClass;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_Resume;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_Options;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_AbandonRun;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_MainMenu;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_Quit;

private:
	void HandleResume();
	void HandleOptions();
	void HandleAbandonRun();
	void HandleMainMenu();
	void HandleQuit();

	UFUNCTION()
	void HandleAbandonConfirmed(bool bConfirmed);

	UFUNCTION()
	void HandleQuitConfirmed(bool bConfirmed);

	bool IsRunActive() const;

	bool bInRun = false;
};
