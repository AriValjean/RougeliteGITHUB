// Yes/No popup on the Modal layer. Open it with Pathfinder Front End → Show Confirm Dialog,
// then bind On Dialog Result. Escape / gamepad B counts as Cancel.
// Child Widget Blueprint needs: Txt_Title, Txt_Message (Common Text), Btn_Confirm, Btn_Cancel (WBP_MenuButton).

#pragma once

#include "CoreMinimal.h"
#include "UI/PathfinderActivatableWidget.h"
#include "PathfinderConfirmDialog.generated.h"

class UCommonTextBlock;
class UPathfinderButtonBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConfirmDialogResult, bool, bConfirmed);

UCLASS(Abstract)
class PATHFINDEROTHEREARTH_API UPathfinderConfirmDialog : public UPathfinderActivatableWidget
{
	GENERATED_BODY()

public:
	UPathfinderConfirmDialog(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Pathfinder|UI")
	void SetupDialog(const FText& Title, const FText& Message, const FText& ConfirmLabel, const FText& CancelLabel);

	/**
	 * Fires once, when the player picks Confirm (true) or Cancel / Back (false). The dialog then closes itself.
	 * Listeners are cleared when the dialog opens and after it answers (the widget instance is reused), so bind
	 * again every time you open one.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Pathfinder|UI")
	FOnConfirmDialogResult OnDialogResult;

protected:
	virtual void NativeOnInitialized() override;
	virtual bool NativeOnHandleBackAction() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Txt_Title;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Txt_Message;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_Confirm;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPathfinderButtonBase> Btn_Cancel;

private:
	void HandleConfirmClicked();
	void HandleCancelClicked();
	void CloseWithResult(bool bConfirmed);

	bool bResultSent = false;
};
