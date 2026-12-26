// CameraViewSubsystem.cpp
// Console commands (not compiled into Shipping builds):
//
//   Camera.View.Current      The main camera, as set up in BP_PlayerCharacter (the game starts on this).
//                            Since 2026-12-26 that is the Returnal view.
//   Camera.View.Original     The main camera before 2026-12-26: centered.
//   Camera.View.ROR2         Risk of Rain 2: far back, high, centered, looks further up and down.
//   Camera.View.Returnal     Offset, with room to see the fight.
//   Camera.View.GodOfWar     Close and tight over the shoulder.
//   Camera.View.EldenRing    Centered, low, narrow field of view.
//   Camera.View.Wide         Offset, further back.
//   Camera.View.High         Centered, pulled back and up for crowds.
//
//   Camera.Swap              Right shoulder <-> left shoulder (offset views only).
//   Camera.Set <Distance|Side|Height|FOV> <number>
//                            Changes one number live. Picking a view again resets it.
//   Camera.Print             Shows the numbers in use.
//
// Drop into: Source/PathfinderOtherEarth/Core/CameraViewSubsystem.cpp

#include "Core/CameraViewSubsystem.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogCameraView, Log, All);

namespace CameraViews
{
	/** Seconds the camera takes to move to another view. */
	constexpr float GlideDuration = 0.35f;

	/**
	 * BP_PlayerCharacter's mouse wheel zoom clamps Target Arm Length to 100-350. A longer view keeps the arm at 350
	 * and gets the rest from Socket Offset X, so the wheel can't cut it short (and still zooms).
	 */
	constexpr float MaxArmLength = 350.f;

	struct FEntry
	{
		const TCHAR* Name;
		FCameraViewNumbers Numbers;
	};

	/** Distance, Side, Height, Field Of View, Pitch Limit. "Current" isn't here: it is read from the Blueprint. */
	static const FEntry Entries[] =
	{
		// BP_PlayerCharacter's camera until 2026-12-26 (Target Arm Length 350, Socket Offset Z 70, camera at -60 / 0 / 34).
		{ TEXT("Original"),  {  410.f,  0.f, 112.f, 90.f,  0.f } },

		// Numbers from RoR2's survivor modding template (10 m back, 0.8 + 1.37 m up, 70 degrees);
		// field of view 60 vertical = about 91 horizontal on a 16:9 screen.
		{ TEXT("ROR2"),      { 1000.f,  0.f, 217.f, 91.f, 70.f } },

		// The user's pick for the main camera (2026-12-26): BP_PlayerCharacter holds the same numbers.
		{ TEXT("Returnal"),  {  340.f, 60.f,  85.f, 90.f,  0.f } },

		// First guess, tune by feel.
		{ TEXT("GodOfWar"),  {  210.f, 55.f,  65.f, 75.f,  0.f } },

		// Defaults of Elden Ring's LockCamParam: 4 m back, 1.42 m above the feet (the capsule's middle is at 0.9 m),
		// field of view 43 vertical = 70 horizontal.
		{ TEXT("EldenRing"), {  400.f,  0.f,  52.f, 70.f,  0.f } },

		// First guesses, tune by feel.
		{ TEXT("Wide"),      {  410.f, 85.f, 105.f, 90.f,  0.f } },
		{ TEXT("High"),      {  480.f,  0.f, 160.f, 90.f,  0.f } },
	};

	/** On screen and in the log. */
	static void Say(const FString& Text)
	{
		UE_LOG(LogCameraView, Log, TEXT("%s"), *Text);
		if (GEngine)
		{
			// A fixed key, so a new message replaces the old one.
			constexpr uint64 MessageKey = 0xCA3E7A;
			GEngine->AddOnScreenDebugMessage(MessageKey, 6.f, FColor::Cyan, Text);
		}
	}
}

// ---------------------------------------------------------------- Lifetime / tick

void UCameraViewSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bReady = true;
}

void UCameraViewSubsystem::Deinitialize()
{
	bReady = false;
	Super::Deinitialize();
}

ETickableTickType UCameraViewSubsystem::GetTickableTickType() const
{
	// The class default object must never tick.
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

UWorld* UCameraViewSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

TStatId UCameraViewSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCameraViewSubsystem, STATGROUP_Tickables);
}

