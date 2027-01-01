// SkillComponent.h
// Owns the player's class kit: Dash, Basic and Ultimate.
//
// Single source of truth:
//   - Current class    : read from UWeaponManagerComponent (kit rebuilds on its OnClassChanged)
//   - CurrentSubclass  : picked at the stage 3 subclass NPC (Choose Subclass / Decline Subclass). Stored in
//                        UPathfinderRunSubsystem so it survives level loads; cleared whenever no run is active
//                        (death / run end -> camp). Adds the subclass stat bonus as the "Subclass" source modifier.
//   - Charges          : every slot has charges (base 1; the Charges skill stat adds more, e.g. a
//                        second dash). Using a skill spends one; charges refill ONE AT A TIME, each
//                        taking the full cooldown. Get Cooldown Remaining = time until the next charge.
//   - State tags       : State.Dashing, State.Invincible, State.Stealthed ... instead of separate booleans.
//   - Stealth          : Enter Stealth adds State.Stealthed for a while. Enemies can't target a stealthed player
//                        (Is Actor Targetable, read by AEnemyAIController). M1 / M2 or a Basic / Ultimate breaks it;
//                        the first weapon hit while stealthed, or within Ambush Crit Window after breaking it,
//                        is a guaranteed crit (State.AmbushCrit, consumed by AWeaponBase::ComputeHitDamage).
//   - Health cost      : a skill row's Health Cost (fraction of current HP) is paid on cast, never below 1 HP.
//   - Recast           : a skill can take a second press (Try Recast, e.g. Death's Embrace teleport) before
//                        the normal cooldown check.
//   - Weapon empowerment : skills change the weapon for a while (Set Weapon Empowerment: melee reach, M1 projectile,
//                        fire rate, M1 damage, Armor Break on hit). AWeaponBase reads it on every attack.
//   - Weapon hits      : the weapon reports every hit / kill here (On Weapon Hit / On Weapon Kill).
//   - Channeling       : State.Channeling blocks M1 / M2 (Try Fire / Try Swing refuse) while a skill channels.
//   - Skill modifiers  : rebuilt from the accessories held (FAccessoryData.SkillModifiers) whenever they change.
//
// Kit lookup: DT_ClassKitsCPP row named after the class (Rogue ...). If a subclass is set, its row
// (Daredevil ...) overrides any slot it fills in. Skills come from DT_SkillsCPP.
// Subclass info (name, description, icon, stat bonus, parent class): DT_SubclassesCPP, same row names.
//
// Cooldown = skill modifiers on the row's Cooldown, then the Cooldown Reduction stat
// (UStatsManagerComponent) for Basic and Ultimate only, never Dash.
//
// BPC_SkillManager is a data-only Blueprint child: set the three tables in Class Defaults.
//
// Drop into: Source/PathfinderOtherEarth/Skills/SkillComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "Engine/TimerHandle.h"
#include "Items/PathfinderTypes.h"
#include "Skills/SubclassTypes.h"
#include "SkillComponent.generated.h"

class UClassPassive;
class USkillBase;
class UDataTable;
class UWeaponManagerComponent;
class UStatsManagerComponent;
class UAccessoryManagerComponent;
class UHealthComponent;
class UPathfinderRunSubsystem;

PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Dashing);
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Invincible);
/** While the player has this tag (granted by an accessory), abilities can crit. Without it they never do. */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Skill_CanCrit);
/** Enemies can't target the player while this is active (Veil Step, Execution kills). */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Stealthed);
/** The next weapon hit is a guaranteed crit (just broke stealth by attacking). */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_AmbushCrit);
/** Divine Shield: invincible (its own tag, so a dash / blink ending can't switch it off early). */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_DivineShield);
/** Last Rites: health can't drop below 1 (checked by the Health component). */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Undying);
/** A skill is channeling (Open Season volley, Enlightenment stance): weapon attacks (M1 / M2) are blocked. Dashing still works. */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Channeling);
/** Skill invulnerability (Enlightenment stance): ignores damage. Its own tag, so a dash / blink ending can't switch it off. */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_SkillInvulnerable);
/** On the ground after a knockdown: no attacks, dash or skills. */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_KnockedDown);
/** Can't be hurt from a knockdown until just after standing up. Its own tag, because it lasts a little longer than the knockdown. */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Protected);
/** A boss moment is playing (intro, phase change, final blow): no attacks, dash or skills, and no damage. */
PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Cinematic);

