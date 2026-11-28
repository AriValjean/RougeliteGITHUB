// Skill_TitansWrath.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_TitansWrath.cpp

#include "Skills/Skill_TitansWrath.h"
#include "Skills/SkillComponent.h"
#include "Skills/SkillTargetIndicator.h"
#include "Items/WeaponBase.h"
#include "Stats/StatsManagerComponent.h"
#include "Combat/HealthComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"

namespace
{
	const FName WrathSource(TEXT("TitansWrath"));
}

USkill_TitansWrath::USkill_TitansWrath()
{
	// The skill stays active while empowered; the cooldown starts when it ends.
	bCooldownStartsOnEnd = true;
}

void USkill_TitansWrath::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	UStatsManagerComponent* Stats = Character ? Character->FindComponentByClass<UStatsManagerComponent>() : nullptr;
	if (!Character || !World || !OwningComponent || !Stats)
	{
		EndSkill();
		return;
	}

	// Temporary stat buffs: weapons AND skills read these, so everything hits harder and attacks faster.
	Stats->SetSourceModifier(WrathSource, ECharacterStatType::AttackDamage, EModifierMode::Percent, Definition.Magnitude);
	Stats->SetSourceModifier(WrathSource, ECharacterStatType::AttackSpeed, EModifierMode::Percent, Definition.SecondaryMagnitude);
	bBuffApplied = true;

	// Grow a little (mesh only, so collision and movement stay the same).
	if (USkeletalMeshComponent* Mesh = Character->GetMesh())
	{
		SavedMeshScale = Mesh->GetRelativeScale3D();
		Mesh->SetRelativeScale3D(SavedMeshScale * SizeMultiplier);
	}

	OwningComponent->OnWeaponAttack.AddUniqueDynamic(this, &USkill_TitansWrath::HandleWeaponAttack);

	const float Duration = FMath::Max(0.1f, GetModifiedValue(ESkillStat::Duration, Definition.EffectDuration));
	World->GetTimerManager().SetTimer(DurationTimer, this, &USkill_TitansWrath::FinishWrath, Duration, false);

	PlaySkillMontage();
	OnWrathStarted(Duration);
}

void USkill_TitansWrath::HandleWeaponAttack(bool bMelee)
{
	UWorld* World = GetWorld();
	if (!bMelee || !IsActive() || !World)
	{
		return; // only melee swings make shockwaves
	}

	if (ShockwaveDelay <= 0.f)
	{
		ReleaseShockwave();
		return;
	}
	FTimerHandle& Handle = PendingShockwaves.AddDefaulted_GetRef();
	World->GetTimerManager().SetTimer(Handle, this, &USkill_TitansWrath::ReleaseShockwave, ShockwaveDelay, false);
}

AWeaponBase* USkill_TitansWrath::FindEquippedWeapon() const
{
	const ACharacter* Character = GetOwningCharacter();
	if (!Character)
	{
		return nullptr;
	}
	// Weapons are spawned with the character as Owner and attached to it.
	TArray<AActor*> Attached;
	Character->GetAttachedActors(Attached, true, true);
	for (AActor* Actor : Attached)
	{
		if (AWeaponBase* Weapon = Cast<AWeaponBase>(Actor))
		{
			return Weapon;
		}
	}
	for (AActor* Child : Character->Children)
	{
		if (AWeaponBase* Weapon = Cast<AWeaponBase>(Child))
		{
			return Weapon;
		}
	}
	return nullptr;
}

void USkill_TitansWrath::ReleaseShockwave()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!IsActive() || !Character || !World)
	{
		return;
	}

	// Straight out the front of the Warrior (the swing already turned them toward the camera).
	const FVector Direction = Character->GetActorForwardVector().GetSafeNormal2D();
	const float Length = FMath::Max(50.f, GetModifiedValue(ESkillStat::Distance, Definition.Range));
	const float HalfWidth = FMath::Max(10.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));
	const FVector Origin = Character->GetActorLocation();

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(TitansWrathShockwave), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Origin + Direction * (Length * 0.5f), Direction.Rotation().Quaternion(),
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(FVector(Length * 0.5f, HalfWidth, ShockwaveHalfHeight)), Params);

	// Damage = melee slot Damage x fraction, then the usual skill scaling (Attack Damage is buffed right now).
	const AWeaponBase* Weapon = FindEquippedWeapon();
	const float BaseDamage = (Weapon ? Weapon->GetSlotDamage(true) : 0.f) * ShockwaveDamageFraction;

	TArray<AActor*> Hit;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || Hit.Contains(Target))
		{
			continue;
		}
		if (const APawn* Pawn = Cast<APawn>(Target); Pawn && Pawn->IsPlayerControlled())
		{
			continue;
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (!Health || Health->IsDead())
		{
			continue;
		}
		Hit.Add(Target);

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::DefaultReaction, FinalDamage, bCrit);
		}
		OnShockwaveHit(Target, FinalDamage);
	}

	// Visuals along the ground.
	const FVector Feet = Origin - FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight() - 2.f);
	const FVector End = Feet + Direction * Length;
	if (ShockwaveVisualClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ASkillTargetIndicator* Wave = World->SpawnActor<ASkillTargetIndicator>(ShockwaveVisualClass, Feet, Direction.Rotation(), SpawnParams))
		{
			Wave->SetIndicatorLine(Length, HalfWidth * 2.f);
			Wave->SetLifeSpan(ShockwaveVisualTime);
		}
	}
	OnShockwave(Feet, End, Hit.Num());
}

void USkill_TitansWrath::FinishWrath()
{
	EndSkill(); // -> NativeOnSkillEnded, then the cooldown starts
}

void USkill_TitansWrath::NativeOnSkillEnded()
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(DurationTimer);
		for (FTimerHandle& Handle : PendingShockwaves)
		{
			World->GetTimerManager().ClearTimer(Handle);
		}
	}
	PendingShockwaves.Reset();

	if (OwningComponent)
	{
		OwningComponent->OnWeaponAttack.RemoveDynamic(this, &USkill_TitansWrath::HandleWeaponAttack);
	}

	ACharacter* Character = GetOwningCharacter();
	if (bBuffApplied)
	{
		bBuffApplied = false;
		if (UStatsManagerComponent* Stats = Character ? Character->FindComponentByClass<UStatsManagerComponent>() : nullptr)
		{
			Stats->RemoveSourceModifiers(WrathSource);
		}
		if (USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr)
		{
			Mesh->SetRelativeScale3D(SavedMeshScale);
		}
		OnWrathEnded();
	}
}
