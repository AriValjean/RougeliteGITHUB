// BossGate.h
// Locks the player in: open and invisible until the player enters the arena, then a wall until the room is cleared.
// Place it across the way in, behind the Arena Trigger (seen from the arena) with a few meters between them, so nobody
// stands inside it when it closes. The Room Director in the same level tells it when.
// Blueprint child: looks and sound in On Gate Closed and On Gate Opened.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BossGate.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API ABossGate : public AActor
{
	GENERATED_BODY()

public:
	ABossGate();

	UFUNCTION(BlueprintPure, Category = "Boss Gate")
	bool IsClosed() const { return bClosed; }

	UFUNCTION(BlueprintCallable, Category = "Boss Gate")
	void SetClosed(bool bNewClosed);

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Boss Gate")
	void OnGateClosed();

	UFUNCTION(BlueprintImplementableEvent, Category = "Boss Gate")
	void OnGateOpened();

	/** The wall. Stops characters, not the camera or shots. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss Gate")
	TObjectPtr<UBoxComponent> Blocker;

	/** What the player sees. Hidden while the gate is open. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss Gate")
	TObjectPtr<UStaticMeshComponent> Wall;

private:
	UFUNCTION()
	void HandleArenaEntered();

	UFUNCTION()
	void HandleRoomCleared();

	void Apply();

	bool bClosed = false;
};
