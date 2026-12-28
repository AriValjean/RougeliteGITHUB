// InputBufferComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Combat/InputBufferComponent.cpp

#include "Combat/InputBufferComponent.h"

#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "Items/WeaponBase.h"
#include "Skills/SkillComponent.h"
#include "CollisionQueryParams.h" // Skill Base needs it
#include "Skills/SkillBase.h"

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

void UInputBufferComponent::OpenCancelWindow(UAnimMontage* Montage, bool bAllowAttacks, bool bAllowDash)
{
	WindowMontage = Montage;
	bWindowAllowsAttacks = bAllowAttacks;
	bWindowAllowsDash = bAllowDash;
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
		// Mid-dash: attacks and another dash wait, unless the dash montage's Cancel Window allows them.
		if (Skills->HasStateTag(TAG_State_Dashing) && !bWindowOpen)
		{
			return false;
		}
		// Channeling a skill: no weapon attacks (Try Fire / Try Swing would refuse anyway).
		if (bIsAttack && Skills->AreWeaponAttacksBlocked())
		{
			return false;
		}
	}

	if (const AWeaponBase* Weapon = GetWeapon(); Weapon && Weapon->IsMeleeBusy() && !bWindowOpen)
	{
		if (Action == EBufferedAction::RangedAttack && bRangedWaitsForSwing && !Weapon->IsComboWindowOpen())
		{
			return false;
		}
		if (Action == EBufferedAction::Dash && !bDashCancelsAttacks)
		{
			return false;
		}
		// Melee: the weapon queues the next combo swing itself.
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
		return DashSkill->IsActive() || Skills->IsTargeting();
	}

	AWeaponBase* Weapon = GetWeapon();

	// Radiant Strike without an enemy to lock onto: the click does nothing. Asked before the Blueprint handler runs, so it
	// doesn't draw the weapon, start the aim stance or end a sprint either.
	if (Action == EBufferedAction::RangedAttack && Weapon && !Weapon->HasRangedTarget())
	{
		return false;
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

bool UInputBufferComponent::RequestAction(EBufferedAction Action)
{
	if (Action == EBufferedAction::None)
	{
		return false;
	}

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
