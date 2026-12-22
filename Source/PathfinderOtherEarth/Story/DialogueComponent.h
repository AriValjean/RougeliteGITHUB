// DialogueComponent.h
// Makes an actor able to talk. Add it to an NPC Blueprint and pick who it is (Speaker).
// The player's Interaction Manager does the rest: Interact plays the conversation first, then the NPC's own Event Interact
// runs (its menu opens). With nothing new to say, Event Interact runs right away.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DialogueComponent.generated.h"

class UWidgetComponent;

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UDialogueComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Starts a conversation if there is one. OnDone runs after it closed. False = nothing to say. */
	bool TryTalk(AActor* Interactor, FSimpleDelegate OnDone);

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool HasSomethingNew() const;

	bool ShouldInteractAfterTalking() const { return bInteractAfterTalking; }

	/** Who this is: a row in DT_DialogueSpeakersCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (GetOptions = "GetSpeakerOptions"))
	FName Speaker;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** With nothing new to say, play random small talk instead of going straight to the menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	bool bSmallTalkWhenNothingNew = false;

	/** After talking, do what Interact normally does (open the menu). Untick for NPCs that only talk. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	bool bInteractAfterTalking = true;

	/** Show "!" above the NPC when they have something new to say. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Marker")
	bool bShowMarker = true;

	/** Where the "!" floats, measured from the actor's origin (a character's origin is at its waist). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Marker", meta = (EditCondition = "bShowMarker", Units = "cm"))
	float MarkerHeight = 130.f;

	/** The "!" disappears beyond this distance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Marker", meta = (EditCondition = "bShowMarker", ClampMin = "0.0", Units = "cm"))
	float MarkerDistance = 3000.f;

private:
	void RefreshMarker();

	UFUNCTION()
	void HandleDialogueEvent(FName ConversationId, FName NPC);

	UFUNCTION()
	static TArray<FName> GetSpeakerOptions();

	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> Marker;

	FTimerHandle RefreshTimer;
};