void UCameraViewSubsystem::Tick(float DeltaTime)
{
	APlayerController* Controller = nullptr;
	APawn* Pawn = nullptr;
	USpringArmComponent* Arm = nullptr;
	UCameraComponent* Camera = nullptr;
	if (!FindRig(Controller, Pawn, Arm, Camera))
	{
		return;
	}

	// New pawn (first level, or after a portal): remember its own setup, then put the picked view back on.
	if (KnownPawn.Get() != Pawn)
	{
		KnownPawn = Pawn;
		OriginalRig = ReadRig(*Arm, *Camera);
		OriginalPitchMin = Controller->PlayerCameraManager->ViewPitchMin;
		OriginalPitchMax = Controller->PlayerCameraManager->ViewPitchMax;
		bGliding = false;

		if (!bUseOriginal || bLeftShoulder)
		{
			ApplyView(true);
		}
		return;
	}

	if (!bGliding)
	{
		return;
	}

	GlideTime += DeltaTime;
	const float Alpha = FMath::SmoothStep(0.f, 1.f, GlideTime / CameraViews::GlideDuration);
	const FRigValues Target = GetTargetRig(*Arm);

	FRigValues Now;
	Now.ArmLength = FMath::Lerp(GlideStart.ArmLength, Target.ArmLength, Alpha);
	Now.SocketOffset = FMath::Lerp(GlideStart.SocketOffset, Target.SocketOffset, Alpha);
	Now.TargetOffset = FMath::Lerp(GlideStart.TargetOffset, Target.TargetOffset, Alpha);
	Now.CameraLocation = FMath::Lerp(GlideStart.CameraLocation, Target.CameraLocation, Alpha);
	Now.FieldOfView = FMath::Lerp(GlideStart.FieldOfView, Target.FieldOfView, Alpha);
	WriteRig(Now, *Arm, *Camera);

	// Done: stop writing, so the mouse wheel zoom and Sniper's Nest have the camera to themselves again.
	if (GlideTime >= CameraViews::GlideDuration)
	{
		bGliding = false;
	}
}

// ---------------------------------------------------------------- The camera arm

bool UCameraViewSubsystem::FindRig(APlayerController*& OutController, APawn*& OutPawn, USpringArmComponent*& OutArm,
	UCameraComponent*& OutCamera) const
{
	const UGameInstance* GameInstance = GetGameInstance();
	OutController = GameInstance ? GameInstance->GetFirstLocalPlayerController() : nullptr;
	OutPawn = OutController ? OutController->GetPawn() : nullptr;

	// Wait for Begin Play: BP_PlayerCharacter sets its look up / down limit there.
	if (!OutPawn || !OutPawn->HasActorBegunPlay() || !OutController->PlayerCameraManager)
	{
		return false;
	}

	OutArm = OutPawn->FindComponentByClass<USpringArmComponent>();
	if (!OutArm)
	{
		return false;
	}

	// The camera ON the arm. BP_PlayerCharacter has a second one on its capsule, which must not be picked.
	TInlineComponentArray<UCameraComponent*> Cameras(OutPawn);
	for (UCameraComponent* Candidate : Cameras)
	{
		if (Candidate && Candidate->GetAttachParent() == OutArm)
		{
			OutCamera = Candidate;
			return true;
		}
	}
	return false;
}

UCameraViewSubsystem::FRigValues UCameraViewSubsystem::ReadRig(const USpringArmComponent& Arm, const UCameraComponent& Camera)
{
	FRigValues Values;
	Values.ArmLength = Arm.TargetArmLength;
	Values.SocketOffset = Arm.SocketOffset;
	Values.TargetOffset = Arm.TargetOffset;
	Values.CameraLocation = Camera.GetRelativeLocation();
	Values.FieldOfView = Camera.FieldOfView;
	return Values;
}

void UCameraViewSubsystem::WriteRig(const FRigValues& Values, USpringArmComponent& Arm, UCameraComponent& Camera)
{
	Arm.TargetArmLength = Values.ArmLength;
	Arm.SocketOffset = Values.SocketOffset;
	Arm.TargetOffset = Values.TargetOffset;
	Camera.SetRelativeLocation(Values.CameraLocation);
	Camera.SetFieldOfView(Values.FieldOfView);
}

