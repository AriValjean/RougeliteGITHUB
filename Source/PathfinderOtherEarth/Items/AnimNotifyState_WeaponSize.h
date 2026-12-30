// AnimNotifyState_WeaponSize.h
// "Weapon Size" notify state: while the bar lasts, the melee weapon in the hand is bigger (the Deadeye's war fan on her last attack).
// It grows at the start of the bar and shrinks back when the bar ends, also when the attack is cut short (dash, stagger).
// Hits and the blade trail follow the weapon's real size, so a bigger weapon also reaches further.
// Put the Weapon Trail and the hit bars after the growing part, so they start at full size.
//
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotifyState_WeaponSize.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_WeaponSize.generated.h"

UCLASS(meta = (DisplayName = "Weapon Size"))
class PATHFINDEROTHEREARTH_API UAnimNotifyState_WeaponSize : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_WeaponSize();

	virtual FString GetNotifyName_Implementation() const override;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	/** How big the weapon gets, compared to its normal size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Size", meta = (ClampMin = "0.1", UIMax = "3.0"))
	float Size = 2.f;

	/** How long it takes to grow at the start of the bar (at normal attack speed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Size", meta = (ClampMin = "0.0", Units = "s"))
	float GrowTime = 0.15f;

	/** How long it takes to shrink back after the bar ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Size", meta = (ClampMin = "0.0", Units = "s"))
	float ShrinkTime = 0.25f;
};
