// BossCinematicComponent.cpp

#include "EnemyAI/BossCinematicComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/InputBufferComponent.h"
#include "Combat/KnockdownComponent.h"
#include "Enemies/EnemyInfoComponent.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "Skills/SkillComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/DecalComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DefaultLevelSequenceInstanceData.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MovieScene.h"
#include "MovieSceneSequencePlaybackSettings.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogBossCinematic, Log, All);

namespace
{
	/** The chest star: the same tag the Boss Fight component uses for the pressure meter. */
	const FName StarTag(TEXT("PressureGlow"));

	/** The binding with this tag in a Level Sequence is swapped for the boss. */
	const FName BossBindingTag(TEXT("Boss"));

	float Ease(float Alpha, float From, float To)
	{
		return FMath::SmoothStep(From, To, Alpha);
	}
}

UBossCinematicComponent::UBossCinematicComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After the Boss Fight component and the animation, so what is set here is what is drawn.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UBossCinematicComponent::BeginPlay()
{
	Super::BeginPlay();
	Body = Cast<ACharacter>(GetOwner());
	if (Body && Body->GetMesh())
	{
		MeshHome = Body->GetMesh()->GetRelativeLocation();
		if (IntroSequence)
		{
			SetRise(0.f);
		}
	}
}

void UBossCinematicComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The boss can disappear in the middle of a moment (level change, giving up). Nothing may stay behind.
	Moment = EBossMoment::None;
	StopCamera();
	UnlockPlayer();
	HideSkipHint();
	EndSlowMotion();
	if (Night > 0.f)
	{
		Night = 0.f;
		ApplyNight();
	}
	if (Mandala)
	{
		Mandala->DestroyComponent();
	}
	if (StarDome)
	{
		StarDome->DestroyComponent();
	}
	Super::EndPlay(EndPlayReason);
}

double UBossCinematicComponent::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

// ======================================================================
// The three moments
// ======================================================================

bool UBossCinematicComponent::PlayIntro()
{
	if (!HasIntro() || IsPlaying() || !Body)
	{
		// No intro after all: he stands there and his health bar shows.
		SetRise(1.f);
		if (UEnemyInfoComponent* Info = UEnemyInfoComponent::FindEnemyInfo(GetOwner()))
		{
			Info->ShowScreenHealthBar();
		}
		return false;
	}
	if (bIntroSequenceMovesBody)
	{
		SetRise(1.f);
	}
	Begin(EBossMoment::Intro, Boss.IntroTime, IntroSequence);

	FindDayLights();
	NightTarget = 1.f;
	NightFadeTime = FMath::Max(0.1f, Boss.IntroTime * 0.4f);

	if (MandalaMaterial)
	{
		MandalaMID = UMaterialInstanceDynamic::Create(MandalaMaterial, this);
		MandalaMID->SetScalarParameterValue(TEXT("Progress"), 0.f);
		MandalaMID->SetScalarParameterValue(TEXT("Opacity"), 1.f);
		MandalaOpacity = 1.f;
		bMandalaFading = false;
		Mandala = UGameplayStatics::SpawnDecalAtLocation(this, MandalaMID, FVector(300.f, MandalaRadius, MandalaRadius), GetFeet(), FRotator(-90.f, 0.f, 0.f));
	}
	if (CanSkip())
	{
		ShowSkipHint();
	}
	return true;
}

bool UBossCinematicComponent::PlayPhaseChange()
{
	if (!PhaseChangeSequence || Boss.PhaseChangeTime <= 0.f || !Body)
	{
		ShatterShell();
		return false;
	}
	Begin(EBossMoment::PhaseChange, Boss.PhaseChangeTime, PhaseChangeSequence);
	return true;
}