FCameraViewNumbers UCameraViewSubsystem::ToNumbers(const FRigValues& Values, const USpringArmComponent& Arm)
{
	FCameraViewNumbers Result;
	Result.Distance = Values.ArmLength - Values.SocketOffset.X - Values.CameraLocation.X;
	Result.Side = Values.SocketOffset.Y + Values.CameraLocation.Y;
	Result.Height = Arm.GetRelativeLocation().Z + Values.TargetOffset.Z + Values.SocketOffset.Z + Values.CameraLocation.Z;
	Result.FieldOfView = Values.FieldOfView;
	return Result;
}

UCameraViewSubsystem::FRigValues UCameraViewSubsystem::GetTargetRig(const USpringArmComponent& Arm) const
{
	FRigValues Values;
	if (bUseOriginal)
	{
		Values = OriginalRig;
		if (bLeftShoulder)
		{
			Values.SocketOffset.Y *= -1.f;
			Values.CameraLocation.Y *= -1.f;
		}
		return Values;
	}

	Values.ArmLength = FMath::Min(Numbers.Distance, CameraViews::MaxArmLength);

	// Side and any extra distance turn with the camera (Socket Offset). Height lifts the point the camera
	// orbits around (Target Offset, world space), which is how RoR2 and Elden Ring do it.
	Values.SocketOffset = FVector(Values.ArmLength - Numbers.Distance, bLeftShoulder ? -Numbers.Side : Numbers.Side, 0.f);
	Values.TargetOffset = FVector(0.f, 0.f, Numbers.Height - Arm.GetRelativeLocation().Z);

	// The camera sits exactly on the arm's end, so the wall check covers the whole distance.
	Values.CameraLocation = FVector::ZeroVector;
	Values.FieldOfView = Numbers.FieldOfView;
	return Values;
}

void UCameraViewSubsystem::ApplyView(bool bInstant)
{
	APlayerController* Controller = nullptr;
	APawn* Pawn = nullptr;
	USpringArmComponent* Arm = nullptr;
	UCameraComponent* Camera = nullptr;

	// No camera yet (loading): Tick puts the view on when the new pawn is ready.
	if (!FindRig(Controller, Pawn, Arm, Camera) || KnownPawn.Get() != Pawn)
	{
		return;
	}

	const bool bOwnLimit = !bUseOriginal && Numbers.PitchLimit > 0.f;
	Controller->PlayerCameraManager->ViewPitchMin = bOwnLimit ? -Numbers.PitchLimit : OriginalPitchMin;
	Controller->PlayerCameraManager->ViewPitchMax = bOwnLimit ? Numbers.PitchLimit : OriginalPitchMax;

	if (bInstant)
	{
		WriteRig(GetTargetRig(*Arm), *Arm, *Camera);
		bGliding = false;
		return;
	}

	GlideStart = ReadRig(*Arm, *Camera);
	GlideTime = 0.f;
	bGliding = true;
}

// ---------------------------------------------------------------- Commands

bool UCameraViewSubsystem::SetView(FName ViewName)
{
	if (ViewName == FName(TEXT("Current")))
	{
		bUseOriginal = true;
	}
	else
	{
		const CameraViews::FEntry* Found = nullptr;
		for (const CameraViews::FEntry& Entry : CameraViews::Entries)
		{
			if (ViewName == FName(Entry.Name))
			{
				Found = &Entry;
				break;
			}
		}
		if (!Found)
		{
			return false;
		}
		Numbers = Found->Numbers;
		bUseOriginal = false;
	}

	CurrentView = ViewName;
	ApplyView(false);
	CameraViews::Say(FString::Printf(TEXT("Camera view: %s"), *CurrentView.ToString()));
	return true;
}

