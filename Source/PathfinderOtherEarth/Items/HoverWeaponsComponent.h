// HoverWeaponsComponent.h
// Weapons that float behind the character and are sent off one by one (the Warrior's three flying blades).
//
// Add it to a class weapon Blueprint (child of BP_WeaponBase). The weapon's ranged slot (left click) is then these floating
// weapons, nothing in the hand: the slot's Weapon Mesh floats on every spot in Spots, and its projectile starts at the next one.
//   - Every shot takes one weapon off the back, in the order of Spots. It does not come back by itself.
//   - Once the last one is gone they all pop back in together after Refill Delay, each with a Refill FX burst.
//   - Weapons put away: they shrink out of sight. Drawn again: all of them pop in.
//   - The next one tips toward the aim while the attack animation plays.
//   - The montage of each shot belongs to a spot (first montage = first spot), so the gesture always fits the weapon that leaves.
//   - They trail behind the character's movement and bob a little. Only looks: no collision, no damage (the projectile does that).
//
// AWeaponBase drives all of it. There is nothing to call from Blueprints.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/PathfinderTypes.h"
#include "HoverWeaponsComponent.generated.h"

class UNiagaraSystem;
class UStaticMesh;
class UStaticMeshComponent;

/** Where one weapon floats. */
USTRUCT(BlueprintType)
struct FHoverWeaponSpot
{
	GENERATED_BODY()

	/** From the character's feet: X = forward, Y = right, Z = up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hover Weapons", meta = (Units = "cm"))
	FVector Location = FVector(-40.0, 0.0, 150.0);

	/** Compared to where the character faces. The weapon's tip is its +X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hover Weapons")
	FRotator Rotation = FRotator(90.0, 0.0, 0.0);
};

UCLASS(ClassGroup = (Weapon), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UHoverWeaponsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHoverWeaponsComponent();

	/** The ranged slot's mesh and colors (weapon equipped, or its slots changed). */
	void Setup(UStaticMesh* Mesh, const FAttackSlot& Slot);

	/** Drawn: all of them pop in. Put away: they shrink out of sight. Same as now = nothing happens. */
	void SetShown(bool bInShown);

	/** The next weapon tips toward the aim (an attack started), or back up (that attack was cancelled). */
	void SetAiming(bool bInAiming);

	/** The next weapon left: hide it. After the last one they all come back (Refill Delay / PlayRate). */
	void TakeNext(float PlayRate);

	/** Which spot leaves next. */
	int32 GetNextIndex() const { return NextIndex; }

	/** Where the next shot starts. */
	FVector GetNextLocation() const;

	/** The floating meshes (some can be hidden), for the aura. */
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetMeshes() const { return Meshes; }

	/** A weapon left or came back. */
	FSimpleDelegate OnChanged;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void OnUnregister() override;

	/** One weapon per spot. They leave in this order. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons")
	TArray<FHoverWeaponSpot> Spots;

	/** Time between the last one leaving and all of them coming back (shorter with more attack speed). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Refill", meta = (ClampMin = "0.0", Units = "s"))
	float RefillDelay = 0.2f;

	/** Played on every weapon that pops in. User parameter "Color" = the slot's FX Color. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Refill", meta = (DisplayName = "Refill FX"))
	TObjectPtr<UNiagaraSystem> RefillFX;

	/** Size of the burst (1 = as made). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Refill", meta = (DisplayName = "Refill FX Scale", ClampMin = "0.05"))
	float RefillFXScale = 1.f;

	/** How long it takes to grow in or shrink away. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Refill", meta = (ClampMin = "0.01", Units = "s"))
	float PopTime = 0.14f;

	/** How quickly they catch up with the character. Lower = they trail further behind. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Movement", meta = (ClampMin = "1.0"))
	float FollowSpeed = 14.f;

	/** They never trail further than this. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxTrailDistance = 22.f;

	/** How far they bob up and down. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float BobHeight = 2.2f;

	/** Bobs per second. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Movement", meta = (ClampMin = "0.0"))
	float BobSpeed = 0.4f;

	/** How long the next weapon takes to tip toward the aim. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Movement", meta = (ClampMin = "0.01", Units = "s"))
	float AimTime = 0.13f;

	/** How far it pulls back while it tips. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hover Weapons|Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float AimPullBack = 13.f;

private:
	/** Every spot full again, each with its burst. */
	void Refill();
	void PlaceWeapons();
	void DestroyMeshes();

	/** What one weapon is doing. */
	struct FHoverWeaponState
	{
		bool bTaken = false; // thrown, waiting for the refill
		float Pop = 0.f;     // 0 = gone, 1 = full size
		float Aim = 0.f;     // 0 = floating, 1 = points at the aim
	};
	TArray<FHoverWeaponState> States;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Meshes;

	FAttackSlot SlotData;
	FTimerHandle RefillTimer;
	int32 NextIndex = 0;
	bool bShown = false;
	bool bAiming = false;

	/** The character's feet and facing, a little late. */
	FVector FollowLocation = FVector::ZeroVector;
	FQuat FollowRotation = FQuat::Identity;
	bool bFollowing = false;
	float BobTime = 0.f;
};