bool UBossCinematicComponent::PlayFinalBlow()
{
	const UHealthComponent* PlayerHealth = UHealthComponent::FindHealthComponent(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!HasFinalBlow() || !Body)
	{
		NightTarget = 0.f;
		return false;
	}
	// Both died at once: the run is over, so the camera stays with the player.
	const bool bPlayerDead = !PlayerHealth || PlayerHealth->IsDead();
	Begin(EBossMoment::FinalBlow, Boss.FinalBlowTime, bPlayerDead ? nullptr : FinalBlowSequence.Get());
	if (!bPlayerDead)
	{
		StartSlowMotion();
	}
	return true;
}

bool UBossCinematicComponent::Replay(EBossMoment Which)
{
	if (IsPlaying() || !Body)
	{
		return false;
	}
	bReplay = true;
	bool bPlaying = false;
	if (Which == EBossMoment::Intro)
	{
		SetRise(0.f);
		bPlaying = PlayIntro();
	}
	else if (Which == EBossMoment::FinalBlow)
	{
		bPlaying = PlayFinalBlow();
	}
	bReplay &= bPlaying;
	return bPlaying;
}

float UBossCinematicComponent::GetProgress() const
{
	return IsPlaying() ? FMath::Clamp(static_cast<float>((Now() - MomentStart) / FMath::Max(0.05f, MomentTime)), 0.f, 1.f) : 0.f;
}

void UBossCinematicComponent::Begin(EBossMoment NewMoment, float Seconds, ULevelSequence* Sequence)
{
	if (IsPlaying())
	{
		Finish(true);
	}
	Moment = NewMoment;
	MomentStart = Now();
	MomentTime = Seconds;
	PassedMarks = 0;
	LockPlayer();
	StartCamera(Sequence, Seconds);
	UE_LOG(LogBossCinematic, Log, TEXT("%s: %s, %.1f s."), *GetNameSafe(GetOwner()), *UEnum::GetDisplayValueAsText(NewMoment).ToString(), Seconds);
	OnMomentStarted.Broadcast(NewMoment, Seconds);
}

void UBossCinematicComponent::Finish(bool bSkipped)
{
	const EBossMoment Old = Moment;
	// Everything the moment was going to do is done now, also when it was cut short.
	switch (Old)
	{
	case EBossMoment::Intro:       UpdateIntro(1.f);       break;
	case EBossMoment::PhaseChange: UpdatePhaseChange(1.f); break;
	case EBossMoment::FinalBlow:   UpdateFinalBlow(1.f);   break;
	default: break;
	}
	Moment = EBossMoment::None;
	StopCamera();
	UnlockPlayer();
	HideSkipHint();
	EndSlowMotion();

	// Only replayed: he isn't really dead, so he gets everything back.
	if (bReplay && Old == EBossMoment::FinalBlow && Body && Body->GetMesh())
	{
		Body->GetMesh()->SetVisibility(true, true);
		for (UActorComponent* Component : GetOwner()->GetComponentsByTag(UPrimitiveComponent::StaticClass(), StarTag))
		{
			CastChecked<UPrimitiveComponent>(Component)->SetVisibility(true);
		}
		if (UAnimInstance* Anim = Body->GetMesh()->GetAnimInstance())
		{
			Anim->StopAllMontages(0.2f);
		}
		NightTarget = 1.f;
		NightFadeTime = 1.f;
	}
	bReplay = false;
	OnMomentEnded.Broadcast(Old, bSkipped);
}

void UBossCinematicComponent::SkipIntro()
{
	if (Moment == EBossMoment::Intro)
	{
		NightFadeTime = 0.5f;
		Finish(true);
	}
}

void UBossCinematicComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Real seconds: game time itself is slowed down.
	if (bSlowMotion && GetWorld()->GetRealTimeSeconds() >= SlowMotionEnds)
	{
		EndSlowMotion();
	}

	if (IsPlaying())
	{
		const float Alpha = GetProgress();
		if (Alpha >= 1.f || (Moment == EBossMoment::Intro && CanSkip() && IsSkipPressed()))
		{
			if (Alpha < 1.f)
			{
				SkipIntro();
			}
			else
			{
				Finish();
			}
		}
		else if (Moment == EBossMoment::Intro)
		{
			UpdateIntro(Alpha);
		}
		else if (Moment == EBossMoment::PhaseChange)
		{
			UpdatePhaseChange(Alpha);
		}
		else
		{
			UpdateFinalBlow(Alpha);
		}
	}

	UpdateNight(DeltaTime);
	UpdateMandala(DeltaTime);
}

