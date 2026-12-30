// AnimNotifyState_HitWindow.h
// The hit bar for melee swing montages: while it is active, the equipped melee weapon can hit.
//
// Every bar is its own hit: an enemy can be hit once per bar. An attack that hits several times (a double flip,
// a two-sweep swing) gets one bar per hit, each with its own Damage Multiplier.
// Don't overlap bars: starting one clears the list of enemies already hit. To hit with both blades at the same
// time, use one bar with Hand = Both Hands.
// Knockback Multiplier lets one hit of a combo push (a finisher) while the others don't.
//
// Damage range and crit are rolled again for every hit (AWeaponBase::ComputeHitDamage).
// Characters without an AWeaponBase (enemies, the editor preview) are ignored.
//
// Abstract: montages use its Blueprint child, AnimNS_HitDetection.
//
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotifyState_HitWindow.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Items/PathfinderTypes.h" // EWeaponHand
#include "AnimNotifyState_HitWindow.generated.h"

UCLASS(Abstract, Blueprintable, meta = (DisplayName = "Hit Window"))
class PATHFINDEROTHEREARTH_API UAnimNotifyState_HitWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime,
		const FAnimNotifyEventReference& EventReference) override;

	/** This hit's damage, compared to the weapon's Damage: 0.5 = half, 1 = normal, 1.5 = 50% more. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Window", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.f;

	/** This hit's push, compared to the weapon's Knockback: 0 = no push, 1 = normal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Window", meta = (ClampMin = "0.0"))
	float KnockbackMultiplier = 1.f;

	/** What hits: Main Hand (single weapons, right-hand slash, right fist), Off Hand (left), Both Hands, or a foot for a kick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Window")
	EWeaponHand Hand = EWeaponHand::MainHand;

	/** Thickness of the blade's hit check (cm). Bigger = more forgiving. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Window", meta = (ClampMin = "1.0"))
	float TraceRadius = 15.f;
};
