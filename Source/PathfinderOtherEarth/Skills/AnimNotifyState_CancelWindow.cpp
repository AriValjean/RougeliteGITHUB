// AnimNotifyState_CancelWindow.cpp

#include "AnimNotifyState_CancelWindow.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"

UAnimNotifyState_CancelWindow::UAnimNotifyState_CancelWindow()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(80, 200, 120); // green bar in the montage timeline
#endif
}

FString UAnimNotifyState_CancelWindow::GetNotifyName_Implementation() const
{
	return TEXT("Cancel Window");
}

void UAnimNotifyState_CancelWindow::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (!bCancelOnMovementInput || !MeshComp)
	{
		return;
	}

	// Only real, player-controlled pawns (the editor preview mesh has no pawn).
	const APawn* Pawn = Cast<APawn>(MeshComp->GetOwner());
	if (!Pawn || !Pawn->IsLocallyControlled())
	{
		return;
	}

	// Movement input is still collected during root-motion montages, so this reads the
	// player's WASD / stick even while the montage is driving the character.
	if (Pawn->GetLastMovementInputVector().SizeSquared() < FMath::Square(MinInputSize))
	{
		return;
	}

	// The window only cancels the montage it lives in.
	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);
	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (!Montage || !AnimInstance || !AnimInstance->Montage_IsPlaying(Montage))
	{
		return;
	}

	// Stopping fires the montage's blending-out event, so whatever started it
	// (e.g. the dash skill) ends normally and hands control back to movement.
	AnimInstance->Montage_Stop(BlendOutTime, Montage);
}
