// BossTypes.h
// Data table rows for bosses and elites that fight in patterns (Boss Fight component).
//
//   DT_BossesCPP       one row per boss: phases, distances, pauses, the pressure meter
//   DT_BossMovesCPP    one row per move: shape, warning, reach, damage, push
//   DT_BossPatternsCPP one row per pattern: when it is used, its moves in order, the opening after it
//   DT_BossCuesCPP     one row per cue: a sound, effect, camera shake or animation and when it plays (Boss Cue component)
//
// What each boss does and why is written down in the Claude Doc "Bosses and elites".

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BossTypes.generated.h"

class UAnimMontage;
class UCameraShakeBase;
class UNiagaraSystem;
class USoundBase;

/** What a move hits. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossStrikeShape : uint8
{
	Circle UMETA(DisplayName = "Circle"),        // everything within Reach
	Line   UMETA(DisplayName = "Line"),          // Reach long, Width wide, starting at the boss
	Ring   UMETA(DisplayName = "Growing Ring"),  // after the warning, a ring Width thick grows out to Reach
	Arc    UMETA(DisplayName = "Arc")            // a slice of a circle in front of the boss: weapon swings
};

/** Where a move hits. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossAim : uint8
{
	Boss   UMETA(DisplayName = "At The Boss"),
	Player UMETA(DisplayName = "At The Player")
};

/** What the boss does with its body during the warning. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossMovement : uint8
{
	None UMETA(DisplayName = "Stand"),
	Step UMETA(DisplayName = "Step Toward Player"),
	Leap UMETA(DisplayName = "Leap To The Mark")
};

/** When a pattern is used. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossTrigger : uint8
{
	Close    UMETA(DisplayName = "Player Is Close"),
	Far      UMETA(DisplayName = "Player Is Far"),
	Pressure UMETA(DisplayName = "Pressure Meter Is Full")
};

/** The moment a cue plays. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossCueTrigger : uint8
{
	Start       UMETA(DisplayName = "Fight Starts"),
	Warning     UMETA(DisplayName = "Move: Warning Starts"),   // once per move
	Mark        UMETA(DisplayName = "Move: Mark Appears"),     // once per hit: three falling stars = three times
	Hit         UMETA(DisplayName = "Move: Hit Lands"),        // once per hit, also when it misses the player
	HitPlayer   UMETA(DisplayName = "Move: Player Is Hit"),
	Opening     UMETA(DisplayName = "Opening Starts"),
	Stagger     UMETA(DisplayName = "Boss Is Staggered"),
	Hurt        UMETA(DisplayName = "Boss Takes Damage"),
	Defeated    UMETA(DisplayName = "Boss Is Defeated"),
	Intro       UMETA(DisplayName = "Cinematic: Intro"),
	PhaseChange UMETA(DisplayName = "Cinematic: Phase Change"),
	FinalBlow   UMETA(DisplayName = "Cinematic: Final Blow")
};

/** Where a cue plays. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossCuePlace : uint8
{
	Boss       UMETA(DisplayName = "Boss (Or Its Socket)"),
	Ground     UMETA(DisplayName = "Ground Under The Boss"),
	Mark       UMETA(DisplayName = "Where The Move Hits"),
	Player     UMETA(DisplayName = "Player"),
	Everywhere UMETA(DisplayName = "Everywhere (Sound Without Distance)")
};

/** Row of DT_BossCuesCPP. Everything is optional: leave out what a cue doesn't need. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FBossCueRow : public FTableRowBase
{
	GENERATED_BODY()

	// ---------- When ----------

	/** Row name in DT_BossesCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	FName Boss;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	EBossCueTrigger Trigger = EBossCueTrigger::Hit;

	/** Move triggers only: row name in DT_BossMovesCPP. None = every move. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	FName Move;

	/** 1 or 2 = only in that phase. 0 = both. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When", meta = (ClampMin = "0", ClampMax = "2"))
	int32 Phase = 0;

	/** Seconds after the trigger. Not used by the cinematics. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When", meta = (ClampMin = "0.0", Units = "s"))
	float Delay = 0.f;

	/** Cinematics only: 0 = at the start, 0.5 = halfway, 1 = at the end. Stays in the right place when the length changes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MomentAt = 0.f;

	/** 1 = always, 0.3 = about one time in three. For grunts that shouldn't come with every hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Chance = 1.f;

	/** Seconds before this cue can play again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When", meta = (ClampMin = "0.0", Units = "s"))
	float Cooldown = 0.f;

	// ---------- Where (sound and effect) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Where")
	EBossCuePlace Place = EBossCuePlace::Boss;

	/** Place Boss only: a socket or bone of its body, such as hand_r. None = the middle of the body. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Where")
	FName Socket;

	/** Places Boss and Player: sound and effect move along. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Where")
	bool bFollow = true;

	// ---------- Sound ----------

	/** One of these is picked at random, never the same one twice in a row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TArray<TObjectPtr<USoundBase>> Sounds;

	/** His voice: grunts, roars, spoken lines. A new one replaces the old one, and it has its own volume group. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	bool bVoice = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float Volume = 1.f;

	/** The pitch is picked between these two, so repeats sound different. 1 = as recorded. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "0.1", ClampMax = "4.0"))
	float PitchMin = 0.95f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "0.1", ClampMax = "4.0"))
	float PitchMax = 1.05f;

	// ---------- Effect ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<UNiagaraSystem> Effect = nullptr;

	/** Moves the effect: X = forward, Y = right, Z = up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (Units = "cm"))
	FVector EffectOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0.01"))
	float EffectScale = 1.f;

	// ---------- Camera shake ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> CameraShake;

	/** The player's Camera Shake option is multiplied in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera Shake", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float ShakeScale = 1.f;

	/** Weaker with distance, gone beyond this. 0 = equally strong everywhere. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera Shake", meta = (ClampMin = "0.0", Units = "cm"))
	float ShakeRange = 0.f;

	// ---------- Animation ----------

	/** Played on the boss. For openings, staggers and cinematics. A move's own animation belongs in DT_BossMovesCPP: a montage here would replace it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> Montage = nullptr;
};

/** Row of DT_BossMovesCPP. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FBossMoveRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	EBossStrikeShape Shape = EBossStrikeShape::Circle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	EBossAim Aim = EBossAim::Boss;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	EBossMovement Movement = EBossMovement::None;

	/** Seconds between the start of the warning and the hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.1", Units = "s"))
	float Warning = 1.f;

	/** Circle, Ring and Arc: radius. Line: length. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "10.0", Units = "cm"))
	float Reach = 400.f;

	/** Line: how wide. Ring: how thick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "10.0", Units = "cm"))
	float Width = 300.f;

	/** Arc only: how wide the slice is (180 = everything in front of the boss). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "10.0", ClampMax = "360.0"))
	float ArcAngle = 180.f;

	/** Ring only: seconds the ring needs to reach its full size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.1", Units = "s"))
	float GrowTime = 1.f;

	/** Damage = Attack Damage stat x this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.f;

	/** How far a hit throws the player away. 0 = no push. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", Units = "cm"))
	float PushDistance = 0.f;

	/** How high the push lifts the player: upward speed. Higher = longer in the air, the distance stays the same. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "50.0", ClampMax = "1500.0", Units = "cm/s"))
	float PushLift = 350.f;

	/** A hit puts the player on the ground: seconds until they can act again, falling and getting up included. 0 = no knockdown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", ClampMax = "5.0", Units = "s"))
	float KnockdownTime = 0.f;

	/** How many times it hits (three falling stars = 3). Moves aimed at the player aim again for every hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** Seconds between two hits of the same move. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.05", Units = "s"))
	float Interval = 0.5f;

	/** Draw a thin line between the marks, like a constellation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	bool bLinkMarks = false;

	/** Red shape on the ground. Leave it on for everything that reaches farther than the weapon. Off = the boss glows instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	bool bShowMark = true;

	/** Step Toward Player only: the farthest it steps during the warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", Units = "cm"))
	float StepDistance = 0.f;

	/** Step Toward Player only: it stops this far from the player (edge to edge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", Units = "cm"))
	float StepGap = 100.f;

	/** Leap To The Mark only: how high it jumps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", Units = "cm"))
	float LeapHeight = 700.f;

	/** Seconds after the last hit before the next move of the pattern starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", Units = "s"))
	float AfterHit = 0.1f;

	/** Optional, visual only. If it has an Enemy Hit Window, its speed is matched so the window opens when the move hits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	TObjectPtr<UAnimMontage> Montage = nullptr;

	/** Seconds in the montage between the start of its Enemy Hit Window and the blade coming through. Tune it if the swing looks early or late. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", Units = "s"))
	float MontageHitDelay = 0.15f;
};

/** Row of DT_BossPatternsCPP. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FBossPatternRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Row name in DT_BossesCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	FName Boss;

	/** 1 or 2. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "1", ClampMax = "2"))
	int32 Phase = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	EBossTrigger Trigger = EBossTrigger::Close;

	/** Row names in DT_BossMovesCPP, in order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	TArray<FName> Moves;

	/** Seconds the boss stands open after the last move. This is the player's turn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0", Units = "s"))
	float Opening = 1.5f;

	/** The first move decides: avoided = the pattern stops there and the opening starts; hit = the other moves follow, without an opening. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	bool bOpeningOnlyIfAvoided = false;

	/** Seconds before this pattern can be used again, counted from when it starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0", Units = "s"))
	float Cooldown = 0.f;

	/** Chance compared with other patterns that fit the same moment. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float Weight = 1.f;
};

/** Row of DT_BossesCPP. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FBossRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Seconds between the fight starting (the way back closes) and the boss moving. Only for bosses without an intro. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "0.0", Units = "s"))
	float StartDelay = 1.5f;

	/** The player counts as close within this distance (edge to edge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distances", meta = (ClampMin = "0.0", Units = "cm"))
	float CloseRange = 600.f;

	/** The player counts as far beyond this distance... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distances", meta = (ClampMin = "0.0", Units = "cm"))
	float FarRange = 1200.f;

	/** ...for this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distances", meta = (ClampMin = "0.0", Units = "s"))
	float FarTime = 2.f;

	/** Also counts as far after staying out of Close Range this long, so running circles around the boss doesn't work. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distances", meta = (ClampMin = "0.0", Units = "s"))
	float ChaseTime = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "0.0", Units = "s"))
	float PausePhase1 = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "0.0", Units = "s"))
	float PausePhase2 = 0.8f;

	/** The pressure meter fills while the player is within this distance (edge to edge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0", Units = "cm"))
	float PressureRange = 400.f;

	/** Seconds of close attacking that fill the meter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.1", Units = "s"))
	float PressureTimePhase1 = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.1", Units = "s"))
	float PressureTimePhase2 = 4.f;

	/** How fast it fills while the player is close but not landing hits (1 = as fast as when attacking). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PressureIdleRate = 0.4f;

	/** How fast it empties while the player keeps away, compared with how fast it fills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0"))
	float PressureDrainRate = 2.f;

	/** The player counts as attacking for this long after a hit, so slow and fast weapons fill the meter alike. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0", Units = "s"))
	float HitMemory = 1.2f;

	/** Phase 2 starts at this share of max health. 0 = the boss has one phase. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase 2", meta = (ClampMin = "0.0", ClampMax = "0.99"))
	float Phase2Health = 0.5f;

	/** Seconds the change takes. The boss can't be hurt and doesn't attack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase 2", meta = (ClampMin = "0.0", Units = "s"))
	float PhaseChangeTime = 3.f;

	/** The change throws a player within Phase Change Range this far, without damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase 2", meta = (ClampMin = "0.0", Units = "cm"))
	float PhaseChangePush = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase 2", meta = (ClampMin = "0.0", Units = "cm"))
	float PhaseChangeRange = 1000.f;

	/** How high that push lifts the player: upward speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase 2", meta = (ClampMin = "50.0", ClampMax = "1500.0", Units = "cm/s"))
	float PhaseChangeLift = 350.f;

	// The moments below need a Boss Cinematic component. The phase change uses Phase Change Time.

	/** Length of the intro. It replaces Start Delay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cinematic", meta = (ClampMin = "0.0", Units = "s"))
	float IntroTime = 5.f;

	/** Length of the final blow. The Room Director's Clear Delay in the arena should be a little longer, so the exit opens after it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cinematic", meta = (ClampMin = "0.0", Units = "s"))
	float FinalBlowTime = 4.f;

	/** The final blow starts in slow motion for this many real seconds. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cinematic", meta = (ClampMin = "0.0", ClampMax = "2.0", Units = "s"))
	float SlowMotionTime = 0.6f;

	/** Speed of the game during the slow motion (1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cinematic", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float SlowMotionSpeed = 0.25f;

	// When things happen inside a moment: 0 = at its start, 0.5 = halfway, 1 = at its end.

	/** The body starts to come out of the ground, with the Rise Effect. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intro Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float IntroRiseStart = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intro Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float IntroRiseEnd = 0.65f;

	/** The chest star lights up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intro Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float IntroStarAt = 0.65f;

	/** The name and health bar appear. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intro Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float IntroHealthBarAt = 0.7f;

	/** The star pattern on the ground starts to fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intro Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float IntroPatternFadesAt = 0.85f;

	/** The stone shell shatters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase Change Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ShellBreaksAt = 0.5f;

	/** The chest star breaks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Final Blow Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StarBreaksAt = 0.05f;

	/** The body falls (Kneel Animation). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Final Blow Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FallsAt = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Final Blow Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StarlightAt = 0.35f;

	/** The night starts to turn back into day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Final Blow Timing", meta = (ClampMin = "0.0", ClampMax = "0.85"))
	float SkyClearsAt = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Final Blow Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BodyGoneAt = 0.85f;

	// Music needs a Boss Cue component. Tick Looping on the two music sounds themselves.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music")
	TObjectPtr<USoundBase> MusicPhase1 = nullptr;

	/** Empty = the phase 1 music goes on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music")
	TObjectPtr<USoundBase> MusicPhase2 = nullptr;

	/** Played once when the boss is beaten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music")
	TObjectPtr<USoundBase> VictorySound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float MusicVolume = 1.f;

	/** When the music starts during the intro: 0 = with the intro, 1 = when the fight begins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MusicAt = 0.f;

	/** When the victory sound plays during the final blow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float VictoryAt = 0.85f;

	/** Seconds the music needs to get to full volume. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music", meta = (ClampMin = "0.0", Units = "s"))
	float MusicFadeIn = 1.f;

	/** Seconds the music needs to go silent: at the end of the fight, and phase 1 when phase 2 takes over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music", meta = (ClampMin = "0.0", Units = "s"))
	float MusicFadeOut = 1.5f;
};
