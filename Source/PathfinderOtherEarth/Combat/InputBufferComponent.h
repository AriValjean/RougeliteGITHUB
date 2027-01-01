// InputBufferComponent.h
// "Input Buffer" component for the player. Remembers an attack / dash press for a short time when it can't
// happen yet (mid-dash, staggered, mid-swing...) and performs it the first frame it is allowed, so presses
// made slightly early are never lost. Standard in action games (Devil May Cry, Hades, Monster Hunter).
//
// How to use:
//   1. Add the Input Buffer component to BP_PlayerCharacter.
//   2. Input events call Request Action instead of starting the attack / dash themselves:
//        IA_Fire_Ranged -> Request Action (Ranged Attack)
//        IA_Fire_Melee  -> Request Action (Melee Attack)
//        IA_Dash        -> Request Action (Dash)
//      Request Action does it right away when allowed, otherwise buffers it for Buffer Window seconds.
//      Dash takes priority over skills, then attacks. Equal priorities use the newest press.
//   3. The character implements the Buffered Action Handler interface (Class Settings > Interfaces):
//        Can Start Buffered Action (function) : the character's own extra rules (interacting, crafting,
//                                               in the air...). Return true to allow.
//        Perform Buffered Action (event)      : runs the existing attack / dash logic for that action
//                                               (Draw Weapons, Try Fire / Try Swing, facing, Begin Skill Input...).
//      Without the interface the component calls Try Fire / Try Swing / Try Activate Skill (Dash) directly.
//
// When an action has to wait (default rules, no notifies needed):
//   - Dead or incapacitated (stagger / stun from the Status Effect component): everything waits.
//   - Knocked down, or a boss moment is playing (Skill component: Are Actions Blocked): everything waits.
//   - Dashing (State.Dashing): attacks and another dash wait for the dash to end.
//   - Mid-swing: a ranged shot waits for the swing to end or its Combo Window (Ranged Waits For Swing).
//     A melee press goes straight to the weapon, which already queues the next combo swing itself.
//     Dash waits for the melee hit frame.
//   - Channeling a skill (State.Channeling): attacks wait.
// Refusals still buffer for melee and dash (e.g. dash pressed a moment before its charge comes back).
// Ranged is not buffered on a fire-rate refusal: Try Fire already buffers slightly early shots itself.
//
// Cancel Window notify states (AnimNotifyState_CancelWindow) open early exits inside a montage:
//   Allow Attacks = M1 / M2 may start inside the window (e.g. attack out of a dash's recovery).
//   Allow Dash    = dash may start inside the window (only matters while dashing, or with
//                   Dash Cancels Attacks unticked).
//
// Drop into: Source/PathfinderOtherEarth/Combat/InputBufferComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UObject/Interface.h"
#include "InputBufferComponent.generated.h"

class AWeaponBase;
class USkillComponent;
class UAnimMontage;
class UAnimInstance;

UENUM(BlueprintType)
enum class EBufferedAction : uint8
{
	None         UMETA(DisplayName = "None"),
	RangedAttack UMETA(DisplayName = "Ranged Attack (M1)"),
	MeleeAttack  UMETA(DisplayName = "Melee Attack (M2)"),
	Dash         UMETA(DisplayName = "Dash"),
	BasicSkill,
	SecondarySkill,
	UltimateSkill
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBufferedActionPerformed, EBufferedAction, Action, bool, bWasBuffered);

/** Implemented by the player character so buffered presses run its own attack / dash logic. */
UINTERFACE(MinimalAPI, Blueprintable, meta = (DisplayName = "Buffered Action Handler"))
class UBufferedActionHandler : public UInterface
{
	GENERATED_BODY()
};

