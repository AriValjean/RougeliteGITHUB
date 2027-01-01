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
//   Hooked melee meshes (scythes) also need HookTipSocket on the blade's point: the swing then traces the handle
//   (HiltSocket -> BladeTipSocket) and the blade (BladeTipSocket -> HookTipSocket).
//
// SOCKETS (data-driven): each attack slot's Draw Socket / Holster Socket (DT_WeaponDataCPP) say where
//   that slot's mesh goes in hand and when holstered. Call Set Weapon Meshes once with the Blueprint's
//   mesh components (the same component twice for one-weapon classes like the Wizard's staff). The default
//   Draw / Holster then snap them to those sockets; tune placement on the sockets in the Skeleton.
//   A class Blueprint can still override Draw / Holster (the Rogue does).
//   DUAL WIELD: call Set Off Hand Meshes too (e.g. Assassin: melee off-hand = LeftDagger). Each slot's
//   Off Hand Draw Socket / Off Hand Holster Socket (DT) place it; it draws and holsters with its slot.
//   The "Hit Detection" and "Weapon Trail" notifies pick Main Hand / Off Hand / Both Hands per swing.
//   AREA BURST (Battle Mage melee spell): Delivery = AreaBurst. A "Weapon Burst" notify in the attack montage calls
//   Perform Area Burst: every enemy within the slot's Burst Radius and Burst Angle in front of the character (and in
//   line of sight) takes one Apply Weapon Hit. On Area Burst fires for the cone VFX.
//   MELEE SPELL (Wizard M2, melee slot Delivery = Projectile with a Projectile Class): the combo works like any other, but nothing is
//   swung at an enemy. A "Weapon Projectile" notify in each montage calls Cast Melee Projectile. No soft lock and no lunge: the
//   character faces the crosshair (Aim Stance) and can keep walking if the montages are on the UpperBody slot.
//   STRIKE (Paladin M1, Delivery = Strike): Fire calls Perform Strike. Lightning drops on the enemy nearest the
//   crosshair (within Strike Lock Angle and the slot's Trace Range, in line of sight; no enemy = left click does nothing)
//   after Strike Delay, hitting every enemy within the slot's Burst Radius once. On Strike Telegraph (warning circle)
//   and On Strike (the bolt) are the VFX hooks. The slot's Barrier Per Hit gives the Paladin barrier per enemy hit.
//   TARGET MARKER: while the ranged slot is a Strike, the enemy the next strike would lock onto gets the Strike Target
//   Marker Class actor (e.g. BP_StrikeTargetMarker: a screen-facing triangle widget) attached to its body, updated live. The strike always
//   lands on the marked enemy. On Strike Target Changed fires when it switches (for a widget-based marker instead).
//   UNARMED (Monk fists): tick Unarmed Melee and give the weapon no melee mesh. The swing trace then runs along the
//   character's own bones (Right / Left Fist sockets in Class Defaults): Main Hand = right fist, Off Hand = left fist.
//   KICKS (any weapon): a hit bar with Hand = Right Foot / Left Foot follows the character's leg, knee to toes.
//   NO RANGED MESH (thrown knife that only exists as the projectile): leave the ranged mesh None. Projectiles
//   and tracers then leave from the ranged slot's Draw Socket on the character (e.g. hand_L_Weapon).
//   ONE WEAPON PER HAND FOR BOTH CLICKS (Crossbowman's chakrams): Set Weapon Meshes with the right mesh twice, Set Off Hand Meshes
//   with the left mesh twice. The melee slot's sockets win, the ranged slot's are the fallback.
//   THROWN WEAPONS (chakrams): a ranged projectile with Return To Owner IS the weapon. The hand that threw it is empty (mesh and aura
//   hidden) until it's back. A melee swing, or another throw from that hand, puts it back in the hand right away.
//   HOVER WEAPONS (Warrior's flying blades): add a Hover Weapons component to the class weapon Blueprint. The ranged slot's Weapon Mesh
//   then floats behind the character instead of being in a hand, and every shot takes the next one off (see HoverWeaponsComponent.h).
//   One Weapon In Hand (Class Defaults): only the slot being used is in the hand, the other stays
//   holstered (Ranger: firing = bow in hand + dagger holstered, swinging = dagger in hand + bow on the back).
//
// RANGED (left click) = fire rate: the Ranged slot's Attack Speed = shots per second (x the Attack Speed
//   stat). Clicks slightly early are buffered. 0 = no limit. Input goes through Try Fire.
//   Ranged combo (visual cycle): each shot plays the ranged slot's next Attack Montage (shot 1 -> 2 -> 3 -> 1),
//   Combo Count = how many. Damage and fire rate don't change per shot. The cycle resets to shot 1 when the
//   player stops firing for longer than one shot interval + Ranged Combo Reset Time. Fire picks its montage
//   with Get Attack Montage (false) or Get Ranged Combo Index.
//   WHEN THE SHOT LEAVES: Fire plays the montage, Release Shot makes the shot (sound, muzzle flash, projectile). Release Shot
//   runs at the montage's "Release Shot" notify, or right away if it has none, but never before the character faces the
//   aim (Shot Facing Angle): firing at something behind the player turns the body first. A dash, a swing or a stagger before
//   the notify cancels the shot and the weapon is ready again.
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
//   Each attack slot has its own Holster Montage (DT_WeaponDataCPP); the weapon in the hand decides which one plays
//   (classes that hold both weapons: the one that attacked last). See GetActiveHolsterMontage.
//   Auto Holster Delay 0 = never auto-holster.
//   QUICK PUT-AWAY: Put Away Weapon (sprint start, jump) cuts this weapon's own ranged shot animation and plays the
//   Holster Montage at Quick Holster Play Rate. Melee swings, dodges and skills still finish first.
//
// HITS: every weapon hit should go through Apply Weapon Hit (melee trace, hitscan) or the Weapon Projectile
//   (projectiles), so the shared rules run in one place: damage + crit, slot knockback, the skill component's
//   Weapon Empowerment (Armor Break on hit), and On Weapon Hit / On Weapon Kill for skills and accessories.
//   Melee Trace And Damage = the whole swing trace in C++ (HiltSocket -> BladeTipSocket, then -> HookTipSocket if the
//   mesh has one, Melee Range Multiplier). Pathfinder.DebugDamage 1 draws the traced shapes.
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
class USkeletalMeshComponent;

