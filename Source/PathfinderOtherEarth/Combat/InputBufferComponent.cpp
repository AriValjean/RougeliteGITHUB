// InputBufferComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Combat/InputBufferComponent.cpp

#include "Combat/InputBufferComponent.h"

#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "Items/WeaponBase.h"
#include "Skills/SkillComponent.h"
#include "CollisionQueryParams.h" // Skill Base needs it
#include "Skills/SkillBase.h"
#include "Skills/Skill_Dash.h"

namespace
{
	int32 ActionPriority(EBufferedAction Action)
	{
		switch (Action)
		{
		case EBufferedAction::Dash: return 3;
		case EBufferedAction::BasicSkill:
		case EBufferedAction::SecondarySkill:
		case EBufferedAction::UltimateSkill: return 2;
		case EBufferedAction::None: return 0;
		default: return 1;
		}
	}

	ESkillSlot ActionSlot(EBufferedAction Action)
	{
		switch (Action)
		{
		case EBufferedAction::BasicSkill: return ESkillSlot::Basic;
		case EBufferedAction::SecondarySkill: return ESkillSlot::Secondary;
		case EBufferedAction::UltimateSkill: return ESkillSlot::Ultimate;
		default: return ESkillSlot::Dash;
		}
	}
}

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"

UInputBufferComponent::UInputBufferComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // only ticks while a press is waiting
}

void UInputBufferComponent::BeginPlay()
{
	Super::BeginPlay();
	SetComponentTickEnabled(false);
}

UInputBufferComponent* UInputBufferComponent::FindInputBuffer(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UInputBufferComponent>() : nullptr;
}

// ----------------------------------------------------------------------
// Lookups
// ----------------------------------------------------------------------

AWeaponBase* UInputBufferComponent::GetWeapon() const
{
	return AWeaponBase::FindWeaponOn(GetOwner());
}

USkillComponent* UInputBufferComponent::GetSkills() const
{
	if (!CachedSkills.IsValid())
	{
		const AActor* Owner = GetOwner();
		CachedSkills = Owner ? Owner->FindComponentByClass<USkillComponent>() : nullptr;
	}
	return CachedSkills.Get();
}

UAnimInstance* UInputBufferComponent::GetAnimInstance() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	return Mesh ? Mesh->GetAnimInstance() : nullptr;
}

// ----------------------------------------------------------------------
// Cancel Windows
// ----------------------------------------------------------------------

void UInputBufferComponent::OpenCancelWindow(UAnimMontage* Montage, bool bAllowAttacks, bool bAllowDash, bool bAllowSkills)
{
	WindowMontage = Montage;
	bWindowAllowsAttacks = bAllowAttacks;
	bWindowAllowsDash = bAllowDash;
	bWindowAllowsSkills = bAllowSkills;
	// A waiting press is tried again next tick (the component is ticking while something is buffered).
}

void UInputBufferComponent::CloseCancelWindow(UAnimMontage* Montage)
{
	if (WindowMontage.Get() == Montage)
	{
		WindowMontage.Reset();
		bWindowAllowsAttacks = false;
		bWindowAllowsDash = false;
	}
}

bool UInputBufferComponent::IsWindowOpenFor(EBufferedAction Action) const
{
	const UAnimMontage* Montage = WindowMontage.Get();
	if (!Montage)
	{
		return false;
	}
	// Safety: the montage the window lives in must still be playing (it may have been cut off).
	const UAnimInstance* Anim = GetAnimInstance();
	if (!Anim || !Anim->Montage_IsActive(Montage))
	{
		return false;
	}
	switch (Action)
	{
	case EBufferedAction::RangedAttack:
	case EBufferedAction::MeleeAttack:
		return bWindowAllowsAttacks;
	case EBufferedAction::Dash:
		return bWindowAllowsDash;
	case EBufferedAction::BasicSkill:
	case EBufferedAction::SecondarySkill:
	case EBufferedAction::UltimateSkill:
		return bWindowAllowsSkills;
	default:
		return false;
	}
}

// ----------------------------------------------------------------------
// Rules
// ----------------------------------------------------------------------

