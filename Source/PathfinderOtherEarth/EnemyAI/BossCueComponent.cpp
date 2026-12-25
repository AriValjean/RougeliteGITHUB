// BossCueComponent.cpp

#include "EnemyAI/BossCueComponent.h"
#include "Combat/CombatShakeSubsystem.h"
#include "Combat/HealthComponent.h"
#include "Combat/HitReactionComponent.h"
#include "EnemyAI/BossCinematicComponent.h"
#include "EnemyAI/BossFightComponent.h"
#include "Settings/PathfinderGameUserSettings.h"
#include "UI/PathfinderUISettings.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Debug/DebugDrawService.h"
#include "Engine/Canvas.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundConcurrency.h"

DEFINE_LOG_CATEGORY_STATIC(LogBossCue, Log, All);

static TAutoConsoleVariable<int32> CVarBossCues(
	TEXT("Boss.Cues"),
	0,
	TEXT("1 = show on the right side which cue of DT_BossCuesCPP plays, and which moments of the fight have none. 0 = off."),
	ECVF_Cheat);

namespace
{
	/** Fade when something is cut short: long enough not to click. */
	constexpr float CutFade = 0.2f;

	constexpr int32 MaxDebugLines = 12;
	constexpr double DebugLineTime = 6.0;

	bool IsWarningTrigger(EBossCueTrigger Trigger)
	{
		return Trigger == EBossCueTrigger::Warning || Trigger == EBossCueTrigger::Mark || Trigger == EBossCueTrigger::Opening;
	}
}

UBossCueComponent::UBossCueComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

// ======================================================================
// Setup
// ======================================================================

void UBossCueComponent::BeginPlay()
{
	Super::BeginPlay();
	Body = Cast<ACharacter>(GetOwner());
	Fight = GetOwner()->FindComponentByClass<UBossFightComponent>();
	Cinematic = GetOwner()->FindComponentByClass<UBossCinematicComponent>();
	if (!Body || !Fight)
	{
		UE_LOG(LogBossCue, Warning, TEXT("%s: the Boss Cue component needs a Boss Fight component."), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
		return;
	}

	const UPathfinderUISettings* UISettings = UPathfinderUISettings::Get();
	EffectClass = UISettings->SfxSoundClass.LoadSynchronous();
	MusicClass = UISettings->MusicSoundClass.LoadSynchronous();

	if (CuesTable)
	{
		CuesTable->ForeachRow<FBossCueRow>(TEXT("Boss Cue"), [this](const FName& Id, const FBossCueRow& Row)
		{
			if (Row.Boss == Fight->GetBossName())
			{
				Cues.Add({ Id, Row });
			}
		});
	}
	UE_LOG(LogBossCue, Log, TEXT("%s: %d cues loaded."), *GetNameSafe(GetOwner()), Cues.Num());

	Fight->OnFightStarted.AddUniqueDynamic(this, &UBossCueComponent::HandleFightStarted);
	Fight->OnMoveStarted.AddUniqueDynamic(this, &UBossCueComponent::HandleMoveStarted);
	Fight->OnMarkShown.AddUniqueDynamic(this, &UBossCueComponent::HandleMarkShown);
	Fight->OnMoveHit.AddUniqueDynamic(this, &UBossCueComponent::HandleMoveHit);
	Fight->OnPlayerHit.AddUniqueDynamic(this, &UBossCueComponent::HandlePlayerHit);
	Fight->OnOpeningStarted.AddUniqueDynamic(this, &UBossCueComponent::HandleOpening);
	Fight->OnPatternCut.AddUniqueDynamic(this, &UBossCueComponent::HandlePatternCut);
	Fight->OnPhaseChanging.AddUniqueDynamic(this, &UBossCueComponent::HandlePhaseChanging);
	if (Cinematic)
	{
		Cinematic->OnMomentStarted.AddUniqueDynamic(this, &UBossCueComponent::HandleMomentStarted);
		Cinematic->OnMomentEnded.AddUniqueDynamic(this, &UBossCueComponent::HandleMomentEnded);
	}
	if (UHitReactionComponent* Reactions = UHitReactionComponent::FindHitReactions(GetOwner()))
	{
		Reactions->OnPoiseBroken.AddUniqueDynamic(this, &UBossCueComponent::HandlePoiseBroken);
	}
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(GetOwner()))
	{
		Health->OnDamaged.AddUniqueDynamic(this, &UBossCueComponent::HandleDamaged);
		Health->OnDeath.AddUniqueDynamic(this, &UBossCueComponent::HandleDeath);
	}
#if !UE_BUILD_SHIPPING
	DrawHandle = UDebugDrawService::Register(TEXT("Game"), FDebugDrawDelegate::CreateUObject(this, &UBossCueComponent::DrawDebug));
#endif
}

void UBossCueComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (DrawHandle.IsValid())
	{
		UDebugDrawService::Unregister(DrawHandle);
		DrawHandle.Reset();
	}
	// Single sounds may finish. Music never stops by itself, so it can't be left behind.
	bMusicWaiting = false;
	StopMusic();
	Super::EndPlay(EndPlayReason);
}

double UBossCueComponent::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

ACharacter* UBossCueComponent::GetPlayer() const
{
	return UGameplayStatics::GetPlayerCharacter(this, 0);
}

bool UBossCueComponent::IsMoment(EBossCueTrigger Trigger)
{
	return Trigger == EBossCueTrigger::Intro || Trigger == EBossCueTrigger::PhaseChange || Trigger == EBossCueTrigger::FinalBlow;
}

EBossCueTrigger UBossCueComponent::GetTrigger(EBossMoment Moment)
{
	return Moment == EBossMoment::Intro ? EBossCueTrigger::Intro
		: Moment == EBossMoment::PhaseChange ? EBossCueTrigger::PhaseChange : EBossCueTrigger::FinalBlow;
}

// ======================================================================
// What happens in the fight
// ======================================================================

void UBossCueComponent::HandleFightStarted()
{
	PlayCues(EBossCueTrigger::Start, NAME_None, FVector::ZeroVector);
	bMusicWaiting = true;
	PlayerHealth = UHealthComponent::FindHealthComponent(GetPlayer());
	if (PlayerHealth.IsValid())
	{
		PlayerHealth->OnDeath.AddUniqueDynamic(this, &UBossCueComponent::HandlePlayerDeath);
	}
}

void UBossCueComponent::HandleMoveStarted(FName Move, float Seconds)
{
	PlayCues(EBossCueTrigger::Warning, Move, GetOwner()->GetActorLocation());
}

void UBossCueComponent::HandleMarkShown(FName Move, FVector Location)
{
	PlayCues(EBossCueTrigger::Mark, Move, Location);
}

void UBossCueComponent::HandleMoveHit(FName Move, FVector Location)
{
	PlayCues(EBossCueTrigger::Hit, Move, Location);
}

void UBossCueComponent::HandlePlayerHit(FName Move, FVector Location)
{
	PlayCues(EBossCueTrigger::HitPlayer, Move, Location);
}

void UBossCueComponent::HandleOpening(float Seconds)
{
	PlayCues(EBossCueTrigger::Opening, NAME_None, GetOwner()->GetActorLocation());
}

void UBossCueComponent::HandlePatternCut()
{
	CutShort(&IsWarningTrigger);
}

void UBossCueComponent::HandlePoiseBroken(EHitDirection Direction, AActor* Attacker)
{
	PlayCues(EBossCueTrigger::Stagger, NAME_None, GetOwner()->GetActorLocation());
}

void UBossCueComponent::HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage)
{
	PlayCues(EBossCueTrigger::Hurt, NAME_None, GetOwner()->GetActorLocation());
}

void UBossCueComponent::HandlePhaseChanging(int32 Phase)
{
	if (USoundBase* Next = Fight->GetBossRow().MusicPhase2; Next && !bMusicWaiting)
	{
		StopMusic();
		StartMusic(Next);
	}
}

void UBossCueComponent::HandleDeath(AActor* Killer)
{
	PlayCues(EBossCueTrigger::Defeated, NAME_None, GetOwner()->GetActorLocation());
	bMusicWaiting = false;
	StopMusic();
	bVictoryWaiting = !PlayerHealth.IsValid() || !PlayerHealth->IsDead();
}

void UBossCueComponent::HandlePlayerDeath(AActor* Killer)
{
	bMusicWaiting = false;
	bVictoryWaiting = false;
	StopMusic();
}

void UBossCueComponent::HandleMomentStarted(EBossMoment Moment, float Seconds)
{
	PlayCues(GetTrigger(Moment), NAME_None, GetOwner()->GetActorLocation());
}

void UBossCueComponent::HandleMomentEnded(EBossMoment Moment, bool bSkipped)
{
	const EBossCueTrigger Trigger = GetTrigger(Moment);
	if (!bSkipped)
	{
		// A cue at the very end is due in the same frame the moment stops.
		TArray<FPendingCue> Due;
		for (const FPendingCue& Entry : Pending)
		{
			if (Cues[Entry.Cue].Row.Trigger == Trigger)
			{
				Due.Add(Entry);
			}
		}
		Pending.RemoveAll([this, Trigger](const FPendingCue& Entry) { return Cues[Entry.Cue].Row.Trigger == Trigger; });
		for (const FPendingCue& Entry : Due)
		{
			PlayCue(Entry.Cue, Entry.Mark);
		}
		return;
	}
	CutShort([Trigger](EBossCueTrigger Other) { return Other == Trigger; });
}

