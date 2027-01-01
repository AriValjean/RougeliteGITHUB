#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_Secondary.generated.h"

class UStaticMeshComponent;

// Common targeting, hit rules and cleanup for the second Basic slot.
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_Secondary : public USkillBase
{
	GENERATED_BODY()

public:
	virtual bool CanActivate_Implementation() const override;
	virtual void ActivateSkill_Implementation() override;
	float ConsumeAttackMultiplier();
	float PrecisionMultiplier(const AActor* Target) const;
	void ConsumePrecision(AActor* Target, float Damage, bool bCritical);

protected:
	/** Seconds into the assigned montage to start the instant cast animation. */
	UPROPERTY(EditDefaultsOnly, Category = "Skill|Presentation", meta = (ClampMin = "0.0"))
	float MontageStartSeconds = 0.f;

	/** A successful instant cast. StrikeNumber is 1-5 for Monk and zero otherwise. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic, Category = "Skill|Presentation")
	void OnCastFX(FVector Location, FVector Direction, int32 StrikeNumber, bool bClosedFan);

	/** A damaging hit, including a consumed Stellar Precision hit. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic, Category = "Skill|Presentation")
	void OnHitFX(AActor* Target, FVector Location, float Damage, bool bCritical);

	/** Attach a trail to this moving component. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic, Category = "Skill|Presentation")
	void OnChakramLaunched(UStaticMeshComponent* MovingMesh);

	/** Place the field effect here. Use OnSkillEnded to release it. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic, Category = "Skill|Presentation")
	void OnFieldCreated(FVector GroundLocation, FVector Axis, float FieldRadius, float FieldDuration);

	/** Start the timed buff visual. The buff outlives the cast. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic, Category = "Skill|Presentation")
	void OnBuffStarted(float BuffDuration);

	/** Release the buff visual on consumption, expiration, replacement or removal. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic, Category = "Skill|Presentation")
	void OnBuffEnded();

	virtual void NativeOnSkillEnded() override;
	virtual void NativeOnRemoved() override;

private:
	bool BeginCastFX(int32 StrikeNumber = 0, bool bClosedFan = false);
	bool bBuffFXActive = false;
	FVector AimDirection() const;
	float Range() const;
	float Radius() const;
	float Duration() const;
	TArray<AActor*> Targets(const FVector& Start, const FVector& End, float Width) const;
	bool Strike(AActor* Enemy, float Scale = 1.f);
	void Burst();
	void BeginSoulTie();
	void BeginCrescent();
	void BeginField();
	void Step();
	void StepCrescent(float Delta);
	void StopCrescent();
	void StepField(float Delta);
	void SweepPath(const FVector& To);
	void ExpireBuff();
	void ResetCombo();
	void ShowArea(const FVector& At, const FVector& Forward, float Length, float Width, float Life, bool bCone);

	FVector Origin = FVector::ZeroVector;
	FVector Heading = FVector::ForwardVector;
	FVector Previous = FVector::ZeroVector;
	float Remaining = 0.f;
	double LastUpdate = 0.;
	bool bReturning = false;
	uint16 MotionId = 0;
	TEnumAsByte<ECollisionResponse> PreviousPawnResponse = ECR_Block;
	bool bChangedCollision = false;
	TWeakObjectPtr<UStaticMeshComponent> Disc;
	TSet<TWeakObjectPtr<AActor>> HitThisPass;
	TSet<TWeakObjectPtr<AActor>> Inside;
	TMap<TWeakObjectPtr<AActor>, int32> ComboHits;
	int32 ComboStep = 0;
	int32 AttacksLeft = 0;
	FTimerHandle StepTimer;
	FTimerHandle BuffTimer;
	FTimerHandle ComboTimer;
};