bool UInputBufferComponent::CanPerformAction(EBufferedAction Action) const
{
	const AActor* Owner = GetOwner();
	if (!Owner || Action == EBufferedAction::None)
	{
		return false;
	}

	// Dead or incapacitated (stagger, stun): nothing.
	if (const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Owner); Health && Health->IsDead())
	{
		return false;
	}
	if (const UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Owner); Status && Status->IsIncapacitated())
	{
		return false;
	}

	const bool bIsAttack = Action == EBufferedAction::RangedAttack || Action == EBufferedAction::MeleeAttack;
	const bool bWindowOpen = IsWindowOpenFor(Action);

	if (const USkillComponent* Skills = GetSkills())
	{
		// Knocked down or a boss moment is playing: nothing.
		if (Skills->AreActionsBlocked())
		{
			return false;
		}
		if (Skills->HasStateTag(TAG_State_Dashing) && !bWindowOpen)
		{
			const auto* Dash = Cast<USkill_Dash>(Skills->GetSkill(ESkillSlot::Dash));
			if (Action == EBufferedAction::Dash || !Dash || !Dash->CanExitDash()) return false;
		}
		if ((bIsAttack || Action == EBufferedAction::Dash) && !Skills->CanLeaveCast() && !bWindowOpen)
			return false;
		if (bIsAttack && Skills->AreWeaponAttacksBlocked() && !bWindowOpen
			&& (!Skills->CurrentCast.IsValid() || !Skills->CanLeaveCast())) return false;
	}

	if (const AWeaponBase* Weapon = GetWeapon())
	{
		if (!bIsAttack && !Weapon->CanCancelAttack()) return false;
		if (Action == EBufferedAction::MeleeAttack && Weapon->IsMeleeBusy() && !Weapon->IsComboWindowOpen())
			return false;
		if (Action == EBufferedAction::RangedAttack)
		{
			if (!Weapon->CanFireNow()) return false;
			if (Weapon->IsMeleeBusy() && bRangedWaitsForSwing && !Weapon->IsComboWindowOpen() && !bWindowOpen)
				return false;
		}
	}

	// The character's own rules (interacting, crafting, in the air...).
	if (HasActionHandler())
	{
		return IBufferedActionHandler::Execute_CanStartBufferedAction(GetOwner(), Action);
	}
	return true;
}

bool UInputBufferComponent::HasActionHandler() const
{
	const AActor* Owner = GetOwner();
	return Owner && Owner->GetClass()->ImplementsInterface(UBufferedActionHandler::StaticClass());
}

// ----------------------------------------------------------------------
// Performing / buffering
// ----------------------------------------------------------------------

bool UInputBufferComponent::TryPerform(EBufferedAction Action, bool& bOutBlocked)
{
	bOutBlocked = !CanPerformAction(Action);
	if (bOutBlocked)
	{
		return false;
	}

	AActor* Owner = GetOwner();
	USkillComponent* Skills = GetSkills();
	const bool bHandler = HasActionHandler();
	if (ActionPriority(Action) == 2)
	{
		const ESkillSlot Slot = ActionSlot(Action);
		if (!Skills || !Skills->GetSkill(Slot)) return false;
		USkillBase* Skill = Skills->GetSkill(Slot);
		if (!Skill->IsActive() && Skills->GetCharges(Slot) <= 0) return false;
		if (!Skills->StartBufferedSkill(Slot)) return false;
		if (BufferedAction == Action && bReleasedWhileWaiting) Skills->ReleaseSkillInput(Slot);
		return true;
	}

	if (Action == EBufferedAction::Dash)
	{
		USkillBase* DashSkill = Skills ? Skills->GetSkill(ESkillSlot::Dash) : nullptr;
		if (!DashSkill)
		{
			return false;
		}
		// Dash out of a dash's own Cancel Window: end the current dash first (its montage blending out ends
		// the skill), then the buffered press starts the new dash on a following tick.
		if (Skills->HasStateTag(TAG_State_Dashing))
		{
			if (UAnimInstance* Anim = GetAnimInstance(); Anim && WindowMontage.IsValid())
			{
				Anim->Montage_Stop(0.1f, WindowMontage.Get());
			}
			bOutBlocked = true;
			return false;
		}
		// No charge yet: keep it buffered (it fires if the charge comes back within Buffer Window).
		if (Skills->GetCharges(ESkillSlot::Dash) <= 0)
		{
			return false;
		}

		if (bHandler)
		{
			IBufferedActionHandler::Execute_PerformBufferedAction(Owner, Action); // Begin Skill Input (Dash)
		}
		else
		{
			Skills->TryActivateSkill(ESkillSlot::Dash);
		}
		// The dash starts synchronously, so this tells whether it really happened.
		const bool bStarted = DashSkill->IsActive() || Skills->IsTargeting() || Skills->GetCharges(ESkillSlot::Dash) == 0;
		if (bStarted && BufferedAction == Action && bReleasedWhileWaiting) Skills->ReleaseSkillInput(ESkillSlot::Dash);
		return bStarted;
	}

	AWeaponBase* Weapon = GetWeapon();

	// Radiant Strike without an enemy to lock onto: the click does nothing. Asked before the Blueprint handler runs, so it
	// doesn't draw the weapon, start the aim stance or end a sprint either.
	if (Action == EBufferedAction::RangedAttack && Weapon && !Weapon->HasRangedTarget())
	{
		return false;
	}

	if (Skills)
	{
		if (Skills->HasStateTag(TAG_State_Dashing))
		{
			if (auto* Dash = Skills->GetSkill(ESkillSlot::Dash)) Dash->EndSkill();
		}
		Skills->CancelOffensiveCast();
		Skills->FinishAttackCancelledSkills();
	}
	if (bHandler)
	{
		IBufferedActionHandler::Execute_PerformBufferedAction(Owner, Action);
		return true;
	}

	if (!Weapon)
	{
		return false;
	}
	return Action == EBufferedAction::RangedAttack ? Weapon->TryFire() : Weapon->TrySwing();
}

