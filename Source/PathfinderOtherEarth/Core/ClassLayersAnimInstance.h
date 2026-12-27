// ClassLayersAnimInstance.h
// C++ parent of ABP_ClassLayersBase, and through it of every class's layers (ABP_Wizard_Layers, ABP_Rogue_Layers...).
// Holds the class's turn in place clips next to its idle, because they must match: a turn starts and ends in the idle's
// stance, or the character drops into another stance to turn and pops back up.
//
// New class: pick clips whose first pose stands like the class's Idle Anim (feet as far apart, hips as high). Each clip's root
// turns the full 90 / 180, with Enable Root Motion and Force Root Lock on.
// Played by Core/PlayerAnimInstance.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ClassLayersAnimInstance.generated.h"

class UAnimSequence;

/** One stance's turn in place clips. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FTurnInPlaceClips
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place")
	TObjectPtr<UAnimSequence> Left90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place")
	TObjectPtr<UAnimSequence> Right90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place")
	TObjectPtr<UAnimSequence> Left180;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn In Place")
	TObjectPtr<UAnimSequence> Right180;
};

UCLASS()
class PATHFINDEROTHEREARTH_API UClassLayersAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Turn clips in the same stance as this class's Idle Anim. An empty one falls back to ABP_PlayerCharacter's. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place")
	FTurnInPlaceClips TurnClips;
};
