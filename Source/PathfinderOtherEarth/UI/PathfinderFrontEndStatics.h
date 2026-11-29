// Front-end helpers for menus: save check, new game, level travel, quit, confirm popups.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PathfinderFrontEndStatics.generated.h"

class APlayerController;
class UPathfinderConfirmDialog;

UCLASS()
class PATHFINDEROTHEREARTH_API UPathfinderFrontEndStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** True if a save file exists (decides whether Continue is shown). */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Front End", meta = (WorldContext = "WorldContextObject"))
	static bool HasSaveGame(const UObject* WorldContextObject);

	/** Wipes all permanent progress (Meta → Reset All Progress) and opens the Camp level. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Front End", meta = (WorldContext = "WorldContextObject"))
	static void StartNewGame(const UObject* WorldContextObject);

	/** Opens the Camp level set in Project Settings → Pathfinder UI. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Front End", meta = (WorldContext = "WorldContextObject"))
	static void OpenCampLevel(const UObject* WorldContextObject);

	/** Opens the Main Menu level set in Project Settings → Pathfinder UI. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Front End", meta = (WorldContext = "WorldContextObject"))
	static void OpenMainMenuLevel(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Front End", meta = (WorldContext = "WorldContextObject"))
	static void QuitToDesktop(const UObject* WorldContextObject, APlayerController* PlayerController);

	/** Opens a Yes/No popup on the Modal layer. Bind On Dialog Result on the returned dialog. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Front End")
	static UPathfinderConfirmDialog* ShowConfirmDialog(APlayerController* PlayerController, FText Title, FText Message,
		FText ConfirmLabel, FText CancelLabel);
};
