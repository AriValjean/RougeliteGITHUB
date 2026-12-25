// KnockdownComponent.cpp

#include "Combat/KnockdownComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/InputBufferComponent.h"
#include "Skills/SkillComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogKnockdown, Log, All);

UKnockdownComponent::UKnockdownComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // only while someone is down
}

void UKnockdownComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(GetOwner()))
	{
		Health->OnDeath.AddUniqueDynamic(this, &UKnockdownComponent::HandleDeath);
	}
}

void UKnockdownComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Release();
	EndSafety();
	Super::EndPlay(EndPlayReason);
}

UKnockdownComponent* UKnockdownComponent::FindKnockdown(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UKnockdownComponent>() : nullptr;
}

double UKnockdownComponent::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

UAnimInstance* UKnockdownComponent::GetAnimInstance() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	return Character && Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
}

bool UKnockdownComponent::KnockDown(float Seconds)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Character);
	if (!Character || bDown || Seconds <= 0.f || (Health && Health->IsDead()))
	{
		return false;
	}

	bDown = true;
	bSafe = true;
	StartTime = Now();
	EndTime = StartTime + FMath::Min(Seconds, LongestKnockdown);
	SetComponentTickEnabled(true);

	// Stop what they were doing, then block everything new. The weapon and the Input Buffer ask the Skill component too.
	if (USkillComponent* Skills = Character->FindComponentByClass<USkillComponent>())
	{
		Skills->InterruptSkills();
		Skills->AddStateTag(TAG_State_KnockedDown);
		Skills->AddStateTag(TAG_State_Protected);
	}
	if (UInputBufferComponent* Buffer = UInputBufferComponent::FindInputBuffer(Character))
	{
		Buffer->ClearBuffer();
	}
	if (UAnimInstance* Anim = GetAnimInstance())
	{
		Anim->StopAllMontages(0.1f);
	}

	Character->StopJumping();
	if (APlayerController* Controller = Cast<APlayerController>(Character->GetController()))
	{
		Controller->SetIgnoreMoveInput(true); // counted by the engine, so it is taken back exactly once in Release
		LockedController = Controller;
	}
	// Looking around stays possible, but the body on the ground doesn't turn with the camera.
	bSavedControllerYaw = Character->bUseControllerRotationYaw;
	Character->bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
	{
		Movement->SetJumpAllowed(false);
		bSavedDesiredRotation = Movement->bUseControllerDesiredRotation;
		Movement->bUseControllerDesiredRotation = false;
	}

	Part = EPart::None;
	PlayPart(EPart::Fall, FallAnimation, 0.f, false);
	UE_LOG(LogKnockdown, Log, TEXT("%s: knocked down for %.1f s."), *GetNameSafe(Character), EndTime - StartTime);
	OnKnockedDown.Broadcast(EndTime - StartTime);
	return true;
}

void UKnockdownComponent::PlayPart(EPart NewPart, UAnimSequenceBase* Animation, float Seconds, bool bLoop)
{
	if (Part == NewPart)
	{
		return;
	}
	Part = NewPart;
	UAnimInstance* Anim = GetAnimInstance();
	if (!Anim || !Animation)
	{
		return;
	}
	const float Length = FMath::Max(0.05f, Animation->GetPlayLength());
	const float Rate = Seconds > 0.f ? Length / Seconds : 1.f;
	// The parts hold their last pose (no early blend out) until the next one starts.
	Anim->PlaySlotAnimationAsDynamicMontage(Animation, AnimationSlot, 0.12f, 0.2f, Rate, bLoop ? 100 : 1, NewPart == EPart::GetUp ? -1.f : 0.f);
}

void UKnockdownComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const double Time = Now();
	if (bDown)
	{
		const double Length = EndTime - StartTime;
		const double GetUpStart = EndTime - FMath::Min<double>(GetUpTime, Length * 0.5);
		if (Time >= EndTime)
		{
			Release();
			SafeUntil = Time + SafeTime;
			OnStoodUp.Broadcast();
		}
		else if (Time >= GetUpStart)
		{
			PlayPart(EPart::GetUp, GetUpAnimation, static_cast<float>(EndTime - GetUpStart), false);
		}
		else if (Part == EPart::Fall && FallAnimation && Time - StartTime >= FallAnimation->GetPlayLength() - 0.12)
		{
			PlayPart(EPart::Ground, GroundAnimation, 0.f, true);
		}
	}
	else if (!bSafe || Time >= SafeUntil)
	{
		EndSafety();
		SetComponentTickEnabled(false);
	}
}

void UKnockdownComponent::Release()
{
	if (!bDown)
	{
		return;
	}
	bDown = false;
	Part = EPart::None;

	if (APlayerController* Controller = LockedController.Get())
	{
		Controller->SetIgnoreMoveInput(false);
	}
	LockedController.Reset();

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}
	if (USkillComponent* Skills = Character->FindComponentByClass<USkillComponent>())
	{
		Skills->RemoveStateTag(TAG_State_KnockedDown);
	}
	Character->bUseControllerRotationYaw = bSavedControllerYaw;
	if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
	{
		Movement->SetJumpAllowed(true);
		Movement->bUseControllerDesiredRotation = bSavedDesiredRotation;
	}
}

void UKnockdownComponent::EndSafety()
{
	if (!bSafe)
	{
		return;
	}
	bSafe = false;
	if (USkillComponent* Skills = GetOwner() ? GetOwner()->FindComponentByClass<USkillComponent>() : nullptr)
	{
		Skills->RemoveStateTag(TAG_State_Protected);
	}
}

void UKnockdownComponent::HandleDeath(AActor* Killer)
{
	Release();
	EndSafety();
	SetComponentTickEnabled(false);
}
