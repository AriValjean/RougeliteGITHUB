// PathfinderStatRow.h
// Base class for W_StatRow: one "label ........ value" line (tooltips, details panels, the stats tab).
// Widgets in the Blueprint (names must match): LabelText and ValueText (both Common Text).
// Format the value with the Format nodes (whole numbers) before passing it in.
//
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderStatRow.h

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PathfinderStatRow.generated.h"

class UCommonTextBlock;

/** One stat line, e.g. Label "Crit chance", Value "12%". */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FPathfinderStatLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	FText Value;
};

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderStatRow : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Stat Row")
	void SetStat(const FPathfinderStatLine& InLine);

protected:
	virtual void NativePreConstruct() override;

	/** Editable per instance for a Designer preview. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat Row")
	FPathfinderStatLine Line;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> LabelText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> ValueText;

private:
	void Refresh();
};