void UCameraViewSubsystem::SwapShoulder()
{
	const float Side = bUseOriginal ? OriginalRig.SocketOffset.Y + OriginalRig.CameraLocation.Y : Numbers.Side;
	if (FMath::IsNearlyZero(Side))
	{
		CameraViews::Say(FString::Printf(TEXT("Camera.Swap: %s is centered, there is no shoulder to swap."), *CurrentView.ToString()));
		return;
	}
	bLeftShoulder = !bLeftShoulder;
	ApplyView(false);
	CameraViews::Say(bLeftShoulder ? TEXT("Camera: left shoulder") : TEXT("Camera: right shoulder"));
}

bool UCameraViewSubsystem::SetNumber(const FString& NumberName, float Value)
{
	FCameraViewNumbers NewNumbers = Numbers;
	if (bUseOriginal)
	{
		// Tuning "Current": start from the Blueprint's own numbers.
		APlayerController* Controller = nullptr;
		APawn* Pawn = nullptr;
		USpringArmComponent* Arm = nullptr;
		UCameraComponent* Camera = nullptr;
		if (!FindRig(Controller, Pawn, Arm, Camera) || KnownPawn.Get() != Pawn)
		{
			CameraViews::Say(TEXT("Camera.Set: the player's camera was not found."));
			return true;
		}
		NewNumbers = ToNumbers(OriginalRig, *Arm);
	}

	if (NumberName.Equals(TEXT("Distance"), ESearchCase::IgnoreCase))
	{
		NewNumbers.Distance = FMath::Clamp(Value, 100.f, 2000.f);
	}
	else if (NumberName.Equals(TEXT("Side"), ESearchCase::IgnoreCase))
	{
		NewNumbers.Side = FMath::Clamp(Value, -300.f, 300.f);
	}
	else if (NumberName.Equals(TEXT("Height"), ESearchCase::IgnoreCase))
	{
		NewNumbers.Height = FMath::Clamp(Value, -50.f, 600.f);
	}
	else if (NumberName.Equals(TEXT("FOV"), ESearchCase::IgnoreCase))
	{
		NewNumbers.FieldOfView = FMath::Clamp(Value, 30.f, 120.f);
	}
	else
	{
		return false;
	}

	Numbers = NewNumbers;
	bUseOriginal = false;
	ApplyView(false);
	CameraViews::Say(FString::Printf(TEXT("%s (edited): Distance %.0f, Side %.0f, Height %.0f, FOV %.0f"), *CurrentView.ToString(),
		Numbers.Distance, bLeftShoulder ? -Numbers.Side : Numbers.Side, Numbers.Height, Numbers.FieldOfView));
	return true;
}

void UCameraViewSubsystem::PrintView() const
{
	APlayerController* Controller = nullptr;
	APawn* Pawn = nullptr;
	USpringArmComponent* Arm = nullptr;
	UCameraComponent* Camera = nullptr;
	if (!FindRig(Controller, Pawn, Arm, Camera))
	{
		CameraViews::Say(TEXT("Camera.Print: the player's camera was not found."));
		return;
	}

	const FCameraViewNumbers Real = ToNumbers(ReadRig(*Arm, *Camera), *Arm);
	FString Text = FString::Printf(TEXT("%s: Distance %.0f, Side %.0f, Height %.0f, FOV %.0f, look limit %.0f to %.0f"),
		*CurrentView.ToString(), Real.Distance, Real.Side, Real.Height, Real.FieldOfView,
		Controller->PlayerCameraManager->ViewPitchMin, Controller->PlayerCameraManager->ViewPitchMax);

	// The screen should show the arm's camera. If it is somewhere else, the spare camera on the capsule is being used.
	// (Not checked while something else is filming, like a boss intro.)
	if (Controller->GetViewTarget() == Pawn
		&& FVector::Dist(Controller->PlayerCameraManager->GetCameraLocation(), Camera->GetComponentLocation()) > 50.f)
	{
		Text += TEXT("\nWARNING: the screen is not using the camera on the arm (the spare 'Camera' in BP_PlayerCharacter?).");
	}
	CameraViews::Say(Text);
}

#if !UE_BUILD_SHIPPING

