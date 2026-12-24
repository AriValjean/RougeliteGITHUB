// PathfinderMessageLog.h
// Base class for w_messageLog: "You obtained <item name>" lines on the combat HUD.
// Listens by itself for accessories (chests, shop, debug commands), materials, lore items and meta currency (Memoria).
// Gold never shows a line: it has its own counter on the HUD (every currency with Resets on Run End is skipped).
// Accessories restored when a room loads don't show a line (Accessory Manager → Restore Accessory).
//
// Widgets in the Blueprint (names must match):
//   LogBox (Vertical Box) : the lines, newest at the bottom
//
// Class Defaults: set Line Class to W_LogLine.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Items/ItemDefinition.h"
#include "PathfinderMessageLog.generated.h"

class APawn;
class UAccessoryManagerComponent;
class UInventoryManagerComponent;
class UPathfinderLogLine;
class UVerticalBox;

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderMessageLog : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UPathfinderMessageLog(const FObjectInitializer& ObjectInitializer);

	/** For anything the log doesn't listen to yet. Key identifies the item: the same key again raises the count on its line. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Message Log")
	void AddObtainedLine(FName Key, const FText& ItemName, FLinearColor NameColor, int32 Count = 1);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** W_LogLine. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Message Log")
	TSubclassOf<UPathfinderLogLine> LineClass;

	/** The oldest line is removed when there would be more. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Message Log", meta = (ClampMin = "1"))
	int32 MaxLines = 6;

	/** Space above each line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Message Log")
	float LineSpacing = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Message Log")
	FText ObtainedText;

	/** Lore items have no rarity, so they get their own name color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Message Log")
	FLinearColor LoreNameColor;

	/** Memoria. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Message Log")
	FLinearColor CurrencyNameColor;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> LogBox;

private:
	/** Listens to this pawn's inventory and accessories, and stops listening to the previous pawn. Null = only stop. */
	void ListenToPawn(const APawn* Pawn);

	UFUNCTION()
	void NativeHandlePawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void NativeHandleAccessory(FName AccessoryID);

	UFUNCTION()
	void NativeHandleMaterial(TSubclassOf<UItemDefinition> ItemDefinition, int32 Count);

	UFUNCTION()
	void NativeHandleLore(FName LoreId);

	UFUNCTION()
	void NativeHandleCurrency(FName CurrencyId, int32 Amount);

	TWeakObjectPtr<UInventoryManagerComponent> ListenedInventory;
	TWeakObjectPtr<UAccessoryManagerComponent> ListenedAccessories;
};
