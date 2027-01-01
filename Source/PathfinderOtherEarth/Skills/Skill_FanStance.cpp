#include "Skills/Skill_FanStance.h"
#include "Skills/ClassPassive.h"
#include "Skills/SkillComponent.h"
#include "GameFramework/Character.h"
#include "Items/WeaponManagerComponent.h"
#include "Items/WeaponBase.h"

void USkill_FanStance::RefreshFan(bool bDraw)
{
	ACharacter* Character = GetOwningCharacter();
	auto* Manager = Character ? Character->FindComponentByClass<UWeaponManagerComponent>() : nullptr;
	if (AWeaponBase* Weapon = Manager ? Manager->GetEquippedWeapon() : nullptr)
	{
		Weapon->RefreshFanStance(bDraw);
	}
}

void USkill_FanStance::ActivateSkill_Implementation()
{
	bClosed = !bClosed;
	if (OwningComponent && OwningComponent->GetPassive()) OwningComponent->GetPassive()->FanChanged(bClosed);
	RefreshFan(true);
	EndSkill();
}

void USkill_FanStance::NativeOnRemoved()
{
	bClosed = false;
	RefreshFan(false);
	Super::NativeOnRemoved();
}
