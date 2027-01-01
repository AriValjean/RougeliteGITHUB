#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CombatFX.generated.h"

UENUM(BlueprintType)
enum class ECombatFXAnchor : uint8
{
	EventPoint, CharacterMesh, RangedWeapon, RangedOffHand, MeleeWeapon, MeleeOffHand
};

UENUM(BlueprintType)
enum class ECombatFXEvent : uint8 { Activation, Release, Impact, End };

USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FCombatFXCue
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<class UNiagaraSystem> System = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ECombatFXAnchor Anchor = ECombatFXAnchor::EventPoint;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Socket = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFollow = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Offset = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FRotator Rotation = FRotator::ZeroRotator;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.01"))
	float Scale = 1.f;
	/** Zero lets a one-shot finish naturally. Set a positive limit for loops. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0"))
	float Lifetime = 0.f;

	void Play(ACharacter* Hero, const FVector& Point, const FRotator& Facing) const;
};

USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FCombatFXRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FCombatFXCue Activation;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FCombatFXCue Release;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FCombatFXCue Impact;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FCombatFXCue End;

	/** Optional body overlay and distance trail for Dash. Empty disables both. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<class UDashNebulaProfile> DashNebulaProfile = nullptr;
};
