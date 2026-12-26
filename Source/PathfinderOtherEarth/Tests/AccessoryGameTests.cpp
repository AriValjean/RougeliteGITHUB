// AccessoryGameTests.cpp
// Tries the hit, kill and dash accessories with the real player, real dashes, a real weapon and the real table, in a Forest room.
// Needs a running game, so it isn't in the editor's test list. Run it with:
//   UnrealEditor-Cmd <project> /Engine/Maps/Entry -game -nullrhi -nosound -benchmark -fps=30
//     -ExecCmds="Automation RunTests PathfinderAccessories;Quit"
// It writes to the save file of the project it runs in.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Accessory/AccessoryManagerComponent.h"
#include "Combat/HealthComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Items/WeaponBase.h"
#include "Items/WeaponManagerComponent.h"
#include "Kismet/GameplayStatics.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Skills/SkillBase.h"
#include "Skills/SkillComponent.h"
#include "Skills/Skill_MarkedDagger.h"
#include "Stats/StatsManagerComponent.h"
#include "Tests/AutomationCommon.h"

class FAccessoriesCommand : public IAutomationLatentCommand
{
public:
	explicit FAccessoriesCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			World = Context.WorldType == EWorldType::Game && Context.World() ? Context.World() : World;
		}
		Player = World ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
		if (FPlatformTime::Seconds() - StartTime > 180.0)
		{
			Test->AddError(FString::Printf(TEXT("took too long (step %d, class %d)"), Step, ClassIndex));
			return true;
		}
		if (!Player || !World->HasBegunPlay() || (Step == 0 && World->GetTimeSeconds() < 3.0))
		{
			return false;
		}
		Skills = Player->FindComponentByClass<USkillComponent>();
		Stats = Player->FindComponentByClass<UStatsManagerComponent>();
		Health = UHealthComponent::FindHealthComponent(Player);
		UAccessoryManagerComponent* Accessories = Player->FindComponentByClass<UAccessoryManagerComponent>();
		UWeaponManagerComponent* Weapons = Player->FindComponentByClass<UWeaponManagerComponent>();
		if (!Skills || !Stats || !Health || !Accessories || !Weapons)
		{
			Test->AddError(TEXT("missing player component"));
			return true;
		}

		const double Clock = World->GetTimeSeconds();
		const double Waited = Clock - StepTime;
		auto Next = [&]() { ++Step; StepTime = Clock; return false; };
		auto Give = [&](const TCHAR* Id) { Test->TestTrue(FString(TEXT("in the table: ")) + Id, Accessories->AddAccessory(Id)); };
		const float WalkSpeed = Player->GetCharacterMovement()->MaxWalkSpeed;
		static const ECharacterClass Classes[] = { ECharacterClass::Rogue, ECharacterClass::Ranger, ECharacterClass::Wizard, ECharacterClass::Warrior };

		switch (Step)
		{
		case 0: // three enemies that stand still
		{
			Home = Player->GetActorLocation();
			UClass* EnemyClass = LoadClass<AEnemyCharacterBase>(nullptr, TEXT("/Game/Characters/Enemies/Forest/BP_Enemy_Melee.BP_Enemy_Melee_C"));
			for (int32 Index = 0; Index < 3; ++Index)
			{
				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				ACharacter* Enemy = World->SpawnActor<ACharacter>(EnemyClass, Home + FVector(5000.f + Index * 200.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
				if (!Enemy)
				{
					Test->AddError(TEXT("enemy didn't spawn"));
					return true;
				}
				if (AController* AI = Enemy->GetController()) { AI->Destroy(); }
				Enemy->GetCharacterMovement()->GravityScale = 0.f;
				Enemies.Add(Enemy);
			}
			return Next();
		}
		case 1: // no accessories: a hit is what it was
		{
			if (Waited < 0.5) { return false; }
			Test->TestEqual(TEXT("starts without accessories"), Accessories->GetAccessoryCounts().Num(), 0);
			Heal();
			const float Expected = 10.f * 100.f / (100.f + UHealthComponent::FindHealthComponent(Enemies[0].Get())->GetEffectiveDefense());
			for (const EHitSource Source : { EHitSource::WeaponMelee, EHitSource::WeaponRanged, EHitSource::Skill })
			{
				Test->TestEqual(TEXT("damage unchanged"), Hit(Enemies[0].Get(), 10.f, Source), Expected, 0.01f);
			}
			Give(TEXT("Acc_Footwear_WindcallersAnklet"));
			return Next();
		}

		// Windcaller's Anklet with every class's real dash, above all the Warrior's Charge, which changes the walk speed itself.
		case 2:
			if (Waited < 0.3) { return false; }
			Weapons->SetClass(Classes[ClassIndex]);
			return Next();
		case 3:
			if (Waited < 1.5) { return false; }
			Player->SetActorLocation(Home, false, nullptr, ETeleportType::TeleportPhysics);
			Skills->ResetCooldown(ESkillSlot::Dash);
			SpeedBefore = WalkSpeed;
			Test->TestTrue(Label(TEXT("dash works")), Skills->TryActivateSkill(ESkillSlot::Dash));
			return Next();
		case 4:
			if (Dashing() || Waited < 0.2) { return Waited > 8.0 ? Fail(TEXT("the dash never ended")) : false; }
			return Next();
		case 5:
			if (Waited < 0.2) { return false; }
			Test->TestEqual(Label(TEXT("20% faster after the dash")), WalkSpeed, SpeedBefore * 1.2f, 1.f);
			if (!bSecondDash) // a second one while the buff runs
			{
				bSecondDash = true;
				Skills->ResetCooldown(ESkillSlot::Dash);
				Test->TestTrue(Label(TEXT("second dash works")), Skills->TryActivateSkill(ESkillSlot::Dash));
				Step = 4;
				StepTime = Clock;
				return false;
			}
			return Next();
		case 6:
			if (Waited < 2.2) { return false; }
			Test->TestEqual(Label(TEXT("normal speed again")), WalkSpeed, SpeedBefore, 1.f);
			bSecondDash = false;
			if (++ClassIndex < UE_ARRAY_COUNT(Classes))
			{
				Step = 2;
				StepTime = Clock;
				return false;
			}
			ClassIndex = 0;
			Weapons->SetClass(ECharacterClass::Rogue);
			return Next();

		case 7: // Hairsbreadth: a hit during a real dash. Bell: the third dash
			if (Waited < 1.5) { return false; }
			Give(TEXT("Acc_Footwear_HairsbreadthAnklet"));
			Give(TEXT("Acc_Relic_ThriceStruckBell"));
			Dashes = 0;
			return Next();
		case 8:
			if (Waited < 0.5) { return false; }
			Player->SetActorLocation(Home, false, nullptr, ETeleportType::TeleportPhysics);
			Skills->ResetCooldown(ESkillSlot::Dash);
			Heal();
			Skills->TryActivateSkill(ESkillSlot::Dash);
			bDodged = false;
			return Next();
		case 9:
			if (Dashes == 0 && !bDodged && Skills->HasStateTag(TAG_State_Invincible))
			{
				bDodged = true;
				HurtPlayer(5.f);
				Test->TestTrue(TEXT("dodged with the dash: crit ready"), Skills->HasStateTag(TAG_State_AmbushCrit));
			}
			// The enemies stand where the dash ends, so the shockwave has something to hit.
			for (int32 Index = 0; Index < Enemies.Num(); ++Index)
			{
				Enemies[Index]->SetActorLocation(Player->GetActorLocation() + FVector(0.f, (Index - 1) * 150.f, 0.f) + Player->GetActorForwardVector() * 150.f, false, nullptr, ETeleportType::TeleportPhysics);
			}
			if (Dashing() || Waited < 0.4) { return false; }
			Test->TestTrue(TEXT("dodge tried"), bDodged || Dashes > 0);
			++Dashes;
			Test->TestEqual(FString::Printf(TEXT("dash %d: shockwave only on the third"), Dashes), Hurt(Enemies[1].Get()), Dashes == 3);
			if (Dashes < 3)
			{
				Step = 8;
				StepTime = Clock;
				return false;
			}
			return Next();

		case 10: // Choker, then a real melee hit with Oculus and the Sigil
		{
			if (Waited < 1.0) { return false; }
			// Put on right before the hit: the room has real enemies, and one of their hits would use up the barrier and its cooldown.
			Health->ClearBarrier();
			Give(TEXT("Acc_Neckwear_StubbornHeartChoker"));
			HurtPlayer(Health->GetMaxHealth() * 0.2f / (100.f / (100.f + Health->GetEffectiveDefense())));
			Test->TestEqual(TEXT("big hit: 8% barrier"), Health->GetBarrier(), Health->GetMaxHealth() * 0.08f, 0.1f);

			Give(TEXT("Acc_Relic_ThalvornsSigil"));
			PlaceEnemies(400.f);
			Heal();
			WeaponHit(Weapons, true);
			Test->TestTrue(TEXT("Sigil: lightning jumps to both others"), Hurt(Enemies[1].Get()) && Hurt(Enemies[2].Get()));
			return Next();
		}
		case 11:
			if (Waited < 0.5) { return false; }
			Heal();
			WeaponHit(Weapons, false);
			Test->TestFalse(TEXT("Sigil: not for shots"), Hurt(Enemies[1].Get()));
			Give(TEXT("Acc_Eyewear_OculusOfRuin"));
			PlaceEnemies(200.f);
			Heal();
			WeaponHit(Weapons, false);
			Test->TestTrue(TEXT("Oculus: a shot explodes"), Hurt(Enemies[1].Get()));
			return Next();
		case 12: // Reaper's Hourglass, the Locket and the Basic's real cooldown. The Rogue's mark must not store accessory bonuses
		{
			if (Waited < 0.5) { return false; }
			Give(TEXT("Acc_Timekeeping_ReapersHourglass"));
			Give(TEXT("Acc_Neckwear_SanguineLocket"));
			Heal();
			PlaceEnemies(400.f);
			Skills->ResetCooldown(ESkillSlot::Basic);
			const FVector ToEnemy = Enemies[0]->GetActorLocation() - Player->GetActorLocation();
			Player->SetActorRotation(FRotator(0.f, ToEnemy.Rotation().Yaw, 0.f));
			Player->GetController()->SetControlRotation(ToEnemy.Rotation());
			Test->TestTrue(TEXT("Basic works"), Skills->TryActivateSkill(ESkillSlot::Basic));
			return Next();
		}
		case 13:
		{
			const USkill_MarkedDagger* Mark = Cast<USkill_MarkedDagger>(Skills->GetSkill(ESkillSlot::Basic));
			AActor* Marked = Mark ? Mark->GetMarkedTarget() : nullptr;
			if (!Marked && Waited < 3.0) { return false; }
			if (Marked)
			{
				Give(TEXT("Acc_Relic_GlassPact"));
				const float Stored = Mark->GetStoredMarkDamage();
				const float Taken = UHealthComponent::FindHealthComponent(Marked)->GetDamageTakenMultiplier();
				Hit(Marked, 10.f, EHitSource::Skill);
				Test->TestEqual(TEXT("mark stores the hit without accessory bonuses"), Mark->GetStoredMarkDamage() - Stored, 10.f * Taken, 0.01f);
			}
			else
			{
				Test->AddInfo(TEXT("ACCESSORIES: the thrown mark hit nobody, so the stored damage wasn't checked"));
				Give(TEXT("Acc_Relic_GlassPact"));
			}
			Health->RestoreCurrentHealth(Health->GetMaxHealth() * 0.5f);
			const float HealthBefore = Health->GetCurrentHealth();
			const float CooldownBefore = Skills->GetCooldownRemaining(ESkillSlot::Basic);
			UHealthComponent::FindHealthComponent(Enemies[2].Get())->Kill(Player);
			Test->TestEqual(TEXT("Locket: a kill heals 2%"), Health->GetCurrentHealth() - HealthBefore, Health->GetMaxHealth() * 0.02f, 0.1f);
			if (CooldownBefore > 1.f)
			{
				Test->TestEqual(TEXT("Reaper's Hourglass: 1 s off the Basic"), CooldownBefore - Skills->GetCooldownRemaining(ESkillSlot::Basic), 1.f, 0.05f);
			}
			else { Test->AddInfo(FString::Printf(TEXT("ACCESSORIES: Basic cooldown was %.1f, not checked"), CooldownBefore)); }

			// Everything at once, to see that nothing breaks. The rest is in AccessoryTests.cpp.
			for (const TCHAR* Id : { TEXT("Acc_Handwear_DuelistsGrips"), TEXT("Acc_Ring_HeraldsSignet"), TEXT("Acc_Handwear_BrawlersWraps"), TEXT("Acc_Ring_MercyTakersBand"),
				TEXT("Acc_Handwear_EchoingBracer"), TEXT("Acc_Eyewear_PredatorsMonocle"), TEXT("Acc_Ring_FrenzyBand") })
			{
				Give(Id);
			}
			return Next();
		}
		case 14:
			if (Waited < 0.3) { return false; }
			Heal();
			PlaceEnemies(200.f);
			WeaponHit(Weapons, true);
			WeaponHit(Weapons, false);
			Test->TestTrue(TEXT("still alive with everything"), !Health->IsDead());
			Test->AddInfo(TEXT("ACCESSORIES: all steps done"));
			return true;
		default:
			return true;
		}
	}

private:
	bool Fail(const TCHAR* Why)
	{
		Test->AddError(Label(Why));
		return true;
	}

	FString Label(const TCHAR* What) const { return FString::Printf(TEXT("class %d%s: %s"), ClassIndex, bSecondDash ? TEXT(", second dash") : TEXT(""), What); }

	bool Dashing() const
	{
		const USkillBase* Dash = Skills->GetSkill(ESkillSlot::Dash);
		return Dash && Dash->IsActive();
	}

	void Heal()
	{
		for (const TWeakObjectPtr<ACharacter>& Enemy : Enemies)
		{
			UHealthComponent* EnemyHealth = UHealthComponent::FindHealthComponent(Enemy.Get());
			EnemyHealth->RestoreCurrentHealth(EnemyHealth->GetMaxHealth());
		}
		Health->RestoreCurrentHealth(Health->GetMaxHealth());
	}

	static bool Hurt(const AActor* Enemy) { return UHealthComponent::FindHealthComponent(Enemy)->GetHealthPercent() < 0.999f; }

	void PlaceEnemies(float Gap)
	{
		for (int32 Index = 0; Index < Enemies.Num(); ++Index)
		{
			Enemies[Index]->GetCharacterMovement()->StopMovementImmediately();
			Enemies[Index]->SetActorLocation(Home + FVector(300.f, Index * Gap, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		}
		Player->SetActorLocation(Home, false, nullptr, ETeleportType::TeleportPhysics);
	}

	float Hit(AActor* Target, float Amount, EHitSource Source) const
	{
		FDamageInfo Info;
		Info.Amount = Amount;
		Info.Source = Source;
		Info.Instigator = Player;
		float Done = 0.f;
		UHealthComponent::FindHealthComponent(Target)->TakeDamage(Info, Done);
		return Done;
	}

	void HurtPlayer(float Amount) const
	{
		FDamageInfo Info;
		Info.Amount = Amount;
		Info.Instigator = Enemies[0].Get();
		float Done = 0.f;
		Health->TakeDamage(Info, Done);
	}

	/** The equipped weapon hits the first enemy, the way a swing or a shot does. */
	void WeaponHit(const UWeaponManagerComponent* Weapons, bool bMelee) const
	{
		float Done = 0.f;
		bool bCrit = false;
		AWeaponBase* Weapon = Weapons->GetEquippedWeapon();
		Test->TestTrue(TEXT("the weapon hits"), Weapon && Weapon->ApplyWeaponHit(Enemies[0].Get(), bMelee, Done, bCrit));
	}

	FAutomationTestBase* Test;
	ACharacter* Player = nullptr;
	USkillComponent* Skills = nullptr;
	UStatsManagerComponent* Stats = nullptr;
	UHealthComponent* Health = nullptr;
	TArray<TWeakObjectPtr<ACharacter>> Enemies;
	FVector Home = FVector::ZeroVector;
	int32 Step = 0, ClassIndex = 0, Dashes = 0;
	bool bSecondDash = false, bDodged = false;
	float SpeedBefore = 0.f;
	double StepTime = 0.0;
	const double StartTime = FPlatformTime::Seconds();
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccessoriesGameTest, "PathfinderAccessories.Effects", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FAccessoriesGameTest::RunTest(const FString& Parameters)
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game && Context.OwningGameInstance)
		{
			Context.OwningGameInstance->GetSubsystem<URoomFlowSubsystem>()->EndRun(false);
		}
	}
	AutomationOpenMap(TEXT("/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FAccessoriesCommand(this));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