bool UBossCinematicComponent::Passed(int32 Index, float Alpha, float At)
{
	const uint32 Mark = 1u << Index;
	if (Alpha < At || (PassedMarks & Mark) != 0)
	{
		return false;
	}
	PassedMarks |= Mark;
	return true;
}

// Night falls and the pattern spreads, he rises, the star lights up, name and health bar. The times are in DT_BossesCPP.
void UBossCinematicComponent::UpdateIntro(float Alpha)
{
	if (MandalaMID)
	{
		MandalaMID->SetScalarParameterValue(TEXT("Progress"), Ease(Alpha, 0.05f, 0.45f));
	}
	if (!bIntroSequenceMovesBody)
	{
		if (Passed(0, Alpha, Boss.IntroRiseStart))
		{
			SpawnEffect(RiseEffect, GetFeet());
		}
		SetRise(Alpha >= 1.f ? 1.f : Ease(Alpha, Boss.IntroRiseStart, Boss.IntroRiseEnd));
	}
	SetGlow(Alpha >= 1.f ? 0.f : Ease(Alpha, Boss.IntroStarAt, Boss.IntroStarAt + 0.13f) * (1.f - Ease(Alpha, 0.9f, 1.f)));
	if (Passed(1, Alpha, Boss.IntroHealthBarAt))
	{
		if (UEnemyInfoComponent* Info = UEnemyInfoComponent::FindEnemyInfo(GetOwner()))
		{
			Info->ShowScreenHealthBar();
		}
		// Seen from here on, so quitting in the first seconds doesn't count.
		const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
		if (UPathfinderMetaSubsystem* Meta = GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr)
		{
			Meta->RecordIntroSeen(GetBossId());
		}
	}
	bMandalaFading |= Alpha >= Boss.IntroPatternFadesAt;
}

// The star grows brighter while the camera moves in, then the shell shatters.
void UBossCinematicComponent::UpdatePhaseChange(float Alpha)
{
	const float Break = Boss.ShellBreaksAt;
	SetGlow(Alpha >= 1.f ? 0.f : (Alpha < Break ? Ease(Alpha, 0.f, Break) : 1.f - Ease(Alpha, FMath::Min(Break + 0.1f, 0.95f), 1.f)));
	if (Passed(0, Alpha, Break))
	{
		ShatterShell();
		SpawnEffect(BurstEffect, GetChest());
	}
}

// The star breaks, he falls, starlight rises, the sky clears, the body is gone.
void UBossCinematicComponent::UpdateFinalBlow(float Alpha)
{
	if (Passed(0, Alpha, Boss.StarBreaksAt))
	{
		SpawnEffect(BurstEffect, GetChest());
		for (UActorComponent* Component : GetOwner()->GetComponentsByTag(UPrimitiveComponent::StaticClass(), StarTag))
		{
			CastChecked<UPrimitiveComponent>(Component)->SetVisibility(false);
		}
	}
	if (Passed(1, Alpha, Boss.FallsAt) && !bFinalBlowSequenceMovesBody && KneelAnimation && Body && Body->GetMesh())
	{
		if (UAnimInstance* Anim = Body->GetMesh()->GetAnimInstance())
		{
			Anim->PlaySlotAnimationAsDynamicMontage(KneelAnimation, AnimationSlot, 0.6f, 0.2f, 1.f, 100, 0.f);
		}
	}
	if (Passed(2, Alpha, Boss.StarlightAt))
	{
		SpawnEffect(StarlightEffect, GetFeet());
	}
	if (Passed(3, Alpha, Boss.SkyClearsAt))
	{
		NightTarget = 0.f;
		NightFadeTime = FMath::Max(0.1f, MomentTime * (0.9f - Boss.SkyClearsAt)) /* clear at 0.9 */;
	}
	if (Passed(4, Alpha, Boss.BodyGoneAt) && Body)
	{
		SpawnEffect(BurstEffect, GetChest());
		Body->GetMesh()->SetVisibility(false, true);
	}
}