bool UInputBufferComponent::HasPendingPriorityOver(EBufferedAction Action) const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() - BufferedTime <= BufferWindow
		&& ActionPriority(BufferedAction) > ActionPriority(Action);
}

void UInputBufferComponent::RememberRelease(EBufferedAction Action)
{
	if (BufferedAction == Action) bReleasedWhileWaiting = true;
}

bool UInputBufferComponent::RequestAction(EBufferedAction Action)
{
	if (Action == EBufferedAction::None || HasPendingPriorityOver(Action))
	{
		return false;
	}

	// Triggered repeats arrive every frame. Only a fresh press can replace a pending M2.
	if (Action == EBufferedAction::RangedAttack && BufferedAction == EBufferedAction::MeleeAttack
		&& GetWorld() && GetWorld()->GetTimeSeconds() - LastFireRequest < 1.5 * GetWorld()->GetDeltaSeconds())
	{
		LastFireRequest = GetWorld()->GetTimeSeconds();
		return false;
	}
	if (Action == EBufferedAction::RangedAttack && GetWorld()) LastFireRequest = GetWorld()->GetTimeSeconds();
	bReleasedWhileWaiting = false;
	bool bBlocked = false;
	if (TryPerform(Action, bBlocked))
	{
		ClearBuffer(); // a newer press happened: forget any older one
		OnActionPerformed.Broadcast(Action, false);
		return true;
	}

	// Blocked by a state rule: remember it. Refused by the action itself (dash charge not back yet, swing
	// buffering off): remember it too, except ranged, whose fire-rate gate already buffers early clicks.
	if (bBlocked || Action != EBufferedAction::RangedAttack)
	{
		BufferAction(Action);
		return true;
	}
	return false;
}

void UInputBufferComponent::BufferAction(EBufferedAction Action)
{
	const UWorld* World = GetWorld();
	if (!World || BufferWindow <= 0.f)
	{
		return;
	}
	const bool bNewPress = BufferedAction != Action;
	BufferedAction = Action;
	BufferedTime = World->GetTimeSeconds();
	SetComponentTickEnabled(true);

	if (bNewPress)
	{
		DebugPrint(FString::Printf(TEXT("[Input Buffer] buffered %s"), *UEnum::GetDisplayValueAsText(Action).ToString()), FColor::Yellow);
	}
}

void UInputBufferComponent::ClearBuffer()
{
	bReleasedWhileWaiting = false;
	BufferedAction = EBufferedAction::None;
	SetComponentTickEnabled(false);
}

void UInputBufferComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UWorld* World = GetWorld();
	if (BufferedAction == EBufferedAction::None || !World)
	{
		ClearBuffer();
		return;
	}

	const EBufferedAction Action = BufferedAction;
	const double Waited = World->GetTimeSeconds() - BufferedTime;
	if (Waited > BufferWindow)
	{
		DebugPrint(FString::Printf(TEXT("[Input Buffer] %s expired"), *UEnum::GetDisplayValueAsText(Action).ToString()), FColor::Red);
		ClearBuffer();
		return;
	}

	bool bBlocked = false;
	if (TryPerform(Action, bBlocked))
	{
		ClearBuffer();
		DebugPrint(FString::Printf(TEXT("[Input Buffer] %s performed after %.2f s"), *UEnum::GetDisplayValueAsText(Action).ToString(), Waited), FColor::Green);
		OnActionPerformed.Broadcast(Action, true);
	}
}

void UInputBufferComponent::DebugPrint(const FString& Message, const FColor& Color) const
{
	if (bDebugInputBuffer && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, Color, Message);
	}
}
