// Skill_FlowingStep.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_FlowingStep.cpp

#include "Skills/Skill_FlowingStep.h"
#include "Skills/SkillComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

void USkill_FlowingStep::NativeOnBlinkArrived(const FVector& ToLocation)
{
	Super::NativeOnBlinkArrived(ToLocation);

	UWorld* World = GetWorld();
	const float WindowTime = Definition.SecondaryMagnitude > 0.f ? Definition.SecondaryMagnitude : 3.f;
	if (!World || !OwningComponent)
	{
		return;
	}

	// Listen for weapon kills while the window is open (a new blink restarts the window).
	OwningComponent->OnWeaponKill.AddUniqueDynamic(this, &USkill_FlowingStep::HandleWeaponKill);
	bWindowOpen = true;
	World->GetTimerManager().SetTimer(WindowTimer, this, &USkill_FlowingStep::HandleWindowExpired, WindowTime, false);
	OnResetWindowOpened(WindowTime);
}

void USkill_FlowingStep::HandleWeaponKill(AActor* Victim, bool bMelee)
{
	if (!bWindowOpen || !bMelee || !OwningComponent)
	{
		return;
	}
	OwningComponent->ResetCooldown(GetSlot());
	OnDashReset(Victim);
	CloseWindow(/*bUsed*/ true);
}

void USkill_FlowingStep::HandleWindowExpired()
{
	CloseWindow(/*bUsed*/ false);
}

void USkill_FlowingStep::CloseWindow(bool bUsed)
{
	if (!bWindowOpen)
	{
		return;
	}
	bWindowOpen = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WindowTimer);
	}
	if (OwningComponent)
	{
		OwningComponent->OnWeaponKill.RemoveDynamic(this, &USkill_FlowingStep::HandleWeaponKill);
	}
	OnResetWindowClosed(bUsed);
}

void USkill_FlowingStep::NativeOnRemoved()
{
	CloseWindow(/*bUsed*/ false);
	Super::NativeOnRemoved();
}