class PATHFINDEROTHEREARTH_API IBufferedActionHandler
{
	GENERATED_BODY()

public:
	/**
	 * The character's own rules on top of the Input Buffer's (interacting, crafting, jumping / falling...).
	 * Leave dashing out: the Input Buffer handles it, including Cancel Windows. Not implemented = always true.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Input Buffer")
	bool CanStartBufferedAction(EBufferedAction Action);
	virtual bool CanStartBufferedAction_Implementation(EBufferedAction Action) { return true; }

	/** Start the action now (the Input Buffer already checked it is allowed). Plug in the existing attack / dash logic. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Input Buffer")
	void PerformBufferedAction(EBufferedAction Action);
};

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent, DisplayName = "Input Buffer"))
class PATHFINDEROTHEREARTH_API UInputBufferComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInputBufferComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** The Input Buffer on this actor, or None. */
	UFUNCTION(BlueprintPure, Category = "Input Buffer")
	static UInputBufferComponent* FindInputBuffer(const AActor* Actor);

	/**
	 * Input calls this on press. Performs the action now if allowed, otherwise remembers it for Buffer Window
	 * seconds and performs it the first frame it becomes allowed. Returns false if the press was ignored.
	 */
	UFUNCTION(BlueprintCallable, Category = "Input Buffer", meta = (ReturnDisplayName = "Accepted"))
	bool RequestAction(EBufferedAction Action);

	/** Forget the buffered press (e.g. when a menu opens). */
	UFUNCTION(BlueprintCallable, Category = "Input Buffer")
	void ClearBuffer();

	/** The press waiting to happen, or None. */
	UFUNCTION(BlueprintPure, Category = "Input Buffer")
	EBufferedAction GetBufferedAction() const { return BufferedAction; }

	/** Would this action be allowed to start right now (state rules + open Cancel Windows)? */
	UFUNCTION(BlueprintPure, Category = "Input Buffer")
	bool CanPerformAction(EBufferedAction Action) const;

	/** Fires whenever an action actually starts. Was Buffered = it waited in the buffer first. */
	UPROPERTY(BlueprintAssignable, Category = "Input Buffer")
	FOnBufferedActionPerformed OnActionPerformed;

	/** Internal (Cancel Window notify state). */
	void OpenCancelWindow(UAnimMontage* Montage, bool bAllowAttacks, bool bAllowDash, bool bAllowSkills);
	void RememberRelease(EBufferedAction Action);
	bool HasPendingPriorityOver(EBufferedAction Action) const;
	void CloseCancelWindow(UAnimMontage* Montage);

	// ------------------------------------------------------------------
	// Settings
	// ------------------------------------------------------------------

	/** How long a press is remembered (seconds). 0.15 - 0.3 is typical; longer feels laggy, shorter drops inputs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input Buffer", meta = (ClampMin = "0.0", ClampMax = "1.0", Units = "s"))
	float BufferWindow = 0.25f;

	/** Legacy setting. Hit and release timing now control cancellation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input Buffer")
	bool bDashCancelsAttacks = false;

	/** A ranged shot waits for the current melee swing to end or reach its Combo Window. Untick = ranged cuts swings off instantly. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input Buffer")
	bool bRangedWaitsForSwing = true;

	/** Print buffered / performed / expired presses on screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input Buffer|Debug")
	bool bDebugInputBuffer = false;

protected:
	virtual void BeginPlay() override;

private:
	/** Tries to start the action. bOutBlocked = a state rule stopped it (worth buffering). */
	bool TryPerform(EBufferedAction Action, bool& bOutBlocked);
	/** True if the owner implements Buffered Action Handler. */
	bool HasActionHandler() const;
	bool IsWindowOpenFor(EBufferedAction Action) const;
	void BufferAction(EBufferedAction Action);
	void DebugPrint(const FString& Message, const FColor& Color) const;

	AWeaponBase* GetWeapon() const;
	USkillComponent* GetSkills() const;
	UAnimInstance* GetAnimInstance() const;

	EBufferedAction BufferedAction = EBufferedAction::None;
	double BufferedTime = 0.0;
	double LastFireRequest = -1.0;

	// Cancel Window currently open (only one at a time; the montage it lives in must still be playing).
	TWeakObjectPtr<UAnimMontage> WindowMontage;
	bool bWindowAllowsAttacks = false;
	bool bWindowAllowsDash = false;
	bool bWindowAllowsSkills = false;
	bool bReleasedWhileWaiting = false;

	mutable TWeakObjectPtr<USkillComponent> CachedSkills;
};
