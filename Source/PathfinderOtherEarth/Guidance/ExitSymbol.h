// ExitSymbol.h
// The floating symbol above an exit. Place one over each DOORWAY of a room (about 7 m up), not over the portal: portals sit at
// the end of bending passages, where nobody in the arena can see them. Turn it so its arrow points out of the arena.
//
// Hidden until the room is cleared. Then it shows what the portal with the same Portal Index leads to, lights up the exit, and
// shows the room's name when the player walks up. Exits the run doesn't offer stay dark.
// Portals without a symbol in their room put one above themselves, so older rooms work too.
//
// Also used for the merchant: set Fixed Symbol, and it is always on (and never on the compass).
// Trees and rocks can hide it on purpose: the compass still shows the way.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "Guidance/GuidanceTypes.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "ExitSymbol.generated.h"

class ARoomPortal;
class UArrowComponent;
class UImage;
class UPointLightComponent;
class UTextBlock;
class UTexture2D;
class UWidgetComponent;

/** What the symbol actor draws: a picture with a name under it. Built in C++. */
UCLASS()
class PATHFINDEROTHEREARTH_API UExitSymbolWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetSymbol(UTexture2D* Icon, const FText& Name, const FLinearColor& Color);
	void SetNameVisible(bool bVisible);

	/** Pixels of the picture, and of the whole widget. */
	static constexpr float IconPixels = 192.f;
	static constexpr float WidthPixels = 960.f;
	static constexpr float HeightPixels = 288.f;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	/** Makes the picture and the text, once. */
	void Build();

	UPROPERTY(Transient)
	TObjectPtr<UImage> IconImage;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;
};

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API AExitSymbol : public AActor
{
	GENERATED_BODY()

public:
	AExitSymbol();

	/** The same number as the portal this doorway leads to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit Symbol", meta = (ClampMin = "0", EditCondition = "FixedSymbol == EGuideSymbol::None"))
	int32 PortalIndex = 0;

	/** Not an exit: always shows this symbol (the merchant). None = an exit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit Symbol")
	EGuideSymbol FixedSymbol = EGuideSymbol::None;

	/** Name under a Fixed Symbol. Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit Symbol", meta = (EditCondition = "FixedSymbol != EGuideSymbol::None"))
	FText FixedName;

	/** True for an exit the player can take now. */
	UFUNCTION(BlueprintPure, Category = "Exit Symbol")
	bool IsOpenExit() const { return bLit && FixedSymbol == EGuideSymbol::None; }

	UFUNCTION(BlueprintPure, Category = "Exit Symbol")
	EGuideSymbol GetSymbol() const { return Symbol; }

	/** The picture it shows. The compass uses the same one. */
	UFUNCTION(BlueprintPure, Category = "Exit Symbol")
	UTexture2D* GetIcon() const { return Icon; }

	/** Where the compass should point: the doorway, or the portal once the player is in the passage behind it. */
	FVector GetGuideLocation(const FVector& PlayerLocation) const;

	/** The symbol for a portal's option. */
	static EGuideSymbol GetSymbolFor(const FPortalOption& Option);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** The exit just opened. For effects in a Blueprint child. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Exit Symbol")
	void OnLit(EGuideSymbol NewSymbol);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Exit Symbol")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Exit Symbol")
	TObjectPtr<UWidgetComponent> Board;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Exit Symbol")
	TObjectPtr<UPointLightComponent> Glow;

#if WITH_EDITORONLY_DATA
	/** Must point out of the arena, along the passage. */
	UPROPERTY()
	TObjectPtr<UArrowComponent> Arrow;
#endif

private:
	UFUNCTION()
	void HandlePortalsReady(const TArray<FPortalOption>& Options);

	void Light(EGuideSymbol NewSymbol, UTexture2D* NewIcon, const FText& Name);

	FGuidanceRow Numbers;
	EGuideSymbol Symbol = EGuideSymbol::None;
	bool bLit = false;
	bool bNameVisible = false;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Icon;

	TWeakObjectPtr<const ARoomPortal> Portal;
};