class ACharacter;
class UAnimInstance;
class UStaticMesh;
class USkillComponent;
class UAnimMontage;
class UPrimitiveComponent;
struct FProjectileCast;
class AWeaponProjectile;
class UHoverWeaponsComponent;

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

	/**
	 * The shot leaves now (see WHEN THE SHOT LEAVES at the top): attack sound and the projectile / hitscan / strike.
	 * Never call it yourself: C++ does, once per shot. Fire only plays the montage.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Weapon|Actions")
	void ReleaseShot();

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
	 * Dual wield: the off-hand mesh component of each slot (None = that slot has no off-hand weapon).
	 * e.g. Assassin: (None, LeftDagger). Daredevil: (LeftPistol, None). Paladin: (None, Shield). Call it right after Set Weapon Meshes.
	 * Shows the slot's Off Hand Mesh from DT_WeaponDataCPP, or its Weapon Mesh when that is empty (dual wield).
	 * Placed by each slot's Off Hand Draw Socket / Off Hand Holster Socket; hidden when the Off Hand Draw Socket is None.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Visuals")
	void SetOffHandMeshes(USceneComponent* InRangedOffHandMesh, USceneComponent* InMeleeOffHandMesh);

	UFUNCTION(BlueprintPure, Category = "Weapon|Visuals")
	USceneComponent* GetRangedOffHandMesh() const { return RangedOffHandMesh; }

	UFUNCTION(BlueprintPure, Category = "Weapon|Visuals")
	USceneComponent* GetMeleeOffHandMesh() const { return MeleeOffHandMesh; }

	/**
	 * Puts ONE slot's mesh in the hand and the other slot's mesh in its holster (One Weapon In Hand).
	 * Try Fire / Try Swing call this automatically; call it yourself for e.g. a weapon-swap key.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Visuals")
	void DrawSlot(bool bMelee);

	/** True while the weapons are in the hands (after Draw, until Holster). */
	UFUNCTION(BlueprintPure, Category = "Weapon|Visuals")
	bool IsDrawn() const { return bIsDrawn; }
	void RefreshFanStance(bool bDraw);
	TSharedPtr<struct FPassiveAttackGroup> GetAttackGroup(bool bMelee) const { return bMelee ? MeleeGroup : RangedGroup; }

	/** Gives the weapon its two attack slots (BP_WeaponBase, right after the data table row is read). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack")
	void SetAttackSlots(const FAttackSlot& InRangedSlot, const FAttackSlot& InMeleeSlot);

	/** Left click. Fires if ready (or buffers a slightly early click). Returns false if the click was ignored. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack", meta = (ReturnDisplayName = "Accepted"))
	bool TryFire();

	/**
	 * Would left click have something to hit? Always true, except for Strike weapons (Paladin): those need an enemy to lock
	 * onto, the one with the target marker. The Input Buffer asks this first, so a click without a target does nothing at all.
	 */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	bool HasRangedTarget() const;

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

	void CancelCombatAttack();
	void ClearQueuedAttack();
	void MarkMeleeHitFrame() { if (bMeleeBusy) bReachedHitFrame = true; }
	bool CanCancelAttack() const { return (!bMeleeBusy || bReachedHitFrame) && !bShotPending; }
	bool CanFireNow() const;

	/** One-based swing numbers that stay planted through recovery. */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Melee Magnetism")
	TSet<int32> PlantedSwings;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Hitstop", meta = (ClampMin = "1.0"))
	float FinisherHitstopScale = 1.5f;

	float GetImpactPause(bool bMelee, float Configured) const;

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

	/**
	 * Sends the melee slot's Projectile Class from the character's chest toward the crosshair (a staff's tip is over a meter ahead:
	 * from there it would miss an enemy standing right next to the caster). Trace Range x Melee Range Multiplier.
	 * Called by the "Weapon Projectile" notify. Nothing happens if the swing was already cut short.
	 */
	void CastMeleeProjectile(const FProjectileCast& CastSettings);

	/** The melee slot sends a projectile (spell) instead of swinging: Delivery = Projectile, and a Projectile Class is set. */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	bool IsMeleeSpell() const;

	/**
	 * World point under the crosshair: a living enemy, solid scenery, or the point at Range if there is nothing.
	 * Things beside or behind the player are skipped (see Get Aim Ray).
	 */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	FVector GetCrosshairAimPoint(float Range = 10000.f) const;

	/**
	 * True when the ranged slot's shot would hit scenery before it reaches what the crosshair points at (the camera sees
	 * past a rock the character stands behind). The crosshair shows it. Always false for Strike / Area Burst.
	 */
	UFUNCTION(BlueprintPure, Category = "Weapon|Attack")
	bool IsRangedShotBlocked() const;

	// ---- Aiming shared by weapons and skills (C++ only) ----

	/**
	 * The line the crosshair points along. It starts level with the shooter instead of at the camera, so nothing between
	 * the camera and the shooter can catch the shot (needed for an over-the-shoulder camera).
	 */
	static void GetAimRay(const AActor* Shooter, FVector& OutStart, FVector& OutDirection);

	/** Get Crosshair Aim Point for any shooter. OutComponent (optional) = what the crosshair is on, None for nothing. */
	static FVector FindCrosshairAimPoint(const AActor* Shooter, float Range, const UPrimitiveComponent** OutComponent = nullptr);

	/**
	 * What a shot from Start to End hits first, with the same rules as a Weapon Projectile: living enemies (their
	 * shields too) and solid scenery; triggers, pickups, corpses and friendly characters don't stop it.
	 * OutEnemy = the enemy hit (also when it was hit on something it holds), None for scenery.
	 * bSkipStartOverlaps: ignore whatever Start is already inside of. Radius: how thick the shot is (0 = a line).
	 */
	static bool TraceShot(const AActor* Shooter, const FVector& Start, const FVector& End, bool bSkipStartOverlaps,
		FHitResult& OutHit, AActor*& OutEnemy, float Radius = 0.f);

	/**
	 * Where a shot should start: Muzzle normally. The weapon moves with the animation, so next to cover it can be behind a
	 * rock while the character has a clear shot; then the shot starts at the chest, where the crosshair's blocked check
	 * looks from. Radius = how thick the shot is. AimComponent = what the crosshair is on (None is fine).
	 */
	static FVector GetClearShotStart(const AActor* Shooter, const FVector& Muzzle, const FVector& AimPoint, float Radius,
		const UPrimitiveComponent* AimComponent = nullptr);

	/** Links Linked Anim Layer Class into the owner's anim BP again (e.g. after the owner's anim BP was replaced). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Animation")
	void LinkClassAnimLayers();

	/**
	 * Internal (AnimNotify_HolsterWeapon): the put-away montage reached the frame where the weapon goes on the back.
	 * Glide Time > 0: it flies there from the hand instead of snapping, bent out behind the character by Glide Arc (cm).
	 */
	void NotifyHolsterPoint(float GlideTime = 0.f, float GlideArc = 0.f);

	/** Internal (AnimNotify_FoldWeapon): the hand flicks the weapon shut. It shows its Holstered Mesh until it is put away, or opens again if that is cut short. */
	void NotifyFoldPoint();

	/**
	 * Puts the weapon away NOW with the Holster Montage (e.g. when sprinting starts), at Quick Holster Play Rate:
	 * the montage plays on the UpperBody slot and the weapon snaps to its holster sockets at the Holster Weapon notify.
	 * Does nothing if the weapon is already away or a put-away is already playing. A ranged shot animation of this
	 * weapon is cut (the shot already fired); a melee swing / dodge / skill montage finishes first, then the weapon
	 * goes away right after it. No Holster Montage = holsters instantly.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Animation")
	void PutAwayWeapon();

	/** Starts the auto-holster countdown again (attacks call this). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Animation")
	void RestartAutoHolsterTimer();

	/** Internal (AnimNotify_ReleaseShot): the shot montage reached the frame where the shot leaves Hand. */
	void NotifyShotReleasePoint(EWeaponHand Hand);

	/** Internal (Weapon Projectile): the next ranged shot has to wait at least this long (the Reaping Chain is still out). */
	void DelayNextShot(float Seconds);

	/**
	 * Internal (Weapon Projectile): plays the second half of a ranged attack, at attack speed (the Reaping Chain's yank after a
	 * catch). Skipped during a swing or a full-body move (dash, stagger). None is fine.
	 */
	void PlayShotFollowUp(UAnimMontage* Montage);

	/** Internal (Weapon Projectile): where the ranged attack comes from right now, the muzzle or the throwing hand. */
	FVector GetRangedHandLocation() const { return GetSlotMuzzleLocation(false); }

	/** Internal (Weapon Projectile, Return To Owner): the weapon left the hand of this shot / is back / where that hand is now. */
	void NotifyThrownWeaponOut(AWeaponProjectile* Projectile);
	void NotifyThrownWeaponBack(const AWeaponProjectile* Projectile);
	FVector GetThrownWeaponHome(const AWeaponProjectile* Projectile) const;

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
	 * Damage Multiplier: this hit's damage compared to the slot's Damage (1 = normal), before the damage range and crit.
	 * Knockback Multiplier: this hit's push compared to the slot's Knockback (0 = no push).
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Damage", meta = (ReturnDisplayName = "Was Damaged"))
	bool ApplyWeaponHit(AActor* Target, bool bMelee, float& FinalDamage, bool& bIsCritical, float DamageMultiplier = 1.f,
		float KnockbackMultiplier = 1.f);

	/**
	 * A new hit starts: every enemy can be hit again, for Damage Multiplier x the melee slot's Damage and
	 * Knockback Multiplier x its Knockback. Called by the Hit Window notify state when its bar starts, so an attack with two bars (a double flip) hits twice.
	 */
	void UpdateGroundSlam(const class UAnimNotifyState_GroundSlam& Slam, bool bEnding);
	void BeginMeleeHitWindow(float DamageMultiplier = 1.f, float KnockbackMultiplier = 1.f);

	/**
	 * The melee weapon (both blades for dual wield) grows or shrinks to Size x its normal size over Blend Time, which gets shorter
	 * with attack speed. Its hits and trail follow. Called by the "Weapon Size" notify; 1 = back to normal.
	 */
	void SetMeleeWeaponSize(float Size, float BlendTime);

	/**
	 * The swing's hit detection in C++: sphere trace from the melee mesh's HiltSocket to BladeTipSocket (reach x
	 * Get Melee Range Multiplier), and Apply Weapon Hit on every enemy not yet hit by this hit window. Call it every
	 * frame the swing's hit window is open (the hit detection notify state). Returns how many new enemies were hit.
	 * Hand: which blade traces (dual wield). Main Hand = the melee mesh (default, single weapons).
	 * Right / Left Foot = a kick: traces the character's leg (Weapon|Kicks) instead of the weapon.
	 * An enemy is still only hit once per hit window, even with Both Hands.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack", meta = (ReturnDisplayName = "Enemies Hit"))
	int32 MeleeTraceAndDamage(float TraceRadius = 20.f, EWeaponHand Hand = EWeaponHand::MainHand);

	/**
	 * The hitscan shot in C++ (e.g. the Rogue's pistol): finds the point under the crosshair (up to the ranged slot's
	 * Trace Range), then traces from the character's chest to it, so cover stops it; Apply Weapon Hit on the enemy it hit (damage, crit,
	 * impact sound / FX, poise, on-hit effects); Tracer FX from the gun's muzzle to where the shot landed.
	 * Call it once per shot from the Blueprint (Ranged Linetrace and damage). Returns the actor damaged, or None.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack", meta = (ReturnDisplayName = "Hit Actor"))
	AActor* HitscanTraceAndDamage();

	/**
	 * AreaBurst delivery: hits every enemy within the slot's Burst Radius and inside its Burst Angle cone in front
	 * of the character (0 / 360 = full circle), once each, if nothing solid is in between. Burst Radius x Melee Range
	 * Multiplier. Called by the "Weapon Burst" notify. Returns how many enemies were hit.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack", meta = (ReturnDisplayName = "Enemies Hit"))
	int32 PerformAreaBurst(bool bMelee = true);

	/** Blueprint hook for the burst's look (cone / ring VFX, sound). Origin = character center, Angle 360 = circle. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|FX")
	void OnAreaBurst(FVector Origin, FVector Direction, float Radius, float Angle, bool bMelee, int32 EnemiesHit);

	/**
	 * Strike delivery (Paladin M1): marks the spot under the enemy nearest the crosshair, then after Strike Delay hits every
	 * enemy within the slot's Burst Radius there, once each. Lost the enemy since the click (it died, or the camera turned
	 * away)? Then it lands on that enemy, or where it was at the click. Left click needs a target: see Has Ranged Target.
	 * Call it from Fire's Strike branch. Several strikes can be in the air at once.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Attack")
	void PerformStrike(bool bMelee = false);

	/** The warning: where the strike will land, its radius and how long until it hits (glowing circle VFX). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|FX")
	void OnStrikeTelegraph(FVector Location, float Radius, float Delay, AActor* TargetEnemy);

	/** The enemy the next strike would hit changed (None = nothing lockable). For a widget marker or a sound. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|FX")
	void OnStrikeTargetChanged(AActor* NewTarget, AActor* OldTarget);

	/** The enemy the next strike would hit right now (None = it would hit the crosshair point). */
	UFUNCTION(BlueprintPure, Category = "Weapon|Strike")
	AActor* GetStrikeTarget() const { return CurrentStrikeTarget.Get(); }

	/** The strike landed (lightning bolt VFX + thunder sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|FX")
	void OnStrike(FVector Location, float Radius, int32 EnemiesHit);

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

	/** Starts the melee slot's Trail FX on the blade(s) of Hand, or on a foot for a kick. Called by the "Weapon Trail" notify in swing montages. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|FX")
	void BeginWeaponTrail(EWeaponHand Hand = EWeaponHand::MainHand);

	/** Lets the current blade trail(s) fade out. Called when the notify ends or the swing is cut off. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|FX")
	void EndWeaponTrail();

	/**
	 * Hitscan: plays the ranged slot's Tracer FX from Start (the muzzle) to End (the hit point, or the end of
	 * the trace on a miss). Call it from the Blueprint hitscan trace (Ranged Linetrace), once per shot.
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|FX")
	void PlayTracerFX(FVector Start, FVector End);

	/**
	 * Internal (this weapon and its projectiles): gives an effect the slot's FX Color (Niagara user parameter "Color").
	 * Does nothing when FX Color isn't set (alpha 0). Effects without a "Color" parameter ignore it.
	 */
	static void ApplyFXColor(UNiagaraComponent* Effect, const FAttackSlot& Slot);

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
	virtual void ReleaseShot_Implementation() {}

	/**
	 * On: only the slot being used is in the hand; the other weapon stays holstered and they swap when
	 * you switch between left and right click (bow + dagger). Off: both are drawn together (pistol + sword).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Visuals")
	bool bOneWeaponInHand = false;

	/**
	 * Fists (Monk): no melee mesh. Melee Trace And Damage traces from each fist's Start socket to its End socket
	 * on the character's skeleton instead (bone names work too). Hand on the hit notify: Main Hand = right fist,
	 * Off Hand = left fist, Both Hands = both. Weapon Trail notifies attach the trail to the fist's End socket.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Unarmed")
	bool bUnarmedMelee = false;

	/** Right fist trace start (wrist). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Unarmed", meta = (EditCondition = "bUnarmedMelee"))
	FName RightFistStartSocket = TEXT("hand_r");

	/** Right fist trace end (knuckles). Make a "fist_r" socket on hand_r for a cleaner punch line. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Unarmed", meta = (EditCondition = "bUnarmedMelee"))
	FName RightFistEndSocket = TEXT("middle_01_r");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Unarmed", meta = (EditCondition = "bUnarmedMelee"))
	FName LeftFistStartSocket = TEXT("hand_l");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Unarmed", meta = (EditCondition = "bUnarmedMelee"))
	FName LeftFistEndSocket = TEXT("middle_01_l");

	/**
	 * Kicks (any weapon): a hit bar or Weapon Trail with Hand = Right Foot / Left Foot follows this line on the character's
	 * skeleton, knee to toes. Bone or socket names.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Kicks")
	FName RightLegStartSocket = TEXT("calf_r");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Kicks")
	FName RightLegEndSocket = TEXT("ball_r");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Kicks")
	FName LeftLegStartSocket = TEXT("calf_l");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Kicks")
	FName LeftLegEndSocket = TEXT("ball_l");

	/**
	 * This class's idle / run layers (a child of ABP_ClassLayersBase, e.g. ABP_Ranger_Layers), linked into the
	 * owner's anim BP while this weapon is equipped. None = the main anim BP's default layers.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TSubclassOf<UAnimInstance> LinkedAnimLayerClass;

	/**
	 * Fallback put-away animation (UpperBody slot) for slots whose own Holster Montage (DT_WeaponDataCPP) is empty.
	 * Not used for the melee weapon of a One Weapon In Hand class. Add a "Holster Weapon" notify where the weapon
	 * reaches its holster.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimMontage> HolsterMontage;

	/** Seconds after the last attack before the weapon is put away. 0 = never. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.0", Units = "s"))
	float AutoHolsterDelay = 4.f;

	/** Holster Montage speed when Put Away Weapon asks for it (sprint start, jump). 1 = same speed as the auto-holster. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.1", UIMax = "3.0"))
	float QuickHolsterPlayRate = 1.5f;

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

	/** Strike delivery: seconds between the warning and the hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Strike", meta = (ClampMin = "0.0", ClampMax = "2.0", Units = "s"))
	float StrikeDelay = 0.25f;

	/** Strike delivery: how far from the crosshair (degrees) an enemy can be and still be locked onto. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Strike", meta = (ClampMin = "1.0", ClampMax = "90.0", Units = "deg"))
	float StrikeLockAngle = 15.f;

	/**
	 * Strike delivery: actor placed on the enemy the next strike would hit (a ring decal / glowing marker Blueprint).
	 * Spawned once, attached to the target, hidden when nothing is lockable. None = no marker.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Strike")
	TSubclassOf<AActor> StrikeTargetMarkerClass;

	/** How often the marker re-checks the target (seconds). 0.05 = 20 times a second. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Strike", meta = (ClampMin = "0.02", ClampMax = "0.5", Units = "s"))
	float StrikeTargetUpdateInterval = 0.05f;

	/** On: the marker sits at the enemy's feet (ground ring). Off: on its body center (chest triangle, Morbid Metal style). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Strike")
	bool bStrikeMarkerAtFeet = false;

	/** Nudge from that spot, in world space (e.g. Z +20 to sit higher on the chest). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Strike")
	FVector StrikeMarkerOffset = FVector::ZeroVector;

	/** On: the marker only shows while the weapon is drawn (in combat). Off: always while an enemy is lockable. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Strike")
	bool bStrikeMarkerOnlyWhenDrawn = false;

	/** Strike delivery: range when the slot's Trace Range is 0. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Strike", meta = (ClampMin = "100.0", Units = "cm"))
	float DefaultStrikeRange = 2500.f;

	/** Draws each Area Burst's reach for a couple of seconds (tuning only). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Attack")
	bool bDebugAreaBurst = false;

	/** The enemy the next swing would lock onto right now (None if nothing fits). Handy for a target marker later. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Melee Magnetism")
	AActor* FindMeleeMagnetismTarget() const;

	/** Ranged: a click this many seconds before the next shot is allowed still counts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Attack", meta = (ClampMin = "0.0", Units = "s"))
	float FireInputBuffer = 0.15f;

	/** Ranged: a shot waits until the character faces the aim within this angle. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Attack", meta = (ClampMin = "5.0", ClampMax = "180.0", Units = "deg"))
	float ShotFacingAngle = 30.f;

	/** Ranged: the longest a shot waits for that. Then it leaves anyway, so a click is never lost. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Attack", meta = (ClampMin = "0.0", Units = "s"))
	float MaxShotFacingWait = 0.25f;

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

	/** Dual wield off-hand meshes (Set Off Hand Meshes). None = no off-hand weapon for that slot. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> RangedOffHandMesh;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> MeleeOffHandMesh;

	/** Each slot's row Weapon Mesh, loaded on equip by Set Attack Slots. None = keep the Blueprint's mesh. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> RangedRowMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MeleeRowMesh;

	/** Each slot's row Off Hand Mesh (a shield). None = the off hand shows the slot's Weapon Mesh (dual wield). */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> RangedOffHandRowMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MeleeOffHandRowMesh;

	/** Each slot's row Holstered Mesh (a closed book). None = the slot looks the same drawn and holstered. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> RangedHolsteredRowMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MeleeHolsteredRowMesh;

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

	/** The ranged mesh's "Muzzle" socket (or the mesh; no ranged mesh = the ranged slot's Draw Socket hand). */
	FVector GetMuzzleLocation() const;

	/**
	 * Where a slot's projectile / tracer leaves from: the slot mesh's "Muzzle" socket, else the mesh itself,
	 * else (no mesh, e.g. a thrown knife) the slot's Draw Socket on the character, else this actor.
	 * Ranged: from the hand the Release Shot notify picked.
	 */
	FVector GetSlotMuzzleLocation(bool bMelee) const;

	/** One hand's muzzle for that slot (see Get Slot Muzzle Location). */
	FVector GetHandMuzzleLocation(bool bMelee, bool bOffHand) const;

	/** Muzzle flash for the ranged slot (every shot, from Perform Fire). */
	void PlayMuzzleFX();

	/** The blade trails playing right now (one per hand; empty when no trail is on). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UNiagaraComponent>> ActiveTrails;

	/** The auras playing right now (one per weapon mesh or fist in the hand). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UNiagaraComponent>> ActiveAuras;

	/** Each slot's Attack Montage array, loaded on equip (same order as the data table). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimMontage>> RangedMontages;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimMontage>> MeleeMontages;

private:
	void AttachMeshesToSockets(bool bToHands);

	/** Melee Trace And Damage for one blade (HiltSocket -> BladeTipSocket -> optional HookTipSocket). Returns new enemies hit. */
	int32 TraceBladeAndDamage(const USceneComponent* Blade, float TraceRadius);

	/** Unarmed Melee: trace one fist along the character's skeleton (bLeft = left fist). */
	int32 TraceFistAndDamage(bool bLeft, float TraceRadius);

	/** Kicks: trace one leg along the character's skeleton, whatever the weapon (bLeft = left leg). */
	int32 TraceLegAndDamage(bool bLeft, float TraceRadius);

	/** Shared by fists and legs: traces a line between two bones / sockets of the character. */
	int32 TraceLimbAndDamage(int32 SegmentId, FName StartSocket, FName EndSocket, float TraceRadius);

	/** Strike target marker: re-checks the lockable enemy and moves the marker (timer). */
	void UpdateStrikeTarget();
	void SetStrikeTarget(AActor* NewTarget);

	TWeakObjectPtr<AActor> CurrentStrikeTarget;

	UPROPERTY(Transient)
	TObjectPtr<AActor> StrikeMarker;

	FTimerHandle StrikeTargetTimer;

	/** Strike delivery: the delayed hit (timer from Perform Strike). */
	void ResolveStrike(FVector Location, bool bMelee);

	/**
	 * Strike delivery: living, non-player enemy nearest the crosshair within Range / Strike Lock Angle, in line of sight.
	 * An enemy right under the crosshair always comes first, whatever part of it that is (big enemies, seen from close by).
	 */
	AActor* FindStrikeTarget(float Range) const;

	/** How far left click can strike: the ranged slot's Trace Range, or Default Strike Range when that is 0. */
	float GetRangedStrikeRange() const;

	/** Strike delivery: the enemy this left click was aimed at, and where it was (Perform Strike falls back on them). */
	TWeakObjectPtr<AActor> StrikeShotTarget;
	FVector StrikeShotLocation = FVector::ZeroVector;
	bool bHasStrikeShot = false;

	/** Shared sweep: hits every enemy between Start and End not yet hit this swing. */
	int32 TraceSegmentAndDamage(const FVector& Start, const FVector& End, float TraceRadius);

	/**
	 * Trace Segment And Damage, plus the space the segment crossed since the last frame, so fast swings don't skip
	 * enemies at low frame rates. SegmentId tells the segments of one weapon apart (each blade, hook, fist and leg).
	 */
	int32 SweepSegmentAndDamage(int32 SegmentId, const FVector& Start, const FVector& End, float TraceRadius);

	/** Where a melee segment was the last time it was traced. */
	struct FMeleeSegmentSample
	{
		FVector Start = FVector::ZeroVector;
		FVector End = FVector::ZeroVector;
		uint64 Frame = 0;
	};
	TMap<int32, FMeleeSegmentSample> LastMeleeSegments;

	/** Where shots are checked from: the shooter's chest. Steady, unlike the muzzle, which moves with the animation. */
	static FVector GetShotOrigin(const AActor* Shooter);

	/** True when scenery stops a shot this thick on its way from Origin to the aim point (AimComponent = what is aimed at). */
	static bool IsShotPathBlocked(const AActor* Shooter, const FVector& Origin, const FVector& AimPoint,
		const UPrimitiveComponent* AimComponent, float Radius);

	/** How thick this projectile class is (its Hit Radius). 0 for None or a class that isn't a Weapon Projectile. */
	static float GetProjectileRadius(TSubclassOf<AActor> ProjectileClass);

	/** The class M1 fires right now: the ranged slot's Projectile Class, or the one a skill swapped in. */
	TSubclassOf<AActor> GetCurrentRangedProjectileClass() const;

	/** The owner character's skeletal mesh (None if the owner isn't a Character). */
	USkeletalMeshComponent* GetOwnerBody() const;

	/** Puts the loaded row meshes on the slot mesh components (no-op until both are known). */
	void ApplyRowMeshes();
	TSharedPtr<struct FPassiveAttackGroup> MeleeGroup, RangedGroup;
	float RangedCryScale = 1.f;
	float MeleeCryScale = 1.f;
	float BeginEmpoweredAttack() const;

	/** Remembers which slots are in the hand, and swaps between Weapon Mesh and Holstered Mesh for rows that have one. */
	void SetSlotsInHand(bool bRanged, bool bMelee);

	/** Starts each slot's Aura FX on what is in the hand now, and fades out the others. Safe to call every attack. */
	void UpdateAuras();
	void StopAuras();
	void PreloadSlotAssets(const FAttackSlot& Slot, TArray<TObjectPtr<UAnimMontage>>& OutMontages);

	FName RangedDrawSocket;
	FName RangedHolsterSocket;
	FName MeleeDrawSocket;
	FName MeleeHolsterSocket;
	FName RangedOffHandDrawSocket;
	FName RangedOffHandHolsterSocket;
	FName MeleeOffHandDrawSocket;
	FName MeleeOffHandHolsterSocket;
	bool bIsDrawn = false;
	bool bRangedSlotOut = false; // that slot's weapon is in the hand right now (picks Weapon Mesh or Holstered Mesh)
	bool bMeleeSlotOut = false;
	bool bFoldedInHand = false; // Fold Weapon: still in the hand, but already showing the Holstered Mesh
	void UnfoldWeapon();

	/** One mesh on its way from the hand to its holster. All in the space of the holster socket, so it moves along with the body. */
	struct FHolsterGlide
	{
		TWeakObjectPtr<USceneComponent> Mesh;
		FVector StartLocation = FVector::ZeroVector;
		FQuat StartRotation = FQuat::Identity;
		FVector Arc = FVector::ZeroVector;
	};
	TArray<FHolsterGlide> HolsterGlides;
	FTimerHandle HolsterGlideTimer;
	double HolsterGlideStartTime = 0.0;
	float HolsterGlideDuration = 0.f;
	void TickHolsterGlide();
	void StopHolsterGlide(); // whatever still flies lands in its holster right away
	bool bMeleeInHand = false; // last slot used: which one Draw brings out (One Weapon In Hand) and whose Holster Montage plays

	// Ranged
	void PerformFire();
	float RangedShotsPerSecond = 0.f;
	double RangedReadyTime = 0.0;
	FTimerHandle FireBufferTimer;

	// A fired shot that hasn't left yet
	/** Release Shot now if the montage reached its notify and the character faces the aim, else keep waiting. */
	void TryReleaseShot();
	void ReleaseShotNow();
	/** The shot never left (dash, stagger): the weapon is ready again. */
	void CancelPendingShot();
	bool IsFacingAim() const;
	bool bShotPending = false;
	bool bShotReachedRelease = false;
	double ShotReleaseReadyTime = 0.0;
	EWeaponHand ShotHand = EWeaponHand::MainHand;
	TWeakObjectPtr<UAnimMontage> PendingShotMontage;
	FTimerHandle ShotFacingTimer;

	/** Ranged shot cycle (visual combo). Last Ranged Fire Time < 0 = no shot fired yet. */
	int32 RangedComboCount = 1;
	int32 RangedComboIndex = 0;
	double LastRangedFireTime = -1.0;

	// Thrown weapons: what is in the air from each hand (0 = main hand, 1 = off hand)
	/** Everything that's in the air is back in the hands now. */
	void RecallThrownWeapons();
	/** Shows or hides the ranged slot's mesh in one hand, with its aura. */
	void ShowThrownWeaponMesh(int32 HandIndex, bool bShow);
	TWeakObjectPtr<AWeaponProjectile> ThrownWeapons[2];

	/** The Blueprint's Hover Weapons component: the ranged slot's weapons float behind the character. None for most weapons. */
	UPROPERTY(Transient)
	TObjectPtr<UHoverWeaponsComponent> HoverWeapons;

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
	bool bReachedHitFrame = false;
	FTimerHandle QueuedSwingTimer;
	TWeakObjectPtr<AController> PlantedController;
	void ReleasePlantedSwing();
	void LockWeaponMovement(TWeakObjectPtr<AController>& Lock);
	void CheckSwingRecovery();
	FTimerHandle SwingRecoveryTimer;
	float LastImpactTime = 0.f;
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
	/** The put-away animation for the weapon in the hand (its slot's Holster Montage, else the fallback). Can be null. */
	UAnimMontage* GetActiveHolsterMontage() const;
	/** Each slot's Holster Montage, loaded on equip. */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> RangedHolsterMontage;
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> MeleeHolsterMontage;
	/** The put-away montage that is playing now (set when a put-away starts). */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PlayingHolsterMontage;
	void CancelAutoHolster();
	void OnHolsterMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);
	/** True if a montage other than this weapon's ranged shots is playing (skill, dodge, stagger...): don't cut it. */
	bool IsNonRangedMontagePlaying(const UAnimInstance* Anim) const;
	/** Blends out this weapon's ranged shot montages (quick put-away). */
	void StopRangedMontages(UAnimInstance* Anim) const;
	FTimerHandle AutoHolsterTimer;
	/** The current put-away request came from Put Away Weapon (may cut a ranged shot, plays faster). */
	bool bQuickHolster = false;

	/** Spawns a slot's projectile at Start (moved to the chest if cover blocks it), aimed at the crosshair. */
	AActor* SpawnProjectileFrom(const FVector& Start, TSubclassOf<AActor> ProjectileClass, const FAttackSlot& Slot, bool bMelee,
		const FProjectileCast& CastSettings);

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

	/** Enemies the current hit window already hit (reset when a swing or a hit window starts). */
	TArray<TWeakObjectPtr<AActor>> MeleeHitActorsThisWindow;
	bool bSlamFired = false;

	/** The current hit window's damage, compared to the melee slot's Damage (back to 1 when a swing starts). */
	float MeleeHitWindowMultiplier = 1.f;

	/** The current hit window's push, compared to the melee slot's Knockback. */
	float MeleeHitWindowKnockback = 1.f;

	// Weapon Size: how big the melee weapon is now, compared to normal, and the change that is running
	void TickMeleeWeaponSize();
	void ApplyMeleeWeaponSize(float Size);
	FTimerHandle WeaponSizeTimer;
	float MeleeWeaponSize = 1.f;
	float WeaponSizeFrom = 1.f;
	float WeaponSizeTarget = 1.f;
	double WeaponSizeStartTime = 0.0;
	float WeaponSizeBlendTime = 0.f;
};
