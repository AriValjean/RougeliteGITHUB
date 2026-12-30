// HoverWeaponsComponent.cpp

#include "Items/HoverWeaponsComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Core/OutlineSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Items/WeaponBase.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"

namespace
{
	/** Grows a little past full size, then settles. */
	float HoverPopScale(float Alpha)
	{
		constexpr float Overshoot = 1.7f;
		const float Left = Alpha - 1.f;
		return FMath::Max(0.f, 1.f + (Overshoot + 1.f) * Left * Left * Left + Overshoot * Left * Left);
	}
}

UHoverWeaponsComponent::UHoverWeaponsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostPhysics; // after the character has moved this frame

	// The Warrior's three: right, left, middle. Tips up and outward, flat side to the camera.
	auto AddSpot = [this](const FVector& Location, const FRotator& Rotation)
	{
		FHoverWeaponSpot& Spot = Spots.AddDefaulted_GetRef();
		Spot.Location = Location;
		Spot.Rotation = Rotation;
	};
	AddSpot(FVector(-36.0, 46.0, 126.0), FRotator(57.7, 101.0, -80.7));
	AddSpot(FVector(-36.0, -46.0, 126.0), FRotator(57.7, -101.0, 80.7));
	AddSpot(FVector(-44.0, 0.0, 163.0), FRotator(83.2, 180.0, 0.0));
}

void UHoverWeaponsComponent::Setup(UStaticMesh* Mesh, const FAttackSlot& Slot)
{
	SlotData = Slot;
	AActor* WeaponActor = GetOwner();
	if (!Mesh || !WeaponActor || !WeaponActor->GetRootComponent())
	{
		DestroyMeshes();
		return;
	}

	if (Meshes.Num() != Spots.Num())
	{
		DestroyMeshes();
		for (int32 Index = 0; Index < Spots.Num(); ++Index)
		{
			UStaticMeshComponent* Weapon = NewObject<UStaticMeshComponent>(WeaponActor);
			Weapon->SetMobility(EComponentMobility::Movable);
			Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Weapon->SetGenerateOverlapEvents(false);
			Weapon->SetCanEverAffectNavigation(false);
			Weapon->SetUsingAbsoluteLocation(true); // placed in the world every frame, so they can trail behind
			Weapon->SetUsingAbsoluteRotation(true);
			Weapon->SetUsingAbsoluteScale(true);
			Weapon->SetVisibility(false);
			UOutlineSubsystem::MarkMesh(Weapon, EOutlineKind::Hero);
			Weapon->SetupAttachment(WeaponActor->GetRootComponent());
			Weapon->RegisterComponent();
			Meshes.Add(Weapon);
		}
		States.SetNum(Spots.Num());
	}
	for (UStaticMeshComponent* Weapon : Meshes)
	{
		Weapon->SetStaticMesh(Mesh);
	}
}

void UHoverWeaponsComponent::DestroyMeshes()
{
	for (UStaticMeshComponent* Weapon : Meshes)
	{
		if (IsValid(Weapon))
		{
			Weapon->DestroyComponent();
		}
	}
	Meshes.Reset();
	States.Reset();
	NextIndex = 0;
}

void UHoverWeaponsComponent::OnUnregister()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefillTimer);
	}
	OnChanged.Unbind();
	Super::OnUnregister();
}

void UHoverWeaponsComponent::SetShown(bool bInShown)
{
	if (bShown == bInShown)
	{
		return;
	}
	bShown = bInShown;
	bAiming = false;
	if (bShown)
	{
		bFollowing = false; // start on the spots, not where they were put away
		SetComponentTickEnabled(true);
		Refill();
		return;
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefillTimer);
	}
	OnChanged.ExecuteIfBound(); // the tick shrinks them, then switches itself off
}

void UHoverWeaponsComponent::SetAiming(bool bInAiming)
{
	bAiming = bInAiming;

	// Very high attack speed: the next attack starts before they are back. Then they are back now, a shot never waits for them.
	if (bAiming && bShown && States.IsValidIndex(NextIndex) && States[NextIndex].bTaken)
	{
		Refill();
	}
}

FVector UHoverWeaponsComponent::GetNextLocation() const
{
	if (bFollowing && Meshes.IsValidIndex(NextIndex) && Meshes[NextIndex])
	{
		return Meshes[NextIndex]->GetComponentLocation();
	}
	return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
}

void UHoverWeaponsComponent::TakeNext(float PlayRate)
{
	bAiming = false;
	if (!States.IsValidIndex(NextIndex) || !bShown)
	{
		return;
	}
	States[NextIndex].bTaken = true;
	States[NextIndex].Aim = 0.f;
	Meshes[NextIndex]->SetVisibility(false);
	NextIndex = (NextIndex + 1) % States.Num();
	OnChanged.ExecuteIfBound();

	if (NextIndex != 0)
	{
		return; // some are left
	}
	const float Delay = RefillDelay / FMath::Max(0.1f, PlayRate);
	UWorld* World = GetWorld();
	if (World && Delay > 0.f)
	{
		World->GetTimerManager().SetTimer(RefillTimer, this, &UHoverWeaponsComponent::Refill, Delay, false);
	}
	else
	{
		Refill();
	}
}