class AWeaponProjectile;

/**
 * Temporary changes to the equipped weapon while a skill (or later an accessory) is active.
 * The weapon reads the combined result (Get Weapon Empowerment) on every attack:
 *   Melee Range Multiplier     : swing reach (1.5 = 50% longer). Used by Melee Trace And Damage
 *   Ranged Damage Multiplier   : M1 damage (Sniper's Nest x3)
 *   Fire Rate Multiplier       : M1 shots per second (0.5 = half as fast)
 *   Ranged Projectile Override : M1 fires this projectile instead of the weapon's (chi fist, sniper round)
 *   Armor Break On Hit         : every weapon hit applies the standard Armor Break
 * Several sources combine: multipliers multiply, the newest projectile override wins, Armor Break if any has it.
 */
USTRUCT(BlueprintType)
struct FWeaponEmpowerment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon Empowerment", meta = (ClampMin = "0.1"))
	float MeleeRangeMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon Empowerment", meta = (ClampMin = "0.0"))
	float RangedDamageMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon Empowerment", meta = (ClampMin = "0.05"))
	float FireRateMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon Empowerment")
	TSubclassOf<AWeaponProjectile> RangedProjectileOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon Empowerment")
	bool bArmorBreakOnHit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon Empowerment", meta = (EditCondition = "bArmorBreakOnHit", ClampMin = "0.0", Units = "s"))
	float ArmorBreakDuration = 3.f;
};

/** Runtime data for one filled slot. */
USTRUCT()
struct FEquippedSkill
{
	GENERATED_BODY()

	UPROPERTY()
	FName SkillRow;

	UPROPERTY()
	TObjectPtr<USkillBase> Skill;

	UPROPERTY()
	FSkillDefinition Definition;

	/** Uses left right now. */
	int32 Charges = 1;

	/** Uses when full (1 + Charges skill modifiers). */
	int32 MaxCharges = 1;

	/** World time (seconds) the charge being refilled comes back. 0 = not refilling (full). */
	double RechargeEndTime = 0.0;

	/** World time (seconds) the next charge may be used (Charge Recast Delay after the skill ended). */
	double RecastReadyTime = 0.0;

	/** Length of the cooldown that was last started (after all reductions). Used by the UI sweep. */
	float LastCooldownDuration = 0.f;

