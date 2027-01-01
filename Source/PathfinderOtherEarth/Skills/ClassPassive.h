#pragma once
#include "CoreMinimal.h"
#include "Combat/PathfinderCombatTypes.h"
#include "ClassPassive.generated.h"

class USkillComponent;
enum class ECharacterStatType : uint8;

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UClassPassive : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Passive") FText Title;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Passive") FText Description;
	UPROPERTY(EditDefaultsOnly, Category="Tuning", meta=(ClampMin="0")) float Amount = 0.f;
	UPROPERTY(EditDefaultsOnly, Category="Tuning", meta=(ClampMin="0")) float Duration = 0.f;
	UPROPERTY(EditDefaultsOnly, Category="Tuning", meta=(ClampMin="0")) float Window = 0.f;
	UPROPERTY(EditDefaultsOnly, Category="Tuning", meta=(ClampMin="1")) int32 MaxStacks = 1;
	UPROPERTY(EditDefaultsOnly, Category="Tuning", meta=(ClampMin="0")) float Radius = 0.f;
	void Equip(USkillComponent* Component, FName KitName);
	void Reset();
	void DashStarted();
	void DashEnded();
	void DashRefunded() { DashUntil = -1.; bDashing = false; }
	void RechargeStarted(class USkillBase* Skill);
	void DashCrossed();
	void FanChanged(bool bClosed);
	void Received(float HealthLost, float Absorbed);
	float StartWeaponAttack();
	float Multiplier(AActor* Target) const;
	void Hit(AActor* Target, const FDamageInfo& Info, float Damage);
	void Kill(AActor* Target, const FDamageInfo* Info);
private:
	TWeakObjectPtr<USkillComponent> Skills;
	FName Kit;
	double DashUntil = -1., NextProc = 0.;
	FVector DashOrigin = FVector::ZeroVector, DashEnd = FVector::ZeroVector;
	bool bDashing = false, bEmpowered = false;
	int32 Stacks = 0;
	TMap<TWeakObjectPtr<AActor>, double> Exposed;
	TMap<TWeakObjectPtr<USkillBase>, float> PendingCooldownScale;
	FTimerHandle Timer;
	void WarriorTick();
	void SetStat(ECharacterStatType Stat, float Value);
	void ClearStats();
	void TimedStat(ECharacterStatType Stat);
	void CutBasics();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_Opportunist : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_Opportunist();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_SilentExecution : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_SilentExecution();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_SecondWind : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_SecondWind();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_KitingInstinct : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_KitingInstinct();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_CircularMovement : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_CircularMovement();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_FanRhythm : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_FanRhythm();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_SpellExposure : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_SpellExposure();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_BattleCasting : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_BattleCasting();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_FlowState : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_FlowState();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_BattleResolve : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_BattleResolve();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_DivineRevelation : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_DivineRevelation();
};
UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API UPassive_BloodCovenant : public UClassPassive
{
	GENERATED_BODY()
public:
	UPassive_BloodCovenant();
};
