#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DashNebulaProfile.generated.h"

UCLASS(BlueprintType)
class PATHFINDEROTHEREARTH_API UDashNebulaProfile : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Material")
	TObjectPtr<class UMaterialInterface> Material = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Palette")
	FLinearColor DeepColor = FLinearColor(0.025f,0.006f,0.14f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Palette")
	FLinearColor MainColor = FLinearColor(0.36f,0.04f,0.9f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Palette")
	FLinearColor HighlightColor = FLinearColor(0.15f,0.9f,1.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Palette")
	bool bUseWeaponMainColor = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cast", meta=(ClampMin="0"))
	float FillTime = 0.11f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cast", meta=(ClampMin="0"))
	float BurnTime = 0.26f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cast", meta=(ClampMin="0"))
	float CastOpacity = 0.82f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cast", meta=(ClampMin="0"))
	float CastIntensity = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trail", meta=(ClampMin="0"))
	float Spacing = 110.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trail", meta=(ClampMin="0"))
	float HoldTime = 0.07f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trail", meta=(ClampMin="0"))
	float DissolveTime = 0.42f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trail", meta=(ClampMin="1",ClampMax="20"))
	int32 ImageCount = 10;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trail", meta=(ClampMin="0"))
	float ImageOpacity = 0.42f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trail", meta=(ClampMin="0"))
	float ImageIntensity = 1.35f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Trail")
	bool bCameraFade = true;
};