// ======================================================================
// Cues
// ======================================================================

void UBossCueComponent::PlayCues(EBossCueTrigger Trigger, FName Move, FVector MarkLocation)
{
	bool bFound = false;
	for (int32 Index = 0; Index < Cues.Num(); ++Index)
	{
		const FBossCueRow& Row = Cues[Index].Row;
		if (Row.Trigger != Trigger || (Row.Phase > 0 && Row.Phase != Fight->GetPhase()) || (!Row.Move.IsNone() && Row.Move != Move))
		{
			continue;
		}
		bFound = true;
		if (Now() < Cues[Index].ReadyTime || FMath::FRand() > Row.Chance)
		{
			continue;
		}
		Cues[Index].ReadyTime = Now() + Row.Cooldown;
		if (IsMoment(Trigger) || Row.Delay > 0.f)
		{
			Pending.Add({ Index, Now() + Row.Delay, MarkLocation });
		}
		else
		{
			PlayCue(Index, MarkLocation);
		}
	}
	if (!bFound && CVarBossCues.GetValueOnGameThread() != 0)
	{
		const FString When = UEnum::GetDisplayValueAsText(Trigger).ToString();
		Report(Move.IsNone() ? When : FString::Printf(TEXT("%s (%s)"), *When, *Move.ToString()), true);
	}
}

void UBossCueComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	for (int32 Index = 0; Index < Pending.Num();)
	{
		const FPendingCue Entry = Pending[Index];
		const FBossCueRow& Row = Cues[Entry.Cue].Row;
		const bool bDue = IsMoment(Row.Trigger) ? Cinematic && Cinematic->IsPlaying() && Cinematic->GetProgress() >= Row.MomentAt : Now() >= Entry.Time;
		if (!bDue)
		{
			++Index;
			continue;
		}
		Pending.RemoveAt(Index);
		PlayCue(Entry.Cue, Entry.Mark);
	}
	Running.RemoveAll([](const FRunningSound& Sound) { return !Sound.Audio.IsValid() || !Sound.Audio->IsPlaying(); });
	UpdateMusic();
}

void UBossCueComponent::PlayCue(int32 Index, const FVector& Mark)
{
	FCue& Cue = Cues[Index];
	++PlayedCount;
	PlayCueSound(Cue, Mark);
	PlayCueEffect(Cue, Mark);
	PlayCueShake(Cue, Mark);
	if (Cue.Row.Montage)
	{
		Body->PlayAnimMontage(Cue.Row.Montage);
	}
	if (CVarBossCues.GetValueOnGameThread() != 0)
	{
		const USoundBase* Sound = Cue.Row.Sounds.IsValidIndex(Cue.LastSound) ? Cue.Row.Sounds[Cue.LastSound].Get() : nullptr;
		FString What;
		for (const UObject* Part : TArray<const UObject*>{ Sound, Cue.Row.Effect, Cue.Row.CameraShake.Get(), Cue.Row.Montage })
		{
			What += Part ? TEXT("  ") + Part->GetName() : FString();
		}
		Report(Cue.Id.ToString() + (What.IsEmpty() ? FString(TEXT("  (row is empty)")) : What), What.IsEmpty());
	}
}

USceneComponent* UBossCueComponent::FindPlace(const FBossCueRow& Row, const FVector& Mark, FVector& OutLocation) const
{
	USceneComponent* Follow = nullptr;
	OutLocation = Body->GetActorLocation();
	switch (Row.Place)
	{
	case EBossCuePlace::Boss:
		if (!Row.Socket.IsNone() && Body->GetMesh() && Body->GetMesh()->DoesSocketExist(Row.Socket))
		{
			Follow = Body->GetMesh();
			OutLocation = Body->GetMesh()->GetSocketLocation(Row.Socket);
		}
		else
		{
			Follow = Body->GetRootComponent();
		}
		break;
	case EBossCuePlace::Mark:
		OutLocation = Mark;
		break;
	case EBossCuePlace::Player:
		if (const ACharacter* Player = GetPlayer())
		{
			Follow = Player->GetRootComponent();
			OutLocation = Player->GetActorLocation();
		}
		break;
	default:
		OutLocation.Z -= Body->GetSimpleCollisionHalfHeight();
		break;
	}
	return Row.bFollow ? Follow : nullptr;
}

