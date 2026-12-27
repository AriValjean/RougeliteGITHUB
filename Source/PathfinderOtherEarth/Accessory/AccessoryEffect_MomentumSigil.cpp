// AccessoryEffect_MomentumSigil.cpp
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffect_MomentumSigil.cpp

#include "Accessory/AccessoryEffect_MomentumSigil.h"
#include "Accessory/AccessoryManagerComponent.h"
#include "Skills/SkillComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"

void UAccessoryEffect_MomentumSigil::NativeOnAcquired()
{
	AActor* Owner = GetOwningActor();
	USkillComponent* Skills = Owner ? Owner->FindComponentByClass<USkillComponent>() : nullptr;
	if (!Skills)
	{
		UE_LOG(LogTemp, Warning, TEXT("Momentum Sigil: owner has no Skill Component."));
		return;
	}
	SkillComponent = Skills;
	Skills->OnSkillCrit.AddUniqueDynamic(this, &UAccessoryEffect_MomentumSigil::HandleSkillCrit);
}

void UAccessoryEffect_MomentumSigil::HandleSkillCrit(ESkillSlot CritSlot)
{
	const UWorld* World = GetWorld();
	USkillComponent* Skills = SkillComponent.Get();
	if (!World || !Skills)
	{
		return;
	}

	// Internal cooldown: multi-hit skills would otherwise trigger this many times per cast.
	const double Now = World->GetTimeSeconds();
	if (Now - LastTriggerTime < InternalCooldown)
	{
		return;
	}
	LastTriggerTime = Now;

	// Seconds cut: row Magnitude, + PerStack for each extra copy.
	float SecondsCut = 1.f;
	if (const UAccessoryManagerComponent* Manager = GetAccessoryManager())
	{
		FAccessoryData Data;
		if (Manager->GetAccessoryData(GetAccessoryID(), Data))
		{
			SecondsCut = Data.Magnitude + Data.PerStack * FMath::Max(0, GetStackCount() - 1);
		}
	}
	if (SecondsCut <= 0.f)
	{
		return;
	}

	for (const ESkillSlot Slot : { ESkillSlot::Dash, ESkillSlot::Basic, ESkillSlot::Secondary, ESkillSlot::Ultimate })
	{
		if (Slot != CritSlot)
		{
			Skills->ReduceCooldown(Slot, SecondsCut);
		}
	}
	OnMomentumTriggered(CritSlot, SecondsCut);
}