// ======================================================================
// Camera
// ======================================================================

void UBossCinematicComponent::StartCamera(ULevelSequence* Sequence, float Seconds)
{
	StopCamera();
	if (!Sequence || !Body)
	{
		return;
	}
	FMovieSceneSequencePlaybackSettings Settings;
	Settings.FinishCompletionStateOverride = EMovieSceneCompletionModeOverride::ForceRestoreState;
	ALevelSequenceActor* NewActor = nullptr;
	SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(this, Sequence, Settings, NewActor);
	SequenceActor = NewActor;
	if (!SequencePlayer || !SequenceActor)
	{
		UE_LOG(LogBossCinematic, Warning, TEXT("%s: couldn't play %s, so the camera stays with the player."), *GetNameSafe(GetOwner()), *Sequence->GetName());
		return;
	}
	// Filmed around 0, 0, 0: moves it to where the boss stands now.
	SequenceActor->bOverrideInstanceData = true;
	if (UDefaultLevelSequenceInstanceData* Data = Cast<UDefaultLevelSequenceInstanceData>(SequenceActor->DefaultInstanceData))
	{
		Data->TransformOriginActor = nullptr;
		Data->TransformOrigin = FTransform(FRotator(0.f, Body->GetActorRotation().Yaw, 0.f), GetFeet());
	}
	// Animations, effects and sounds made for him in the sequence go to the boss standing here.
	const UMovieScene* Scene = Sequence->GetMovieScene();
	if (Scene && Scene->AllTaggedBindings().Contains(BossBindingTag))
	{
		SequenceActor->SetBindingByTag(BossBindingTag, { Body.Get() });
	}
	const float Length = static_cast<float>(SequencePlayer->GetDuration().AsSeconds());
	SequencePlayer->SetPlayRate(Length > 0.f ? Length / FMath::Max(0.05f, Seconds) : 1.f);
	SequencePlayer->Play();
}

void UBossCinematicComponent::StopCamera()
{
	if (SequencePlayer)
	{
		SequencePlayer->Stop(); // gives the view back to the player
	}
	if (IsValid(SequenceActor))
	{
		SequenceActor->Destroy();
	}
	SequencePlayer = nullptr;
	SequenceActor = nullptr;
}

// ======================================================================
// The player
// ======================================================================

void UBossCinematicComponent::LockPlayer()
{
	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (bPlayerLocked || !Player)
	{
		return;
	}
	bPlayerLocked = true;
	LockedPlayer = Player;
	if (USkillComponent* Skills = Player->FindComponentByClass<USkillComponent>())
	{
		Skills->CancelTargeting();
		Skills->AddStateTag(TAG_State_Cinematic);
	}
	if (UInputBufferComponent* Buffer = UInputBufferComponent::FindInputBuffer(Player))
	{
		Buffer->ClearBuffer();
	}
	Player->StopJumping();
	if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
	{
		Movement->SetJumpAllowed(false);
	}
	if (APlayerController* Controller = Cast<APlayerController>(Player->GetController()))
	{
		// Both are counted by the engine, so a knockdown at the same time doesn't get in the way.
		Controller->SetIgnoreMoveInput(true);
		Controller->SetIgnoreLookInput(true);
		LockedController = Controller;
	}
}

void UBossCinematicComponent::UnlockPlayer()
{
	if (!bPlayerLocked)
	{
		return;
	}
	bPlayerLocked = false;
	if (APlayerController* Controller = LockedController.Get())
	{
		Controller->SetIgnoreMoveInput(false);
		Controller->SetIgnoreLookInput(false);
	}
	if (ACharacter* Player = LockedPlayer.Get())
	{
		if (USkillComponent* Skills = Player->FindComponentByClass<USkillComponent>())
		{
			Skills->RemoveStateTag(TAG_State_Cinematic);
		}
		const UKnockdownComponent* Knockdown = UKnockdownComponent::FindKnockdown(Player);
		if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement(); Movement && !(Knockdown && Knockdown->IsKnockedDown()))
		{
			Movement->SetJumpAllowed(true);
		}
	}
	LockedController.Reset();
	LockedPlayer.Reset();
}