void UBossCueComponent::PlayCueSound(FCue& Cue, const FVector& Mark)
{
	const FBossCueRow& Row = Cue.Row;
	if (Row.Sounds.IsEmpty())
	{
		return;
	}
	// Any sound but the last one.
	int32 Pick = FMath::RandHelper(Row.Sounds.Num());
	if (Row.Sounds.Num() > 1 && Pick == Cue.LastSound)
	{
		Pick = (Pick + FMath::RandRange(1, Row.Sounds.Num() - 1)) % Row.Sounds.Num();
	}
	Cue.LastSound = Pick;

	if (Row.bVoice && Voice.IsValid())
	{
		Voice->FadeOut(0.05f, 0.f);
	}
	FVector Location;
	USceneComponent* Follow = FindPlace(Row, Mark, Location);
	const bool bEverywhere = Row.Place == EBossCuePlace::Everywhere;
	UAudioComponent* Audio = PlaySound(Row.Sounds[Pick], Row.bVoice && VoiceClass ? VoiceClass.Get() : EffectClass.Get(), Row.Volume,
		FMath::FRandRange(FMath::Min(Row.PitchMin, Row.PitchMax), FMath::Max(Row.PitchMin, Row.PitchMax)), bEverywhere ? nullptr : &Location, Follow,
		Follow && Follow == Body->GetMesh() ? Row.Socket : NAME_None, Row.bVoice ? VoiceConcurrency.Get() : EffectConcurrency.Get(), 0.f);
	if (Audio)
	{
		Running.Add({ Audio, Row.Trigger });
		if (Row.bVoice)
		{
			Voice = Audio;
		}
	}
}

UAudioComponent* UBossCueComponent::PlaySound(USoundBase* Sound, USoundClass* SoundClass, float Volume, float Pitch, const FVector* At,
	USceneComponent* Follow, FName Socket, USoundConcurrency* Concurrency, float FadeIn)
{
	UWorld* World = GetWorld();
	if (!Sound || !World || World->bIsTearingDown)
	{
		return nullptr;
	}
	UAudioComponent* Audio = NewObject<UAudioComponent>(World->GetWorldSettings());
	Audio->SetSound(Sound);
	Audio->bAutoActivate = false;
	Audio->bAutoDestroy = true;
	Audio->bAllowSpatialization = At != nullptr;
	Audio->bIsUISound = false;
	Audio->SoundClassOverride = SoundClass;
	Audio->SetVolumeMultiplier(Volume);
	Audio->SetPitchMultiplier(Pitch);
	if (Concurrency)
	{
		Audio->ConcurrencySet.Add(Concurrency);
	}
	if (At)
	{
		Audio->AttenuationSettings = Attenuation;
		Audio->SetWorldLocation(*At);
	}
	Audio->RegisterComponentWithWorld(World);
	if (Follow)
	{
		Audio->AttachToComponent(Follow, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
	}
	if (FadeIn > 0.f)
	{
		Audio->FadeIn(FadeIn);
	}
	else
	{
		Audio->Play();
	}
	return Audio;
}

void UBossCueComponent::PlayCueEffect(const FCue& Cue, const FVector& Mark)
{
	const FBossCueRow& Row = Cue.Row;
	if (!Row.Effect)
	{
		return;
	}
	FVector Location;
	USceneComponent* Follow = FindPlace(Row, Mark, Location);
	const FRotator Facing(0.f, Body->GetActorRotation().Yaw, 0.f);
	Location += Facing.RotateVector(Row.EffectOffset);
	const FVector Scale(Row.EffectScale);
	if (Follow)
	{
		UNiagaraFunctionLibrary::SpawnSystemAttached(Row.Effect, Follow, Follow == Body->GetMesh() ? Row.Socket : NAME_None, Location, Facing, Scale,
			EAttachLocation::KeepWorldPosition, true, ENCPoolMethod::None);
	}
	else
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Row.Effect, Location, Facing, Scale);
	}
}