void UHoverWeaponsComponent::Refill()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefillTimer);
	}
	NextIndex = 0;
	if (Meshes.IsEmpty())
	{
		return;
	}
	for (FHoverWeaponState& State : States)
	{
		State = FHoverWeaponState();
		State.Pop = 0.01f; // grows from here
	}
	PlaceWeapons();

	const AActor* Character = GetOwner() ? GetOwner()->GetOwner() : nullptr;
	for (UStaticMeshComponent* Weapon : Meshes)
	{
		Weapon->SetVisibility(true);
		if (RefillFX && Character && Character->GetRootComponent())
		{
			// On the character, not on the weapon: that one is still tiny, and the burst has to come along when she runs.
			UNiagaraComponent* Burst = UNiagaraFunctionLibrary::SpawnSystemAttached(RefillFX, Character->GetRootComponent(), NAME_None,
				Weapon->GetComponentLocation(), FRotator::ZeroRotator, FVector(RefillFXScale), EAttachLocation::KeepWorldPosition,
				/*bAutoDestroy*/ true, ENCPoolMethod::AutoRelease, /*bAutoActivate*/ true);
			AWeaponBase::ApplyFXColor(Burst, SlotData);
		}
	}
	OnChanged.ExecuteIfBound();
}

void UHoverWeaponsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	BobTime = FMath::Fmod(BobTime + DeltaTime * BobSpeed, 1.f);
	bool bAnyVisible = false;
	for (int32 Index = 0; Index < States.Num(); ++Index)
	{
		FHoverWeaponState& State = States[Index];
		State.Pop = FMath::FInterpConstantTo(State.Pop, bShown ? 1.f : 0.f, DeltaTime, 1.f / FMath::Max(0.01f, PopTime));
		State.Aim = FMath::FInterpConstantTo(State.Aim, bAiming && Index == NextIndex ? 1.f : 0.f, DeltaTime, 1.f / FMath::Max(0.01f, AimTime));
		const bool bVisible = !State.bTaken && State.Pop > 0.f;
		bAnyVisible |= bVisible;
		Meshes[Index]->SetVisibility(bVisible);
	}

	// Where the character stands and faces, a little late.
	const AActor* Character = GetOwner() ? GetOwner()->GetOwner() : nullptr;
	if (Character && bFollowing)
	{
		const ACharacter* AsCharacter = Cast<ACharacter>(Character);
		const FVector Feet = AsCharacter && AsCharacter->GetMesh() ? AsCharacter->GetMesh()->GetComponentLocation() : Character->GetActorLocation();
		FollowLocation = FMath::VInterpTo(FollowLocation, Feet, DeltaTime, FollowSpeed);
		FollowLocation = Feet + (FollowLocation - Feet).GetClampedToMaxSize(MaxTrailDistance);
		FollowRotation = FMath::QInterpTo(FollowRotation, FQuat(FRotator(0.0, Character->GetActorRotation().Yaw, 0.0)), DeltaTime, FollowSpeed);
	}
	PlaceWeapons();

	if (!bShown && !bAnyVisible)
	{
		SetComponentTickEnabled(false);
	}
}

void UHoverWeaponsComponent::PlaceWeapons()
{
	const AActor* Character = GetOwner() ? GetOwner()->GetOwner() : nullptr;
	if (!Character)
	{
		return;
	}
	if (!bFollowing)
	{
		const ACharacter* AsCharacter = Cast<ACharacter>(Character);
		FollowLocation = AsCharacter && AsCharacter->GetMesh() ? AsCharacter->GetMesh()->GetComponentLocation() : Character->GetActorLocation();
		FollowRotation = FQuat(FRotator(0.0, Character->GetActorRotation().Yaw, 0.0));
		bFollowing = true;
	}

	const APawn* Pawn = Cast<APawn>(Character);
	const FQuat AimRotation = (Pawn ? Pawn->GetBaseAimRotation() : Character->GetActorRotation()).Quaternion();
	for (int32 Index = 0; Index < Meshes.Num() && Index < Spots.Num(); ++Index)
	{
		const FHoverWeaponState& State = States[Index];
		const float Bob = BobHeight * FMath::Sin(UE_TWO_PI * (BobTime + static_cast<float>(Index) / Spots.Num()));
		const float Aim = FMath::SmoothStep(0.f, 1.f, State.Aim);
		const FVector Location = FollowLocation + FollowRotation.RotateVector(Spots[Index].Location)
			+ FVector::UpVector * Bob - AimRotation.GetForwardVector() * (AimPullBack * Aim);
		const FQuat Rotation = FQuat::Slerp(FollowRotation * Spots[Index].Rotation.Quaternion(), AimRotation, Aim);
		Meshes[Index]->SetWorldTransform(FTransform(Rotation, Location, FVector(FMath::Max(0.01f, bShown ? HoverPopScale(State.Pop) : State.Pop))));
	}
}