namespace CameraViews
{
	static UCameraViewSubsystem* Find(const UWorld* World)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		UCameraViewSubsystem* Views = GameInstance ? GameInstance->GetSubsystem<UCameraViewSubsystem>() : nullptr;
		if (!Views)
		{
			UE_LOG(LogCameraView, Warning, TEXT("Camera commands only work while the game is playing."));
		}
		return Views;
	}

	static FConsoleCommandWithWorldDelegate MakeViewCommand(const TCHAR* ViewName)
	{
		return FConsoleCommandWithWorldDelegate::CreateLambda([ViewName](UWorld* World)
		{
			if (UCameraViewSubsystem* Views = Find(World))
			{
				Views->SetView(FName(ViewName));
			}
		});
	}
}

static FAutoConsoleCommandWithWorld GCameraViewCurrentCommand(TEXT("Camera.View.Current"),
	TEXT("Debug: the main camera, as set up in BP_PlayerCharacter."), CameraViews::MakeViewCommand(TEXT("Current")), ECVF_Cheat);
static FAutoConsoleCommandWithWorld GCameraViewOriginalCommand(TEXT("Camera.View.Original"),
	TEXT("Debug: the centered main camera from before 2026-12-26."), CameraViews::MakeViewCommand(TEXT("Original")), ECVF_Cheat);
static FAutoConsoleCommandWithWorld GCameraViewRor2Command(TEXT("Camera.View.ROR2"),
	TEXT("Debug: Risk of Rain 2 camera (far back, high, centered)."), CameraViews::MakeViewCommand(TEXT("ROR2")), ECVF_Cheat);
static FAutoConsoleCommandWithWorld GCameraViewReturnalCommand(TEXT("Camera.View.Returnal"),
	TEXT("Debug: Returnal style camera (offset, room to see the fight)."), CameraViews::MakeViewCommand(TEXT("Returnal")), ECVF_Cheat);
static FAutoConsoleCommandWithWorld GCameraViewGodOfWarCommand(TEXT("Camera.View.GodOfWar"),
	TEXT("Debug: God of War style camera (close, over the shoulder)."), CameraViews::MakeViewCommand(TEXT("GodOfWar")), ECVF_Cheat);
static FAutoConsoleCommandWithWorld GCameraViewEldenRingCommand(TEXT("Camera.View.EldenRing"),
	TEXT("Debug: Elden Ring style camera (centered, low, narrow view)."), CameraViews::MakeViewCommand(TEXT("EldenRing")), ECVF_Cheat);
static FAutoConsoleCommandWithWorld GCameraViewWideCommand(TEXT("Camera.View.Wide"),
	TEXT("Debug: offset camera, further back."), CameraViews::MakeViewCommand(TEXT("Wide")), ECVF_Cheat);
static FAutoConsoleCommandWithWorld GCameraViewHighCommand(TEXT("Camera.View.High"),
	TEXT("Debug: centered camera, pulled back and up for crowds."), CameraViews::MakeViewCommand(TEXT("High")), ECVF_Cheat);

static FAutoConsoleCommandWithWorld GCameraSwapCommand(TEXT("Camera.Swap"),
	TEXT("Debug: swaps between the right and left shoulder."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (UCameraViewSubsystem* Views = CameraViews::Find(World))
		{
			Views->SwapShoulder();
		}
	}),
	ECVF_Cheat);

static FAutoConsoleCommandWithWorld GCameraPrintCommand(TEXT("Camera.Print"),
	TEXT("Debug: shows the camera's numbers."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (const UCameraViewSubsystem* Views = CameraViews::Find(World))
		{
			Views->PrintView();
		}
	}),
	ECVF_Cheat);

static FAutoConsoleCommandWithWorldAndArgs GCameraSetCommand(TEXT("Camera.Set"),
	TEXT("Debug: changes one camera number. Camera.Set <Distance|Side|Height|FOV> <number>, e.g. Camera.Set Side 70"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UCameraViewSubsystem* Views = CameraViews::Find(World);
		if (!Views)
		{
			return;
		}
		if (Args.Num() < 2 || !Args[1].IsNumeric() || !Views->SetNumber(Args[0], FCString::Atof(*Args[1])))
		{
			CameraViews::Say(TEXT("Use: Camera.Set <Distance|Side|Height|FOV> <number>, e.g. Camera.Set Side 70"));
		}
	}),
	ECVF_Cheat);

#endif // !UE_BUILD_SHIPPING