void UBossCueComponent::PlayCueShake(const FCue& Cue, const FVector& Mark)
{
	const FBossCueRow& Row = Cue.Row;
	const ACharacter* Player = GetPlayer();
	const APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
	if (!Row.CameraShake || !Controller || !Controller->PlayerCameraManager)
	{
		return;
	}
	float Scale = Row.ShakeScale * GetDefault<UCombatFeedbackSettings>()->GlobalShakeScale;
	if (const UPathfinderGameUserSettings* UserSettings = UPathfinderGameUserSettings::GetPathfinderGameUserSettings())
	{
		Scale *= UserSettings->GetCameraShakeScale();
	}
	if (Row.ShakeRange > 0.f)
	{
		FVector Location;
		FindPlace(Row, Mark, Location);
		Scale *= FMath::Clamp(1.f - static_cast<float>(FVector::Dist(Location, Player->GetActorLocation())) / Row.ShakeRange, 0.f, 1.f);
	}
	if (Scale > KINDA_SMALL_NUMBER)
	{
		Controller->PlayerCameraManager->StartCameraShake(Row.CameraShake, Scale);
	}
}

void UBossCueComponent::CutShort(TFunctionRef<bool(EBossCueTrigger)> Which)
{
	Pending.RemoveAll([this, &Which](const FPendingCue& Entry) { return Which(Cues[Entry.Cue].Row.Trigger); });
	for (const FRunningSound& Sound : Running)
	{
		if (Sound.Audio.IsValid() && Which(Sound.Trigger))
		{
			Sound.Audio->FadeOut(CutFade, 0.f);
		}
	}
}

// ======================================================================
// Music
// ======================================================================

void UBossCueComponent::UpdateMusic()
{
	const FBossRow& Row = Fight->GetBossRow();
	const EBossMoment Moment = Cinematic ? Cinematic->GetMoment() : EBossMoment::None;
	if (bMusicWaiting && (Moment != EBossMoment::Intro || Cinematic->GetProgress() >= Row.MusicAt))
	{
		bMusicWaiting = false;
		StartMusic(Fight->GetPhase() >= 2 && Row.MusicPhase2 ? Row.MusicPhase2 : Row.MusicPhase1);
	}
	if (bVictoryWaiting && (Moment != EBossMoment::FinalBlow || Cinematic->GetProgress() >= Row.VictoryAt))
	{
		bVictoryWaiting = false;
		PlaySound(Row.VictorySound, MusicClass, Row.MusicVolume, 1.f, nullptr, nullptr, NAME_None, nullptr, 0.f);
	}
}

void UBossCueComponent::StartMusic(USoundBase* Sound)
{
	const FBossRow& Row = Fight->GetBossRow();
	Music = PlaySound(Sound, MusicClass, Row.MusicVolume, 1.f, nullptr, nullptr, NAME_None, nullptr, Row.MusicFadeIn);
}

void UBossCueComponent::StopMusic()
{
	if (Music.IsValid())
	{
		Music->FadeOut(Fight ? FMath::Max(0.05f, Fight->GetBossRow().MusicFadeOut) : CutFade, 0.f);
	}
	Music.Reset();
}

// ======================================================================
// Debug
// ======================================================================

void UBossCueComponent::Report(const FString& Text, bool bNothing)
{
	UE_LOG(LogBossCue, Log, TEXT("%s%s"), bNothing ? TEXT("nothing set: ") : TEXT("played: "), *Text);
	DebugLines.Insert({ Text, Now(), bNothing }, 0);
	if (DebugLines.Num() > MaxDebugLines)
	{
		DebugLines.Pop();
	}
}

void UBossCueComponent::DrawDebug(UCanvas* Canvas, APlayerController* PlayerController)
{
	DebugLines.RemoveAll([this](const FDebugLine& Line) { return Now() - Line.Time > DebugLineTime; });
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	// Every play window calls this: only draw in our own world.
	if (!Canvas || !Font || DebugLines.IsEmpty() || CVarBossCues.GetValueOnGameThread() == 0
		|| (PlayerController && PlayerController->GetWorld() != GetWorld()))
	{
		return;
	}
	const float Scale = FMath::Max(0.75f, Canvas->ClipY / 1080.f * 1.5f);
	const float RowHeight = Font->GetMaxCharHeight() * Scale * 1.1f;
	for (int32 Index = 0; Index < DebugLines.Num(); ++Index)
	{
		const FDebugLine& Line = DebugLines[Index];
		const FString Text = Line.bNothing ? TEXT("nothing set: ") + Line.Text : Line.Text;
		const float X = Canvas->ClipX - Font->GetStringSize(*Text) * Scale - 20.f * Scale;
		FCanvasTextItem Item(FVector2D(X, Canvas->ClipY * 0.35f + Index * RowHeight), FText::FromString(Text), Font,
			Line.bNothing ? FLinearColor(0.7f, 0.7f, 0.7f) : FLinearColor(0.45f, 1.f, 0.5f));
		Item.Scale = FVector2D(Scale, Scale);
		Item.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(Item);
	}
}
