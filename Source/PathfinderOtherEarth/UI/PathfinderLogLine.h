// PathfinderLogLine.h
// Base class for W_LogLine: one line of the message log, "You obtained <item name>".
// It stays for Hold Time, fades out over Fade Time and removes itself. Its clock stops while the game is paused.
//
// Widgets in the Blueprint (names must match):
//   PrefixText (Common Text) : "You obtained"
//   NameText   (Common Text) : item name in its rarity color, with "x3" behind it when there are several

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Engine/TimerHandle.h"
#include "PathfinderLogLine.generated.h"

class UCommonTextBlock;

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderLogLine : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** Key identifies the item, so picking up more of it raises the count instead of adding a line. */
	void SetLine(FName InKey, const FText& InPrefix, const FText& InName, const FLinearColor& InNameColor, int32 InCount);

	/** More of the same item: raises the count and starts the hold time again. */
	void AddCount(int32 InCount);

	FName GetKey() const { return Key; }

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Seconds the line stays fully visible. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Log Line", meta = (ClampMin = "0.1"))
	float HoldTime = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Log Line", meta = (ClampMin = "0.01"))
	float FadeTime = 0.6f;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> PrefixText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> NameText;

private:
	void Apply();
	void StartHold();
	void StartFade();
	void StepFade();

	FName Key;
	FText Prefix;
	FText ItemName;
	FLinearColor NameColor = FLinearColor::White;
	int32 Count = 1;
	bool bHasLine = false;

	FTimerHandle Timer;
	float FadeLeft = 0.f;
};
