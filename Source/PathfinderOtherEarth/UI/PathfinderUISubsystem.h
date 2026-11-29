// One per local player. Creates the primary layout in each level and owns menu pausing
// (several menus can ask for pause; the game unpauses when the last one closes).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "GameplayTagContainer.h"
#include "PathfinderUISubsystem.generated.h"

class APlayerController;
class UCommonActivatableWidget;
class UPathfinderPrimaryLayout;

UCLASS()
class PATHFINDEROTHEREARTH_API UPathfinderUISubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/** Call from the player controller's BeginPlay. Creates the layout for this level (once) and applies saved audio settings. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|UI")
	UPathfinderPrimaryLayout* InitializeLayout(APlayerController* PlayerController);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI")
	UPathfinderPrimaryLayout* GetLayout() const { return Layout.Get(); }

	/** Push a menu onto a layer of the layout. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|UI", meta = (DeterminesOutputType = "WidgetClass"))
	UCommonActivatableWidget* PushWidgetToLayer(UPARAM(meta = (Categories = "UI.Layer")) FGameplayTag LayerTag,
		TSubclassOf<UCommonActivatableWidget> WidgetClass);

	/** True if a CommonUI menu (pause, options, summary, popup) is open. */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI")
	bool IsAnyMenuOpen() const;

	void AddPauseRequest();
	void RemovePauseRequest();

	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI")
	bool IsPausedByMenu() const { return PauseRequests > 0; }

private:
	void ApplyPause();

	// Weak: the layout belongs to the level's world, the subsystem outlives level travel.
	TWeakObjectPtr<UPathfinderPrimaryLayout> Layout;

	int32 PauseRequests = 0;
};
