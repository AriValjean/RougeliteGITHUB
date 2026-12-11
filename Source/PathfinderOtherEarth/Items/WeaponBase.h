// WeaponBase.h
// C++ parent for BP_WeaponBase (and through it every class weapon: BP_RogueWeaponBase, BP_WizardBase...).
//
// C++ owns the weapon "contract" (what every weapon can do), attack timing and the shared math.
// Blueprints own the look and feel: meshes, sockets, montages, FX and sounds live in the class weapon
// Blueprints, which override Draw / Holster / Fire / Swing.
//
// ATTACK SPEED (industry standard): attack speed scales the PLAY RATE of the attack montages.
//   Play rate = owner's Attack Speed stat (1 = as animated, 1.4 = 40% faster) x the slot's Attack Speed.
//   Every notify in the montage (damage, combo window, sounds) is in montage time, so it all speeds up
//   together and nothing is stretched or cut. Plug Get Attack Play Rate into Play Anim Montage's In Play Rate.
//
// MELEE (right click) = animation-driven combo with combo windows:
//   - Right click while idle -> swing 1. Input goes through Try Swing.
//   - Clicks during a swing are buffered. When the montage's Combo Window (Anim Notify State
//     "Combo Window") opens, a buffered click starts the next swing right away, otherwise the next click
//     inside the window does. Swings never interrupt each other outside the window.
//   - Window closed with no click: the swing finishes and the combo resets to swing 1.
//   - A montage with no Combo Window chains at the moment it starts blending out (safety net).
//   - The Swing event's montage function picks its montage with Get Melee Combo Index.
//   - Melee slot Attack Speed = swing speed multiplier for that weapon (1 = as animated, 0 counts as 1).
//
// MESHES (data-driven): each attack slot's Weapon Mesh (DT_WeaponDataCPP) replaces that slot's mesh component's
//   mesh on equip, so a new weapon is just a new row. None = keep the Blueprint's mesh (starters).
//   A row mesh is shown at scale 1: size the mesh asset itself (Static Mesh editor -> Build Scale), not the component.
//   Melee meshes need HiltSocket + BladeTipSocket (swing trace); ranged meshes need Muzzle (projectiles).
//
// SOCKETS (data-driven): each attack slot's Draw Socket / Holster Socket (DT_WeaponDataCPP) say where
//   that slot's mesh goes in hand and when holstered. Call Set Weapon Meshes once with the Blueprint's
//   mesh components (the same component twice for one-weapon classes like the Wizard's staff). The default
//   Draw / Holster then snap them to those sockets; tune placement on the sockets in the Skeleton.
//   A class Blueprint can still override Draw / Holster (the Rogue does).
//   One Weapon In Hand (Class Defaults): only the slot being used is in the hand, the other stays
//   holstered (Ranger: firing = bow in hand + dagger holstered, swinging = dagger in hand + bow on the back).
//
// RANGED (left click) = fire rate: the Ranged slot's Attack Speed = shots per second (x the Attack Speed
//   stat). Clicks slightly early are buffered. 0 = no limit. Input goes through Try Fire.
//   Ranged combo (visual cycle): each shot plays the ranged slot's next Attack Montage (shot 1 -> 2 -> 3 -> 1),
//   Combo Count = how many. Damage and fire rate don't change per shot. The cycle resets to shot 1 when the
//   player stops firing for longer than one shot interval + Ranged Combo Reset Time. Fire picks its montage
//   with Get Attack Montage (false) or Get Ranged Combo Index. The shot itself still fires instantly.
//   Bow montages should use the upper-body slot so the legs keep walking / running.
//
// CLASS ANIMATION LAYERS: Linked Anim Layer Class (Class Defaults, e.g. ABP_Ranger_Layers) is linked into the
//   owner's anim BP when this weapon spawns and unlinked when it is destroyed, so each class weapon brings its own
//   idle / run (ALI_ClassLocomotion). Empty = the main anim BP's default layers.
//
// AUTO-HOLSTER (combat -> relaxed): Auto Holster Delay seconds after the last attack, Holster Montage plays (put it on
//   the UpperBody slot so it works while running) and the weapons go to their holster sockets at the montage's
//   "Holster Weapon" notify (AnimNotify_HolsterWeapon), or when it finishes if it has none. Attacking cancels it.
//   It waits while any other montage plays (attacks, dodges, skills). No Holster Montage = holster instantly.
//   Auto Holster Delay 0 = never auto-holster. Put Away Weapon does the same on demand (sprint start).
//
// HITS: every weapon hit should go through Apply Weapon Hit (melee trace, hitscan) or the Weapon Projectile
//   (projectiles), so the shared rules run in one place: damage + crit, slot knockback, the skill component's
//   Weapon Empowerment (Armor Break on hit), and On Weapon Hit / On Weapon Kill for skills and accessories.
//   Melee Trace And Damage = the whole swing trace in C++ (HiltSocket -> BladeTipSocket, Melee Range Multiplier).
//   Hitscan Trace And Damage = the whole hitscan shot in C++ (camera trace, Apply Weapon Hit, Tracer FX).
//   Each hit also carries the slot's Stagger Power (poise damage for the enemy's Hit Reaction component) and
//   plays the slot's Impact Sound / Impact FX (critical versions on crits) at the enemy. Set them per slot in DT_WeaponDataCPP.
//
// SKILLS: while the player has State.Channeling (Open Season volley, Enlightenment stance) Try Fire / Try Swing
//   refuse. Weapon Empowerment (Enlightenment, Sniper's Nest) can swap the M1 projectile, scale M1 damage and
//   fire rate, and lengthen melee reach.
//
// Drop into: Source/PathfinderOtherEarth/Items/WeaponBase.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/PathfinderTypes.h"
#include "WeaponBase.generated.h"

