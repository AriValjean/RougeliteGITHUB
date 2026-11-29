#include "UI/PathfinderConfirmDialog.h"

#include "CommonTextBlock.h"
#include "UI/PathfinderButtonBase.h"

UPathfinderConfirmDialog::UPathfinderConfirmDialog(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InputConfig = EPathfinderWidgetInputMode::Menu;
	bIsBackHandler = true; // Escape / gamepad B = Cancel
}

void UPathfinderConfirmDialog::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Btn_Confirm->OnClicked().AddUObject(this, &ThisClass::HandleConfirmClicked);
	Btn_Cancel->OnClicked().AddUObject(this, &ThisClass::HandleCancelClicked);
}

void UPathfinderConfirmDialog::SetupDialog(const FText& Title, const FText& Message, const FText& ConfirmLabel, const FText& CancelLabel)
{
	bResultSent = false;
	Txt_Title->SetText(Title);
	Txt_Message->SetText(Message);
	Btn_Confirm->SetButtonText(ConfirmLabel);
	Btn_Cancel->SetButtonText(CancelLabel);
}

bool UPathfinderConfirmDialog::NativeOnHandleBackAction()
{
	CloseWithResult(false);
	return true;
}

UWidget* UPathfinderConfirmDialog::NativeGetDesiredFocusTarget() const
{
	// Cancel is the safe default for destructive choices (New Game, Abandon Run).
	return Btn_Cancel;
}

void UPathfinderConfirmDialog::HandleConfirmClicked() { CloseWithResult(true); }
void UPathfinderConfirmDialog::HandleCancelClicked()  { CloseWithResult(false); }

void UPathfinderConfirmDialog::CloseWithResult(bool bConfirmed)
{
	if (bResultSent)
	{
		return;
	}
	bResultSent = true;

	OnDialogResult.Broadcast(bConfirmed);
	DeactivateWidget(); // removes it from the Modal stack
}
