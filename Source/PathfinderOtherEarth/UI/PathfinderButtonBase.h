// Base for every menu button. Child Widget Blueprints need a Common Text named Txt_Label;
// set Button Text per instance in the Details panel or with Set Button Text.

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "PathfinderButtonBase.generated.h"

class UCommonTextBlock;

UCLASS(Abstract)
class PATHFINDEROTHEREARTH_API UPathfinderButtonBase : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|UI")
	void SetButtonText(const FText& InText);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI")
	FText GetButtonText() const { return ButtonText; }

protected:
	virtual void NativePreConstruct() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button", meta = (ExposeOnSpawn = true))
	FText ButtonText = NSLOCTEXT("Pathfinder", "DefaultButtonText", "Button");

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_Label;

private:
	void RefreshLabel();
};