bool UBossCinematicComponent::CanSkip() const
{
	const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const UPathfinderMetaSubsystem* Meta = GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
	// While the hint is up: the first intro becomes "seen" halfway through, but stays unskippable.
	return Moment == EBossMoment::Intro && (SkipHint.IsValid() || (PassedMarks == 0 && Meta && Meta->HasSeenIntro(GetBossId())));
}

bool UBossCinematicComponent::IsSkipPressed() const
{
	const APlayerController* Controller = LockedController.Get();
	return Controller && (Controller->WasInputKeyJustPressed(EKeys::SpaceBar) || Controller->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom));
}

void UBossCinematicComponent::ShowSkipHint()
{
	HideSkipHint();
	SkipHint = SNew(SBox)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 60.f, 48.f))
		.Visibility(EVisibility::HitTestInvisible)
		[
			SNew(STextBlock)
			.Text(NSLOCTEXT("BossCinematic", "Skip", "Space: Skip"))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 18))
			.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.8f))
			.ShadowOffset(FVector2D(1.0, 1.0))
		];
	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
	{
		Viewport->AddViewportWidgetContent(SkipHint.ToSharedRef(), 100);
	}
}

void UBossCinematicComponent::HideSkipHint()
{
	if (!SkipHint.IsValid())
	{
		return;
	}
	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
	{
		Viewport->RemoveViewportWidgetContent(SkipHint.ToSharedRef());
	}
	SkipHint.Reset();
}

// ======================================================================
// The boss
// ======================================================================

FVector UBossCinematicComponent::GetFeet() const
{
	return Body ? Body->GetActorLocation() - FVector(0.f, 0.f, Body->GetSimpleCollisionHalfHeight()) : FVector::ZeroVector;
}

FVector UBossCinematicComponent::GetChest() const
{
	return Body ? Body->GetActorLocation() + FVector(0.f, 0.f, Body->GetSimpleCollisionHalfHeight() * 0.4f) : FVector::ZeroVector;
}

FName UBossCinematicComponent::GetBossId() const
{
	const UEnemyInfoComponent* Info = UEnemyInfoComponent::FindEnemyInfo(GetOwner());
	return Info ? Info->GetEnemyId() : NAME_None;
}

void UBossCinematicComponent::SetRise(float Alpha)
{
	if (!Body || !Body->GetMesh() || (Alpha >= 1.f && !bUnderground))
	{
		return;
	}
	bUnderground = Alpha < 1.f;
	const float Depth = RiseDepth / FMath::Max(0.01f, Body->GetActorScale3D().Z);
	Body->GetMesh()->SetRelativeLocation(MeshHome - FVector(0.f, 0.f, Depth * (1.f - Alpha)));
}

void UBossCinematicComponent::SetGlow(float Glow) const
{
	for (UActorComponent* Component : GetOwner()->GetComponentsByTag(UMeshComponent::StaticClass(), StarTag))
	{
		CastChecked<UMeshComponent>(Component)->SetScalarParameterValueOnMaterials(TEXT("Glow"), Glow);
	}
}

void UBossCinematicComponent::ShatterShell()
{
	USkeletalMeshComponent* Mesh = Body ? Body->GetMesh() : nullptr;
	for (int32 Index = 0; Mesh && Index < Phase2Materials.Num(); ++Index)
	{
		if (Phase2Materials[Index])
		{
			Mesh->SetMaterial(Index, Phase2Materials[Index]);
		}
	}
}

void UBossCinematicComponent::SpawnEffect(UNiagaraSystem* Effect, const FVector& Location) const
{
	if (Effect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Location);
	}
}

