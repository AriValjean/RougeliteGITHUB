// RoomPortal.h
// Exit portal placed in each room level (one to three, each with its own Portal Index: 0 = A, 1 = B, 2 = C).
// Hidden and non-interactable until the room is cleared. Then it takes its option from the
// Room Flow Subsystem (the one with its Portal Index) and shows itself. If there is no option for its
// index, it stays hidden.
// A portal without an Exit Symbol (same Portal Index) in its room puts one above itself.
//
// The Blueprint child (BP_BasePortal) implements InteractableInterface and handles visuals,
// sound and Save Run State, then calls Use Portal to travel.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "RoomPortal.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API ARoomPortal : public AActor
{
	GENERATED_BODY()

public:
	ARoomPortal();

	/** Travels to this portal's room. Returns false if the portal isn't active (or was already used).
	 *  Save run state BEFORE calling this. */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	bool UsePortal();

	/** True once the room is cleared and this portal has an option. Use for Is Available. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	bool IsPortalActive() const { return bPortalActive; }

	/** The option this portal leads to (room, type, advances stage, ends run). */
	UFUNCTION(BlueprintPure, Category = "Portal")
	const FPortalOption& GetPortalOption() const { return PortalOption; }

	/** Prompt text for the interaction widget, e.g. "Combat", "Shop", "Boss", "Next Stage", "Return to Camp". */
	UFUNCTION(BlueprintPure, Category = "Portal")
	FText GetPromptText() const;

	/** The same text for any option. Exit symbols use it too. */
	static FText GetOptionName(const FPortalOption& Option);

	int32 GetPortalIndex() const { return PortalIndex; }
	bool StartsRun() const { return bStartsRun; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Camp portal: visible from the start (no Room Director needed), prompt "Start Run",
	 *  and using it starts a new run at the Starting World's first Start room. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Portal")
	bool bStartsRun = false;

	/** 0 = exit A (always a fight; in the cave the lower one), 1 = exit B, 2 = exit C. Each portal of a room needs its own.
	 *  Which one is the cave mouth: Cave Portal Index in DT_RoomsCPP. Ignored when Starts Run is ticked. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Portal", meta = (ClampMin = "0"))
	int32 PortalIndex = 0;

	/** Called when this portal appears. Use it for the label, icon, VFX and sound. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Portal")
	void OnPortalActivated(const FPortalOption& Option);

private:
	UFUNCTION()
	void HandlePortalsReady(const TArray<FPortalOption>& Options);

	void SetPortalVisible(bool bVisible);
	void AddSymbolIfMissing();
	URoomFlowSubsystem* GetRoomFlow() const;

	UPROPERTY(VisibleInstanceOnly, Category = "Portal")
	FPortalOption PortalOption;

	UPROPERTY(VisibleInstanceOnly, Category = "Portal")
	bool bPortalActive = false;
};