class UNiagaraComponent;

class ACharacter;
class UAnimInstance;
class UStaticMesh;
class USkillComponent;
class UAnimMontage;

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API AWeaponBase : public AActor
{
	GENERATED_BODY()

public:
	AWeaponBase();

	/** The weapon held by Character (weapons are spawned with the character as Owner), or None. */
	static AWeaponBase* FindWeaponOn(const AActor* Character);

	// ------------------------------------------------------------------
	// Lifetime (called by UWeaponManagerComponent)
	// ------------------------------------------------------------------

	/**
	 * Called by the weapon manager right after this weapon is spawned.
	 * Implement in BP_WeaponBase: call Initialize Weapon From Data Table, then Attach To Character.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon", meta = (DisplayName = "On Equipped"))
	void OnEquipped(ACharacter* Character, FName WeaponRow);

	/** Called by the weapon manager just before this weapon is destroyed (weapon swap, character removed). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon", meta = (DisplayName = "On Unequipped"))
	void OnUnequipped();

	// ------------------------------------------------------------------
	// Actions (every class weapon overrides these in its own Blueprint)
	// ------------------------------------------------------------------

	/** Move the weapon meshes from the holster sockets to the hands. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon|Actions")
	void Draw();

	/** Move the weapon meshes from the hands back to the holster sockets. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon|Actions")
	void Holster();

	/** Primary attack (left click): the Ranged slot. Input calls Try Fire, not this. Play the montage for Get Ranged Combo Index. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon|Actions")
	void Fire();

	/** Secondary attack (right click): the Melee slot. Input calls Try Swing, not this. Play the montage for Get Melee Combo Index. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon|Actions")
	void Swing();

	// ------------------------------------------------------------------
	// Attack timing
	// ------------------------------------------------------------------

	/**
	 * Tells C++ which mesh components hold each slot's weapon (e.g. Bow + Sword, or Staff + Staff), puts each
	 * slot's row Weapon Mesh on them (if the row has one), then holsters them.
	 * Call in the class weapon Blueprint after its meshes are set (Apply Weapon Visuals).
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Visuals")
	void SetWeaponMeshes(USceneComponent* InRangedMesh, USceneComponent* InMeleeMesh);

	UFUNCTION(BlueprintPure, Category = "Weapon|Visuals")
	USceneComponent* GetRangedMesh() const { return RangedMesh; }

	UFUNCTION(BlueprintPure, Category = "Weapon|Visuals")
	USceneComponent* GetMeleeMesh() const { return MeleeMesh; }

	/**
	 * Puts ONE slot's mesh in the hand and the other slot's mesh in its holster (One Weapon In Hand).
	 * Try Fire / Try Swing call this automatically; call it yourself for e.g. a weapon-swap key.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Visuals")
	void DrawSlot(bool bMelee);

	/** True while the weapons are in the hands (after Draw, until Holster). */
	UFUNCTION(BlueprintPure, Category = "Weapon|Visuals")
	bool IsDrawn() const { return bIsDrawn; }

	/** Gives the weapon its two attack slots (BP_WeaponBase, right after the data table row is read). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack")
	void SetAttackSlots(const FAttackSlot& InRangedSlot, const FAttackSlot& InMeleeSlot);

	/** Left click. Fires if ready (or buffers a slightly early click). Returns false if the click was ignored. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack", meta = (ReturnDisplayName = "Accepted"))
	bool TryFire();

	/** Right click. Starts / chains / buffers a melee swing (see the combo rules at the top). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack", meta = (ReturnDisplayName = "Accepted"))
	bool TrySwing();

	/** Play rate for this slot's attack montage: Attack Speed stat (x the melee slot's speed multiplier). */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	float GetAttackPlayRate(bool bMelee) const;

	/** Owner's Attack Speed stat (1 = normal, 1.4 = 40% faster). */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	float GetAttackSpeedMultiplier() const;

	/** Which swing of the combo is playing / about to play: 0 = first. Use it to pick the melee montage. */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	int32 GetMeleeComboIndex() const { return MeleeComboIndex; }

	/** Which shot of the ranged cycle is playing: 0 = first. Get Attack Montage (false) already uses it. */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	int32 GetRangedComboIndex() const { return RangedComboIndex; }

	/** True while a melee swing montage is playing. */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	bool IsMeleeBusy() const { return bMeleeBusy; }

	/** True while the current swing's Combo Window is open (the next swing or a ranged shot may start now). */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	bool IsComboWindowOpen() const { return bComboWindowOpen; }

	/** The slot's base Damage from the data table (before stats and crits). */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	float GetSlotDamage(bool bMelee) const { return bMelee ? MeleeDamage : RangedDamage; }

	/**
	 * The slot's Projectile Class, already loaded. The data table stores it as a soft reference, and a
	 * soft reference only resolves if something has loaded it, so Set Attack Slots loads it on equip and
	 * keeps it here. Use this for Spawn Actor instead of converting the row's soft class. None = no projectile.
	 */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	TSubclassOf<AActor> GetProjectileClass(bool bMelee) const { return bMelee ? MeleeProjectileClass : RangedProjectileClass; }

	/**
	 * The attack montage to play right now, already loaded on equip by Set Attack Slots.
	 *   Ranged: the ranged slot's Attack Montage for the current shot of the cycle (Get Ranged Combo Index).
	 *   Melee:  the melee slot's Attack Montage for the current combo swing (Get Melee Combo Index).
	 * Plug straight into Play Anim Montage. Returns None (and logs a warning) if the row has no montage.
	 */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	UAnimMontage* GetAttackMontage(bool bMelee) const;

	/** The slot's Delivery from the data table. Fire switches on it: Hitscan = line trace, Projectile = spawn one. */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	EAttackDelivery GetAttackDelivery(bool bMelee) const { return bMelee ? MeleeSlotData.Delivery : RangedSlotData.Delivery; }

	/**
	 * Fires the slot's Projectile Class (a Weapon Projectile child): spawned at the slot mesh's "Muzzle" socket
	 * (or the mesh's origin if it has none), aimed at whatever is under the crosshair, using the slot's
	 * Damage / crit / Trace Range / Knockback. Returns the projectile, or None if the row has no projectile.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack")
	AActor* SpawnAttackProjectile(bool bMelee = false);

	/** World point under the crosshair (camera trace up to Range, ignoring the player and their weapons). */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	FVector GetCrosshairAimPoint(float Range = 10000.f) const;

	/** Links Linked Anim Layer Class into the owner's anim BP again (e.g. after the owner's anim BP was replaced). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Animation")
	void LinkClassAnimLayers();

	/** Internal (AnimNotify_HolsterWeapon): the put-away montage reached the frame where the weapon goes on the back. */
	void NotifyHolsterPoint();

	/**
	 * Puts the weapon away WITH the Holster Montage (e.g. when sprinting starts), exactly like the auto-holster:
	 * the montage plays on the UpperBody slot and the weapon snaps to its holster sockets at the Holster Weapon notify.
	 * Does nothing if the weapon is already away or a put-away is already playing. If an attack / dodge / skill
	 * montage is playing it waits for it to finish first. No Holster Montage = holsters instantly.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Animation")
	void PutAwayWeapon();

	/** Starts the auto-holster countdown again (attacks call this). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Animation")
	void RestartAutoHolsterTimer();

	/** Internal (Combo Window notify state). */
	void OpenComboWindow();
	void CloseComboWindow();

	// ------------------------------------------------------------------
	// Damage
	// ------------------------------------------------------------------

	/**
	 * Rolls a crit and returns the damage for one hit.
	 *   Crit chance     = owner's Critical Rate stat + Slot Crit Rate (clamped 0..1)
	 *   Crit multiplier = owner's Critical Damage stat (base 1.5) + Slot Crit Damage
	 *   Final Damage    = Base Damage x Attack Damage stat x variance roll x (crit ? Crit multiplier : 1)
	 *   Variance roll   = Roll Damage Variance (e.g. 0.9 - 1.1, Project Settings > Game > Balance)
	 * Not pure on purpose: it rolls a random number.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Damage", meta = (ReturnDisplayName = "Final Damage"))
	float ComputeHitDamage(float BaseDamage, float SlotCritRate, float SlotCritDamage, bool& bIsCritical);

	/**
	 * One complete weapon hit on Target with this slot: damage (Compute Hit Damage on the slot's Damage, x the
	 * Ranged Damage Multiplier for M1), Take Damage, the slot's Knockback, then Handle Hit Landed (Armor Break
	 * on hit, On Weapon Hit / On Weapon Kill). Use it in the melee trace and hitscan instead of building the
	 * damage by hand. Returns false if Target can't be damaged (no health, dead, invincible).
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Damage", meta = (ReturnDisplayName = "Was Damaged"))
	bool ApplyWeaponHit(AActor* Target, bool bMelee, float& FinalDamage, bool& bIsCritical);

	/**
	 * The swing's hit detection in C++: sphere trace from the melee mesh's HiltSocket to BladeTipSocket (reach x
	 * Get Melee Range Multiplier), and Apply Weapon Hit on every enemy not yet hit this swing. Call it every
	 * frame the swing's hit window is open (the hit detection notify state). Returns how many new enemies were hit.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack", meta = (ReturnDisplayName = "Enemies Hit"))
	int32 MeleeTraceAndDamage(float TraceRadius = 20.f);

	/**
	 * The hitscan shot in C++ (e.g. the Rogue's pistol): line trace from the camera through the crosshair out to the
	 * ranged slot's Trace Range, stopping at the first wall or pawn; Apply Weapon Hit on what it hit (damage, crit,
	 * impact sound / FX, poise, on-hit effects); Tracer FX from the gun's muzzle to where the shot landed.
	 * Call it once per shot from the Blueprint (Ranged Linetrace and damage). Returns the actor damaged, or None.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack", meta = (ReturnDisplayName = "Hit Actor"))
	AActor* HitscanTraceAndDamage();

	/** Melee reach multiplier from skills right now (Enlightenment 1.5). 1 = normal. */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	float GetMeleeRangeMultiplier() const;

	/**
	 * Internal (Apply Weapon Hit, Weapon Projectile): a weapon hit landed. Applies on-hit empowerment effects
	 * (Armor Break), tells the skill component (On Weapon Hit / On Weapon Kill), then fires On Weapon Hit Landed.
	 */
	void HandleHitLanded(AActor* Target, float FinalDamage, bool bIsCritical, bool bMelee);

	/**
	 * Internal (Apply Weapon Hit, Weapon Projectile): plays a slot's Impact Sound at Location, or its Critical
	 * Impact Sound on a crit (falls back to Impact Sound when that's empty). Static so a projectile still plays
	 * it if its weapon was destroyed mid-flight. Uses the sounds the weapon preloaded on equip (never loads).
	 */
	static void PlayImpactSound(const UObject* WorldContextObject, const FAttackSlot& Slot, bool bIsCritical, const FVector& Location);

	/**
	 * Internal (Apply Weapon Hit, Weapon Projectile): spawns a slot's Impact FX (Critical Impact FX on a crit,
	 * falls back to Impact FX) at Location, facing Facing Direction (toward the attacker). Pooled; never loads.
	 */
	static void PlayImpactFX(const UObject* WorldContextObject, const FAttackSlot& Slot, bool bIsCritical, const FVector& Location, const FVector& FacingDirection);

	// ------------------------------------------------------------------
	// Weapon FX: trails, tracers, muzzle flash (effects come from the attack slot's Feedback fields)
	// ------------------------------------------------------------------

	/** Starts the melee slot's Trail FX on the blade. Called by the "Weapon Trail" notify in swing montages. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|FX")
	void BeginWeaponTrail();

	/** Lets the current blade trail fade out. Called when the notify ends or the swing is cut off. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|FX")
	void EndWeaponTrail();

	/**
	 * Hitscan: plays the ranged slot's Tracer FX from Start (the muzzle) to End (the hit point, or the end of
	 * the trace on a miss). Call it from the Blueprint hitscan trace (Ranged Linetrace), once per shot.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|FX")
	void PlayTracerFX(FVector Start, FVector End);

	/** Blueprint hook: a weapon hit landed (hit FX, hit-stop, sound). Melee Hit = right click slot. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Damage")
	void OnWeaponHitLanded(AActor* HitActor, float FinalDamage, bool bWasCritical, bool bMeleeHit);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Default: each slot mesh snaps to its slot's Draw Socket. */
	virtual void Draw_Implementation();

	/** Default: each slot mesh snaps to its slot's Holster Socket. */
	virtual void Holster_Implementation();
	virtual void Fire_Implementation() {}
	virtual void Swing_Implementation() {}

	/**
	 * On: only the slot being used is in the hand; the other weapon stays holstered and they swap when
	 * you switch between left and right click (bow + dagger). Off: both are drawn together (pistol + sword).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Visuals")
	bool bOneWeaponInHand = false;

	/**
	 * This class's idle / run layers (a child of ABP_ClassLayersBase, e.g. ABP_Ranger_Layers), linked into the
	 * owner's anim BP while this weapon is equipped. None = the main anim BP's default layers.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TSubclassOf<UAnimInstance> LinkedAnimLayerClass;

	/** Put-away animation played on auto-holster (UpperBody slot). Add a "Holster Weapon" notify where the weapon reaches the back. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimMontage> HolsterMontage;

	/** Seconds after the last attack before the weapon is put away. 0 = never. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.0", Units = "s"))
	float AutoHolsterDelay = 4.f;

	/** Hitstop for melee hits whose slot leaves Hitstop at 0. Ranged hits only get hitstop when their slot sets it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Feel", meta = (ClampMin = "0.0", ClampMax = "0.5", Units = "s"))
	float DefaultMeleeHitstop = 0.06f;

	// ------------------------------------------------------------------
	// Melee magnetism (soft lock): each swing turns toward the best enemy in front and lunges a little toward it,
	// so melee doesn't whiff (Hades, Morbid Metal). Set per class on each class weapon Blueprint.
	// ------------------------------------------------------------------

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Melee Magnetism")
	bool bEnableMeleeMagnetism = true;

	/** How far away an enemy can be and still be picked (from the player's center). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Melee Magnetism", meta = (ClampMin = "0.0", Units = "cm"))
	float MagnetismRange = 450.f;

	/**
	 * Half-angle of the cone enemies must be in. The cone points where the player is steering (movement input),
	 * or where the camera looks when standing still, so the player chooses the target.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Melee Magnetism", meta = (ClampMin = "5.0", ClampMax = "180.0", Units = "deg"))
	float MagnetismConeAngle = 70.f;

	/** Longest lunge toward the target per swing (0 = only turn to face it). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Melee Magnetism", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxLungeDistance = 250.f;

	/** Gap left between the player and the target after the lunge (between their collision edges). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Melee Magnetism", meta = (ClampMin = "0.0", Units = "cm"))
	float LungeStopGap = 40.f;

	/** How long the lunge takes. Short = snappy. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Melee Magnetism", meta = (ClampMin = "0.02", ClampMax = "0.5", Units = "s"))
	float LungeDuration = 0.12f;

	/** No target found (or magnetism off): the swing turns to face where the camera looks. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Melee Magnetism")
	bool bFaceCameraWithoutTarget = true;

	/** Draws the picked target and the lunge for a few seconds (tuning only). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Melee Magnetism")
	bool bDebugMeleeMagnetism = false;

	/** The enemy the next swing would lock onto right now (None if nothing fits). Handy for a target marker later. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Melee Magnetism")
	AActor* FindMeleeMagnetismTarget() const;

	/** Ranged: a click this many seconds before the next shot is allowed still counts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Attack", meta = (ClampMin = "0.0", Units = "s"))
	float FireInputBuffer = 0.15f;

	/**
	 * Ranged combo: the shot cycle resets to shot 1 when the player stops firing for longer than one shot
	 * interval + this many seconds (so slow weapons don't reset on every shot).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Attack", meta = (ClampMin = "0.0", Units = "s"))
	float RangedComboResetTime = 1.f;

	/** Melee: buffer clicks made during a swing so they chain when the combo window opens. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Attack")
	bool bBufferSwingInput = true;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> RangedMesh;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> MeleeMesh;

	/** Each slot's row Weapon Mesh, loaded on equip by Set Attack Slots. None = keep the Blueprint's mesh. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> RangedRowMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MeleeRowMesh;

	/** Loaded on equip from each slot's soft Projectile Class (UPROPERTY so it stays loaded while equipped). */
	UPROPERTY(Transient)
	TSubclassOf<AActor> RangedProjectileClass;

	UPROPERTY(Transient)
	TSubclassOf<AActor> MeleeProjectileClass;

	/**
	 * Every soft asset in both slots (attack montages, attack sound, muzzle FX), loaded on equip and held
	 * here so they stay in memory while this weapon is equipped. Because they're loaded, the Blueprint
	 * soft-to-hard conversion nodes on Break Attack Slot (Attack Montage, Attack Sound, Muzzle FX) always resolve.
	 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> LoadedSlotAssets;

	/** Copies of both slots from the data table (Set Attack Slots). */
	UPROPERTY(Transient)
	FAttackSlot RangedSlotData;

	UPROPERTY(Transient)
	FAttackSlot MeleeSlotData;

	/** The ranged mesh's "Muzzle" socket (or the mesh / this actor when it has none). */
	FVector GetMuzzleLocation() const;

	/** Muzzle flash for the ranged slot (every shot, from Perform Fire). */
	void PlayMuzzleFX();

	/** The blade trail playing right now (None when no trail is on). */
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> ActiveTrail;

	/** Each slot's Attack Montage array, loaded on equip (same order as the data table). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimMontage>> RangedMontages;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimMontage>> MeleeMontages;

private:
	void AttachMeshesToSockets(bool bToHands);

	/** Puts the loaded row meshes on the slot mesh components (no-op until both are known). */
	void ApplyRowMeshes();
	void PreloadSlotAssets(const FAttackSlot& Slot, TArray<TObjectPtr<UAnimMontage>>& OutMontages);

	FName RangedDrawSocket;
	FName RangedHolsterSocket;
	FName MeleeDrawSocket;
	FName MeleeHolsterSocket;
	bool bIsDrawn = false;
	bool bMeleeInHand = false; // One Weapon In Hand: which slot Draw brings out (last one used)

	// Ranged
	void PerformFire();
	float RangedShotsPerSecond = 0.f;
	double RangedReadyTime = 0.0;
	FTimerHandle FireBufferTimer;

	/** Ranged shot cycle (visual combo). Last Ranged Fire Time < 0 = no shot fired yet. */
	int32 RangedComboCount = 1;
	int32 RangedComboIndex = 0;
	double LastRangedFireTime = -1.0;

	// Melee
	void StartSwing(bool bContinueCombo);
	void StartQueuedSwingNextTick(bool bContinueCombo);
	UAnimInstance* GetOwnerAnimInstance() const;
	void BindAnimEvents();

	UFUNCTION()
	void HandleMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);

	float MeleeSpeedMultiplier = 1.f;
	int32 MeleeComboCount = 1;
	int32 MeleeComboIndex = 0;
	bool bMeleeBusy = false;
	bool bComboWindowOpen = false;
	bool bWindowSeenThisSwing = false;
	bool bSwingQueued = false;
	bool bStartingSwing = false;
	TWeakObjectPtr<UAnimMontage> CurrentMeleeMontage;
	TWeakObjectPtr<UAnimInstance> BoundAnimInstance;

	float RangedDamage = 0.f;
	float MeleeDamage = 0.f;

	void NotifySkillsOfAttack(bool bMelee);

	// Auto-holster
	void TryAutoHolster();
	void CancelAutoHolster();
	void OnHolsterMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);
	FTimerHandle AutoHolsterTimer;

	/** Turns the owner toward the best target and lunges at it (start of each swing). */
	void ApplyMeleeMagnetism();
	void RestoreOrientAfterLunge();
	FTimerHandle LungeOrientTimer;
	bool bLungeDisabledOrient = false;

	/** The lunge moves the owner directly along a path (capsule sweep each frame), so montage root motion or
	 *  locked movement during attacks can't cancel it the way they cancel a root motion source. */
	void TickLunge();
	void StopLunge();
	FTimerHandle LungeTickTimer;
	FVector LungeStart = FVector::ZeroVector;
	FVector LungeEnd = FVector::ZeroVector;
	double LungeStartTime = 0.0;
	bool bHolsterPending = false;

	/** True if another weapon on the owner uses the same layer class (so this one must not unlink it). */
	bool IsLayerClassUsedByOtherWeapon() const;

	/** The owner's skill component (None for weapons without one). */
	USkillComponent* GetOwnerSkills() const;

	/** True while a skill blocks weapon attacks (State.Channeling). */
	bool AreAttacksBlocked() const;

	/** Enemies Melee Trace And Damage already hit this swing (reset when a swing starts). */
	TArray<TWeakObjectPtr<AActor>> MeleeHitActorsThisSwing;
};
