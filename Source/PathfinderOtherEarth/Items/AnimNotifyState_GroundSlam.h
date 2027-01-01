#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Engine/DataTable.h"
#include "AnimNotifyState_GroundSlam.generated.h"

/** Place inside one melee hit window, around ground contact. */
UCLASS(meta=(DisplayName="Ground Slam"))
class PATHFINDEROTHEREARTH_API UAnimNotifyState_GroundSlam : public UAnimNotifyState
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category="Ground Slam")
	FName ImpactSocket = TEXT("BladeTipSocket");
	/** Maximum distance above or below the socket, in cm. */
	UPROPERTY(EditAnywhere, Category="Ground Slam", meta=(ClampMin="1", Units="cm"))
	float TraceDistance = 25.f;
	UPROPERTY(EditAnywhere, Category="Ground Slam", meta=(ClampMin="1", Units="cm"))
	float Radius = 250.f;
	UPROPERTY(EditAnywhere, Category="Ground Slam", meta=(ClampMin="0"))
	float DamageMultiplier = 1.f;
	UPROPERTY(EditAnywhere, Category="Ground Slam", meta=(ClampMin="0"))
	float KnockbackMultiplier = 1.f;
	UPROPERTY(EditAnywhere, Category="Ground Slam")
	TObjectPtr<class UNiagaraSystem> ImpactFX;
	/** Uses the row's Impact cue. A blank row handle uses Impact FX above. */
	UPROPERTY(EditAnywhere, Category="Ground Slam", meta=(RowType="/Script/PathfinderOtherEarth.CombatFXRow"))
	FDataTableRowHandle EffectRow;

	virtual void NotifyTick(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation, float Delta,
		const FAnimNotifyEventReference& Ref) override;
	virtual void NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& Ref) override;
};
