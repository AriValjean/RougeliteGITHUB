// KnockdownComponent.h
// Puts the player on the ground: they fall, lie there and get up. Until they stand they can't move, attack, dash or use
// skills, and nothing can hurt them until just after they are back on their feet.
//
// Add it to BP_PlayerCharacter and pick the three animations. Boss moves use it through Knockdown Time in DT_BossMovesCPP;
// anything else can call Knock Down.
//
// The controls always come back: everything this takes away is given back in one place (Release), which runs when the time
// is up, on death, and when the component goes away. No animation or event has to finish for that.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KnockdownComponent.generated.h"

class ACharacter;
class APlayerController;
class UAnimInstance;
class UAnimSequenceBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKnockedDownSignature, float, Seconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStoodUpSignature);

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent, DisplayName = "Knockdown"))
class PATHFINDEROTHEREARTH_API UKnockdownComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKnockdownComponent();

	/** The Knockdown component on this actor, or None. */
	UFUNCTION(BlueprintPure, Category = "Knockdown")
	static UKnockdownComponent* FindKnockdown(const AActor* Actor);

	/** Knocks the owner down. Seconds = from the hit until they can act again, falling and getting up included. False if dead or already down. */
	UFUNCTION(BlueprintCallable, Category = "Knockdown")
	bool KnockDown(float Seconds);

	/** On the ground, or still falling or getting up. */
	UFUNCTION(BlueprintPure, Category = "Knockdown")
	bool IsKnockedDown() const { return bDown; }

	UPROPERTY(BlueprintAssignable, Category = "Knockdown")
	FOnKnockedDownSignature OnKnockedDown;

	/** The player can act again. */
	UPROPERTY(BlueprintAssignable, Category = "Knockdown")
	FOnStoodUpSignature OnStoodUp;

	// ---------- Settings ----------

	/** Falling onto the back. Plays once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockdown")
	TObjectPtr<UAnimSequenceBase> FallAnimation;

	/** Lying on the ground. Loops. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockdown")
	TObjectPtr<UAnimSequenceBase> GroundAnimation;

	/** Getting up. Its speed is matched to Get Up Time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockdown")
	TObjectPtr<UAnimSequenceBase> GetUpAnimation;

	/** Whole body animation slot of the character's Animation Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockdown")
	FName AnimationSlot = TEXT("DefaultSlot");

	/** The last part of the knockdown: getting back on their feet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockdown", meta = (ClampMin = "0.1", Units = "s"))
	float GetUpTime = 0.9f;

	/** Still can't be hurt for this long after standing up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockdown", meta = (ClampMin = "0.0", Units = "s"))
	float SafeTime = 0.5f;

	/** No knockdown lasts longer than this, whatever a table says. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockdown", meta = (ClampMin = "0.5", Units = "s"))
	float LongestKnockdown = 5.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	enum class EPart : uint8 { None, Fall, Ground, GetUp };

	UFUNCTION()
	void HandleDeath(AActor* Killer);

	/** Gives back everything the knockdown took away. Safe to call at any time. */
	void Release();
	void EndSafety();
	void PlayPart(EPart NewPart, UAnimSequenceBase* Animation, float Seconds, bool bLoop);
	UAnimInstance* GetAnimInstance() const;
	double Now() const;

	bool bDown = false;
	bool bSafe = false;
	EPart Part = EPart::None;
	double StartTime = 0.0;
	double EndTime = 0.0;
	double SafeUntil = 0.0;

	/** What was changed, so exactly that is given back. */
	TWeakObjectPtr<APlayerController> LockedController;
	bool bSavedControllerYaw = false;
	bool bSavedDesiredRotation = false;
};
