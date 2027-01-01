// Dash overlay and pose trail selected by the equipped dash row in DT_CombatFX.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/PathfinderTypes.h"
#include "DashNebulaComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPoseableMeshComponent;
class USkeletalMeshComponent;
class USkillComponent;

/** One after image: a frozen copy of the character's pose. */
USTRUCT()
struct FNebulaAfterImage
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UPoseableMeshComponent> Mesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BodyMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GasMaterial;

	float Age = 0.0f;
	bool bActive = false;
};

UCLASS(ClassGroup = (FX), meta = (BlueprintSpawnableComponent, DisplayName = "Dash Nebula"))
class PATHFINDEROTHEREARTH_API UDashNebulaComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDashNebulaComponent();

	/** Plays the effect from where the character is now. Runs on its own for the Dash slot; callable for other movement skills. */
	UFUNCTION(BlueprintCallable, Category = "Dash Nebula")
	void BeginDashFX();

	/** Stops leaving after images and burns the nebula off the character. Safe to call when nothing is playing. */
	UFUNCTION(BlueprintCallable, Category = "Dash Nebula")
	void EndDashFX();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** M_NebulaDash. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Dash Nebula")
	TObjectPtr<UMaterialInterface> NebulaMaterial;

	/** Used only when the weapon row has no FX Color (alpha 0). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Dash Nebula")
	FLinearColor FallbackColor = FLinearColor(0.36f, 0.04f, 0.9f);

	/** Distance between after images, in cm. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Dash Nebula|After Images", meta = (ClampMin = "40.0"))
	float ImageSpacing = 110.0f;

	/** Seconds an after image stays whole before it starts to dissolve. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Dash Nebula|After Images", meta = (ClampMin = "0.0"))
	float ImageHoldTime = 0.07f;

	/** Seconds an after image takes to dissolve. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Dash Nebula|After Images", meta = (ClampMin = "0.05"))
	float ImageDissolveTime = 0.42f;

	/** Most after images alive at once. The oldest is reused when they run out. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Dash Nebula|After Images", meta = (ClampMin = "3", ClampMax = "20"))
	int32 MaxImages = 10;

	/** Seconds for the nebula to climb from the feet to the head on cast. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Dash Nebula|Cast", meta = (ClampMin = "0.01"))
	float CastFillTime = 0.11f;

	/** Seconds for the nebula to burn off the character after the dash. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Dash Nebula|Cast", meta = (ClampMin = "0.05"))
	float CastDissolveTime = 0.26f;

private:
	enum class ECastPhase : uint8 { Off, On, Dissolving };

	/** Safety stop, longer than any dash in the game. */
	static constexpr float MaxDashTime = 6.0f;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> SourceMesh;

	UPROPERTY(Transient)
	TObjectPtr<USkillComponent> Skills;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CastMaterial;

	/** Whatever overlay the character had before the dash, put back afterwards. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> PreviousOverlay;

	UPROPERTY(Transient)
	TArray<FNebulaAfterImage> Images;

	FLinearColor Color = FLinearColor::White;
	FVector NextImageLocation = FVector::ZeroVector;
	float DashTime = 0.0f;
	float DissolveTime = 0.0f;
	int32 NextImage = 0;
	bool bLeavingImages = false;
	bool bFirstImagePending = false;
	/** Started by the Dash slot: ends when that skill ends. */
	bool bFollowingDashSkill = false;
	ECastPhase CastPhase = ECastPhase::Off;

	UFUNCTION()
	void HandleSkillActivated(ESkillSlot Slot);

	FLinearColor FindWeaponColor() const;
	void CreateImages();
	bool PrepareProfile();
	void ApplyPalette(UMaterialInstanceDynamic* Instance) const;
	UPROPERTY(Transient)
	TObjectPtr<class UDashNebulaProfile> Profile;
	TWeakObjectPtr<class USkillBase> TrackedDash;
	void LeaveImagesAlongPath();
	void PlaceImage(const FVector& Location);
	void UpdateImages(float DeltaTime);
	void UpdateCast(float DeltaTime);
	void RemoveCastOverlay();
};