	/** Refills one charge when it fires. */
	FTimerHandle RechargeTimer;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSkillKitChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSkillModifiersChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillActivated, ESkillSlot, Slot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSkillCooldownStarted, ESkillSlot, Slot, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnSkillChargesChanged, ESkillSlot, Slot, int32, Charges, int32, MaxCharges);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillCrit, ESkillSlot, Slot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSubclassChanged, ESubclass, NewSubclass);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSubclassChoiceMade, ESubclass, ChosenSubclass);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponAttack, bool, bMelee);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStealthChanged, bool, bStealthed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnWeaponHit, AActor*, Target, float, FinalDamage, bool, bWasCritical, bool, bMelee);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWeaponKill, AActor*, Victim, bool, bMelee);

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API USkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkillComponent();

	// ------------------------------------------------------------------
	// Using skills (input calls this)
	// ------------------------------------------------------------------

	/** Checks cooldown and the skill's own rules, starts the cooldown, then runs the skill. Cancels any other skill's aiming. */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	bool TryActivateSkill(ESkillSlot Slot);

	/**
	 * Key PRESSED. Hold To Aim skills start aiming (indicator right away, or after the skill's Tap Threshold);
	 * other skills just activate. Wire the key's Started here (and Completed to Release Skill Input).
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills|Aim")
	void BeginSkillInput(ESkillSlot Slot);
	bool StartBufferedSkill(ESkillSlot Slot);
	void FinishAttackCancelledSkills();
	void CancelOffensiveCast();
	bool CanLeaveCast() const;
	void TrackCast(USkillBase* Skill, bool bReleased);
	void MarkCastReleased(USkillBase* Skill);
	TWeakObjectPtr<USkillBase> CurrentCast;
	TWeakObjectPtr<UAnimMontage> CastMontage;
	bool bCastReleased = false;

	/**
	 * Key RELEASED. Casts the aimed skill at the indicator, or quick casts it if released before the
	 * skill's Tap Threshold (a tap). Does nothing for normal skills.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills|Aim")
	void ReleaseSkillInput(ESkillSlot Slot);

	/**
	 * Call on M1 / M2 Started (before the attack). Ends running skills that have End On Attack Input
	 * ticked, e.g. the Warrior's charge, so you can charge in and swing. Other skills ignore it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void NotifyAttackInput();

	/** Stops aiming without casting or spending the cooldown (right click, menus...). Safe to call anytime. */
	UFUNCTION(BlueprintCallable, Category = "Skills|Aim")
	void CancelTargeting();

	/** True while a Hold To Aim key is held (including the short tap window before the indicator shows). */
	UFUNCTION(BlueprintPure, Category = "Skills|Aim")
	bool IsTargeting() const { return bIsTargetingSkill; }

	// ------------------------------------------------------------------
	// Class / subclass
	// ------------------------------------------------------------------

	/**
	 * Low-level: sets the subclass, applies its stat bonus, swaps to its weapon (DT_SubclassesCPP Weapon Row)
	 * and rebuilds the kit. Does NOT touch the run state.
	 * The subclass NPC uses Choose Subclass / Decline Subclass instead. None = back to the base kit.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void SetSubclass(ESubclass NewSubclass);

	/**
	 * Should the stage 3 subclass NPC offer a choice? True when a run is active, nothing was picked or
	 * declined yet this run, and the current class has subclass rows in DT_SubclassesCPP.
	 */
	UFUNCTION(BlueprintPure, Category = "Skills|Subclass")
	bool CanChooseSubclass() const;

	/** Subclasses of the current class from DT_SubclassesCPP, in table order (usually 2). For the choice screen. */
	UFUNCTION(BlueprintPure, Category = "Skills|Subclass")
	TArray<ESubclass> GetSubclassOptions() const;

	/** Name, description, icon and stat bonus of a subclass (DT_SubclassesCPP). False if there is no row. */
	UFUNCTION(BlueprintPure, Category = "Skills|Subclass")
	bool GetSubclassData(ESubclass Subclass, FSubclassDefinition& OutData) const;

	/**
	 * The player picked a subclass at the NPC. Final for the run: saves it to the run state, applies the
	 * stat bonus and swaps the kit. Returns false (and does nothing) if a choice was already made this run,
	 * no run is active, or the subclass doesn't belong to the current class.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills|Subclass")
	bool ChooseSubclass(ESubclass NewSubclass);

	/** The player chose to stay their base class. Final for the run (the NPC stops offering). */
	UFUNCTION(BlueprintCallable, Category = "Skills|Subclass")
	void DeclineSubclass();

	/** Debug / testing: forgets this run's choice and goes back to the base kit, so the NPC offers again. */
	UFUNCTION(BlueprintCallable, Category = "Skills|Subclass")
	void ResetSubclassChoice();

	UFUNCTION(BlueprintPure, Category = "Skills")
	ESubclass GetCurrentSubclass() const { return CurrentSubclass; }
	UClassPassive* GetPassive() const { return Passive.Get(); }
	FText PassiveCardText(ESubclass Subclass) const;

	/** The class from the weapon manager (Rogue if it can't be found). */
	UFUNCTION(BlueprintPure, Category = "Skills")
	ECharacterClass GetCurrentClass() const;

	/** Ends running skills, clears the slots and fills them again from the kit tables. */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void RebuildKit();

	// ------------------------------------------------------------------
	// Queries (UI)
	// ------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Skills")
	bool HasSkill(ESkillSlot Slot) const;

	/** The live skill object in this slot (None if empty). Lets skills talk to each other (e.g. Reckoning reads the mark). */
	UFUNCTION(BlueprintPure, Category = "Skills")
	USkillBase* GetSkill(ESkillSlot Slot) const;

	/** Name, icon, base cooldown ... of the skill in this slot. Returns false if the slot is empty. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	bool GetSkillDefinition(ESkillSlot Slot, FSkillDefinition& OutDefinition) const;

	/** Seconds until the next charge comes back (0 when full). With charges left the skill is still usable. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	float GetCooldownRemaining(ESkillSlot Slot) const;

	/** Full length of the current/last cooldown, after reductions. Remaining / Duration = sweep Percent. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	float GetCooldownDuration(ESkillSlot Slot) const;

	/** True when the slot has no charges left (can't be used until one refills). */
	UFUNCTION(BlueprintPure, Category = "Skills")
	bool IsOnCooldown(ESkillSlot Slot) const;

	/** Uses left right now. 0 if the slot is empty. */
	UFUNCTION(BlueprintPure, Category = "Skills|Charges")
	int32 GetCharges(ESkillSlot Slot) const;

	/** Uses when full (1 normally, 2 with an extra-charge accessory). 0 if the slot is empty. */
	UFUNCTION(BlueprintPure, Category = "Skills|Charges")
	int32 GetMaxCharges(ESkillSlot Slot) const;

	/** Internal (Skill Base): a skill finished. Starts the Charge Recast Delay, and the cooldown of Cooldown Starts On End skills. */
	void NotifySkillEnded(USkillBase* Skill);

	/**
	 * Cuts the time left on the charge currently refilling by Seconds (e.g. Momentum Sigil).
	 * If that finishes it, the charge comes back and the next one starts refilling. Does nothing when full.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void ReduceCooldown(ESkillSlot Slot, float Seconds);

	/** Internal (Skill Base): a skill hit just crit. Broadcasts On Skill Crit. */
	void NotifySkillCrit(ESkillSlot Slot) { OnSkillCrit.Broadcast(Slot); }

	/** Refills EVERY charge right away (reset-cooldown effects, e.g. a future accessory). Not for refunding a failed cast: use Refund Charge. */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void ResetCooldown(ESkillSlot Slot);

	/**
	 * Gives back the ONE charge a cast spent (the cast fizzled or was cancelled, e.g. Blink with no room,
	 * Hollow Purple cancelled). Other charges and the refill in progress are left alone; if this fills the
	 * slot, the refill stops. Also clears the Charge Recast Delay so the skill can be retried right away.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills|Charges")
	void RefundCharge(ESkillSlot Slot);

	UFUNCTION(BlueprintPure, Category = "Skills")
	bool IsAnySkillActive() const;

	/** Cooldown Reduction stat total from the Stats Manager, as a fraction (0.2 = 20%). 0 if missing. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	float GetCooldownReductionPercent() const;

	// ------------------------------------------------------------------
	// Skill modifiers (accessories, shop ability cards)
	// ------------------------------------------------------------------

	/** (Base + Flat) x (1 + Percent) for this slot and stat. Skills call this for distance, damage, etc. */
	UFUNCTION(BlueprintPure, Category = "Skills|Modifiers")
	float GetModifiedSkillValue(ESkillSlot Slot, ESkillStat Stat, float BaseValue) const;

	/** Extra modifier from something that is NOT an accessory (debug, a temporary buff...). Percent is a fraction. */
	UFUNCTION(BlueprintCallable, Category = "Skills|Modifiers")
	void AddSkillModifier(ESkillSlot Slot, ESkillStat Stat, EModifierMode Mode, float Amount);

	/** Clears the extra (non-accessory) modifiers. Accessory modifiers always follow the accessories held. */
	UFUNCTION(BlueprintCallable, Category = "Skills|Modifiers")
	void ClearExtraSkillModifiers();

	/** Rebuilds accessory modifiers AND accessory-granted tags from every accessory held. Runs automatically on On Accessory Changed. */
	UFUNCTION(BlueprintCallable, Category = "Skills|Modifiers")
	void RecalculateAccessorySkillModifiers();

	// ------------------------------------------------------------------
	// State tags
	// ------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Skills|State")
	void AddStateTag(FGameplayTag Tag);

	UFUNCTION(BlueprintCallable, Category = "Skills|State")
	void RemoveStateTag(FGameplayTag Tag);

	/** True if the tag is an active state (State.Dashing...) OR granted by a held accessory (Skill.CanCrit...). */
	UFUNCTION(BlueprintPure, Category = "Skills|State")
	bool HasStateTag(FGameplayTag Tag) const;

	/** Shortcut for damage code: is State.Invincible or State.DivineShield active? */
	UFUNCTION(BlueprintPure, Category = "Skills|State")
	bool IsInvincible() const;

	// ------------------------------------------------------------------
	// Event dispatchers
	// ------------------------------------------------------------------

	/** Slots were refilled (class or subclass changed). The skill bar refreshes icons. */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSkillKitChanged OnKitChanged;

	/** A skill started. The skill bar plays the pop. */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSkillActivated OnSkillActivated;

	/** A cooldown started (refilling the next charge). The skill bar starts the countdown. */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSkillCooldownStarted OnCooldownStarted;

	/** A skill hit just crit (once per damage roll). Accessories bind this (Momentum Sigil). */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSkillCrit OnSkillCrit;

	/** A charge was used or came back, or Max Charges changed. The skill bar updates the charge counter. */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSkillChargesChanged OnChargesChanged;

	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSubclassChanged OnSubclassChanged;

	/** The player picked (subclass) or declined (None) at the NPC. The NPC hides its prompt. */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSubclassChoiceMade OnSubclassChoiceMade;

	/** Skill modifiers changed (new accessory etc.). Tooltips can refresh. */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSkillModifiersChanged OnSkillModifiersChanged;

	/**
	 * The equipped weapon just attacked (Melee = right click Swing, false = left click Fire).
	 * Sent by the weapon's Try Fire / Try Swing. Skills that react to attacks (Titan's Wrath) bind this.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnWeaponAttack OnWeaponAttack;

	/** Internal (Weapon Base): relays a weapon attack to On Weapon Attack. Attacking also breaks stealth. */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	void NotifyWeaponAttack(bool bMelee);

	// ------------------------------------------------------------------
	// Weapon empowerment & weapon hits
	// ------------------------------------------------------------------

	/** Adds or replaces Source's weapon changes (Enlightenment, Sniper's Nest...). Remove it when the effect ends. */
	UFUNCTION(BlueprintCallable, Category = "Skills|Weapon Empowerment")
	void SetWeaponEmpowerment(FName Source, const FWeaponEmpowerment& Empowerment);

	UFUNCTION(BlueprintCallable, Category = "Skills|Weapon Empowerment")
	void RemoveWeaponEmpowerment(FName Source);

	/** Every active empowerment combined (multipliers multiply, newest projectile override wins). */
	UFUNCTION(BlueprintPure, Category = "Skills|Weapon Empowerment")
	FWeaponEmpowerment GetWeaponEmpowerment() const;

	UFUNCTION(BlueprintPure, Category = "Skills|Weapon Empowerment")
	bool HasWeaponEmpowerment() const { return WeaponEmpowerments.Num() > 0; }

	/** True while the player can't do anything: knocked down, or a boss moment is playing. Attacks, dash and skills all check this. */
	UFUNCTION(BlueprintPure, Category = "Skills|State")
	bool AreActionsBlocked() const;

	/** Cuts short what a knockdown should stop: aiming, channeled skills and charges. Summons and buffs keep running. */
	UFUNCTION(BlueprintCallable, Category = "Skills|State")
	void InterruptSkills();

	/** True while a skill (State.Channeling) or Are Actions Blocked stops weapon attacks. The weapon's Try Fire / Try Swing check this. */
	UFUNCTION(BlueprintPure, Category = "Skills|State")
	bool AreWeaponAttacksBlocked() const;

	/** Internal (Weapon Base): a weapon hit damaged Target. Broadcasts On Weapon Hit, and On Weapon Kill if it died. */
	void NotifyWeaponHit(AActor* Target, float FinalDamage, bool bWasCritical, bool bMelee);

	/** A weapon hit (M1 / M2, projectile or melee) damaged an enemy. On-hit accessories bind this. */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnWeaponHit OnWeaponHit;

	/** A weapon hit killed an enemy (Melee = right click). The Monk's dash reset binds this. */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnWeaponKill OnWeaponKill;

	// ------------------------------------------------------------------
	// Stealth
	// ------------------------------------------------------------------

	/**
	 * Hides the player from enemies for Duration seconds (State.Stealthed). Stat Bonuses (e.g. Move Speed
	 * Percent 0.2) apply while it lasts. Entering again while stealthed restarts the timer.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills|Stealth", meta = (AutoCreateRefTerm = "StatBonuses"))
	void EnterStealth(float Duration, const TArray<FStatModifier>& StatBonuses);

	/**
	 * Ends stealth early. Grant Ambush = the next weapon hit within Ambush Crit Window is a guaranteed crit
	 * (used when the player breaks stealth by attacking or using a skill).
	 */
	UFUNCTION(BlueprintCallable, Category = "Skills|Stealth")
	void BreakStealth(bool bGrantAmbush);

	UFUNCTION(BlueprintPure, Category = "Skills|Stealth")
	bool IsStealthed() const;

	/**
	 * Internal (Weapon Base): true if this weapon hit should be an ambush crit (still stealthed, or just broke
	 * stealth). Uses it up: only the first hit gets it. Breaks stealth if it was still active.
	 */
	bool ConsumeAmbushCrit();

	/** The next weapon hit within Duration seconds is a crit, like the ambush crit (Hairsbreadth Anklet). A longer window already running stays. */
	UFUNCTION(BlueprintCallable, Category = "Skills|State")
	void GrantGuaranteedCrit(float Duration);

	/** False while the actor is stealthed. Enemy AI only targets actors that pass this. */
	UFUNCTION(BlueprintPure, Category = "Skills|Stealth")
	static bool IsActorTargetable(const AActor* Actor);

	/** Stealth started (true) or ended (false). The player Blueprint swaps to the see-through look here. */
	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnStealthChanged OnStealthChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** DT_SkillsCPP. The picker only shows tables using the C++ SkillDefinition row struct. */
	UPROPERTY(EditDefaultsOnly, Category = "Skills|Data", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.SkillDefinition"))
	TObjectPtr<UDataTable> SkillTable;

	/** DT_ClassKitsCPP. The picker only shows tables using the C++ ClassKit row struct. */
	UPROPERTY(EditDefaultsOnly, Category = "Skills|Data", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.ClassKit"))
	TObjectPtr<UDataTable> ClassKitTable;

	/** Seconds after breaking stealth during which the first weapon hit is still a guaranteed crit. */
	UPROPERTY(EditDefaultsOnly, Category = "Skills|Stealth", meta = (ClampMin = "0.0", Units = "s"))
	float AmbushCritWindow = 1.f;

	/** DT_SubclassesCPP. The picker only shows tables using the C++ SubclassDefinition row struct. */
	UPROPERTY(EditDefaultsOnly, Category = "Skills|Data", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.SubclassDefinition"))
	TObjectPtr<UDataTable> SubclassTable;

private:
	UPROPERTY(Transient) TObjectPtr<UClassPassive> Passive;
	/** Flat and Percent sums for one slot + stat. */
	struct FSkillModTotals
	{
		float Flat = 0.f;
		float Percent = 0.f;
	};

	static int32 MakeModKey(ESkillSlot Slot, ESkillStat Stat);
	static void AddToBucket(TMap<int32, FSkillModTotals>& Bucket, ESkillSlot Slot, ESkillStat Stat, EModifierMode Mode, float Amount);

	UFUNCTION()
	void HandleClassChanged(ECharacterClass NewClass);

	UFUNCTION()
	void HandleAccessoryChanged(FName AccessoryID, int32 NewCount);

	UFUNCTION()
	void HandleOwnerDeath(AActor* Killer);

	/** Cooldown for this slot right now: skill modifiers, then Cooldown Reduction (never on Dash). */
	float ComputeCooldown(ESkillSlot Slot, const FEquippedSkill& Equipped) const;

	/** Starts refilling one charge (does nothing if full or already refilling) and tells the skill bar. */
	void StartRecharge(ESkillSlot Slot);

	/** Recharge timer fired: +1 charge, then refill the next one if still not full. */
	void HandleRechargeFinished(ESkillSlot Slot);

	/** 1 + Charges skill modifiers, never below 1. */
	int32 ComputeMaxCharges(ESkillSlot Slot) const;

	/** Has a charge and the Charge Recast Delay has passed. */
	bool HasUsableCharge(const FEquippedSkill& Equipped) const;

	/** Max Charges changed (accessory picked up): new charges are given right away, extra ones removed. */
	void RefreshMaxCharges();

	void BroadcastCharges(ESkillSlot Slot, const FEquippedSkill& Equipped);

	/** Tap window passed with the key still held: show the indicator. */
	void StartHeldTargeting();

	/** Runs one frame after BeginPlay, once the other managers have restored their saved state. */
	void InitializeAfterLoad();

	/** Reads the run state: restores this run's subclass, or clears it when no run is active (camp). */
	void RestoreSubclassFromRunState();

	/** Replaces the "Subclass" source modifiers on the Stats Manager with the current subclass's bonus (or none). */
	void ApplySubclassStats();

	/** Tells the Weapon Manager which weapon the current subclass uses (DT_SubclassesCPP Weapon Row; None = class weapon). */
	void ApplySubclassWeapon();

	UPathfinderRunSubsystem* GetRunState() const;
	bool IsRunActive() const;

	/** "Daredevil" -> ESubclass::Daredevil. None if the name isn't an ESubclass value. */
	static ESubclass SubclassFromRowName(FName RowName);

	void EndAllSkills();

	/** Stealth timer ran out (no ambush crit). */
	void HandleStealthExpired();
	void EndStealthInternal();
	void ClearAmbushCrit();
	void ApplyStealthStats(const TArray<FStatModifier>& StatBonuses);
	void RemoveAllSkills();
	void BuildSlot(ESkillSlot Slot, FName SkillRow);
	const FClassKit* FindKitRow(FName RowName) const;

	/** Row exists in DT_SkillsCPP and has a non-abstract Skill Class. */
	bool IsUsableSkillRow(FName SkillRow) const;

	UPROPERTY()
	TMap<ESkillSlot, FEquippedSkill> EquippedSkills;

	UPROPERTY()
	ESubclass CurrentSubclass = ESubclass::None;

	UPROPERTY()
	FGameplayTagContainer StateTags;

	/** Tags from held accessories (Granted Tags column). Rebuilt with the accessory skill modifiers. */
	UPROPERTY()
	FGameplayTagContainer AccessoryTags;

	TMap<int32, FSkillModTotals> AccessoryModifiers;
	TMap<int32, FSkillModTotals> ExtraModifiers;

	/** Active weapon empowerments by source, plus the order they were added (newest projectile override wins). */
	UPROPERTY()
	TMap<FName, FWeaponEmpowerment> WeaponEmpowerments;

	TArray<FName> EmpowermentOrder;

	bool bIsTargetingSkill = false;
	ESkillSlot TargetingSlot = ESkillSlot::Dash;
	FTimerHandle TapWindowTimer;
	FTimerHandle StealthTimer;
	FTimerHandle AmbushTimer;

	TWeakObjectPtr<UWeaponManagerComponent> WeaponManager;
	TWeakObjectPtr<UStatsManagerComponent> StatsManager;
	TWeakObjectPtr<UAccessoryManagerComponent> AccessoryManager;
	TWeakObjectPtr<UHealthComponent> OwnerHealth;
};