// ======================================================================
// Night
// ======================================================================

void UBossCinematicComponent::FindDayLights()
{
	if (DayLights.Num() > 0 || SkyLight.IsValid())
	{
		return;
	}
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		if (ULightComponent* Light = It->GetLightComponent())
		{
			DayLights.Add({ Light, Light->Intensity, Light->GetLightColor() });
		}
	}
	for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
	{
		SkyLight = It->GetLightComponent();
		DaySkyLight = SkyLight.IsValid() ? SkyLight->Intensity : 1.f;
	}
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
	{
		Fog = It->GetComponent();
		DayFog = Fog.IsValid() ? Fog->FogDensity : 0.f;
	}

	if (StarDomeMaterial && StarDomeMesh)
	{
		StarDomeMID = UMaterialInstanceDynamic::Create(StarDomeMaterial, this);
		StarDomeMID->SetScalarParameterValue(TEXT("Night"), 0.f);
		StarDome = NewObject<UStaticMeshComponent>(GetOwner());
		StarDome->SetStaticMesh(StarDomeMesh);
		StarDome->SetMaterial(0, StarDomeMID);
		StarDome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		StarDome->SetCanEverAffectNavigation(false);
		StarDome->SetCastShadow(false);
		StarDome->RegisterComponent();
		StarDome->SetWorldTransform(FTransform(FQuat::Identity, GetFeet(), FVector(StarDomeRadius / 50.f)));
	}
}

void UBossCinematicComponent::UpdateNight(float DeltaTime)
{
	if (Night == NightTarget)
	{
		return;
	}
	Night = FMath::FInterpConstantTo(Night, NightTarget, DeltaTime, 1.f / FMath::Max(0.05f, NightFadeTime));
	ApplyNight();
}

void UBossCinematicComponent::ApplyNight()
{
	const float Alpha = Ease(Night, 0.f, 1.f);
	for (const FDayLight& Day : DayLights)
	{
		if (ULightComponent* Light = Day.Light.Get())
		{
			Light->SetIntensity(Day.Intensity * FMath::Lerp(1.f, NightSun, Alpha));
			Light->SetLightColor(FMath::Lerp(Day.Color, Day.Color * NightColor, Alpha));
		}
	}
	if (SkyLight.IsValid())
	{
		SkyLight->SetIntensity(DaySkyLight * FMath::Lerp(1.f, NightSkyLight, Alpha));
	}
	if (Fog.IsValid())
	{
		Fog->SetFogDensity(DayFog * FMath::Lerp(1.f, NightFog, Alpha));
	}
	if (StarDomeMID)
	{
		StarDomeMID->SetScalarParameterValue(TEXT("Night"), Alpha);
	}
	if (StarDome)
	{
		StarDome->SetVisibility(Alpha > 0.f);
	}
}

void UBossCinematicComponent::UpdateMandala(float DeltaTime)
{
	if (!bMandalaFading || !Mandala)
	{
		return;
	}
	// Gone before the first red mark can appear on the same ground.
	MandalaOpacity -= DeltaTime / 1.2f;
	if (MandalaOpacity <= 0.f)
	{
		Mandala->DestroyComponent();
		Mandala = nullptr;
		MandalaMID = nullptr;
		return;
	}
	MandalaMID->SetScalarParameterValue(TEXT("Opacity"), MandalaOpacity);
}

// ======================================================================
// Slow motion
// ======================================================================

void UBossCinematicComponent::StartSlowMotion()
{
	if (Boss.SlowMotionTime <= 0.f)
	{
		return;
	}
	bSlowMotion = true;
	SlowMotionEnds = GetWorld()->GetRealTimeSeconds() + Boss.SlowMotionTime;
	UGameplayStatics::SetGlobalTimeDilation(this, FMath::Clamp(Boss.SlowMotionSpeed, 0.05f, 1.f));
}

void UBossCinematicComponent::EndSlowMotion()
{
	if (bSlowMotion)
	{
		bSlowMotion = false;
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	}
}
