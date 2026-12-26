// AccessoryTests.cpp
// Automated checks for accessories that react to hits, kills and dashes. In the editor: Tools → Test Automation → Pathfinder.
//   Pathfinder.Accessories.NoChange, Damage, Kills, Dash, Hits   the rules, in a small temporary world with fake time and their own table
//   Pathfinder.Accessories.Table                                 the real DT_AccessoriesCPP: every row can work
// Tests/AccessoryGameTests.cpp plays the real game with the real table.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Accessory/AccessoryEffects_Damage.h"
#include "Accessory/AccessoryEffects_Dash.h"
#include "Accessory/AccessoryEffects_Hit.h"
#include "Accessory/AccessoryEffects_Kill.h"
#include "Accessory/AccessoryManagerComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NiagaraSystem.h"
#include "Skills/SkillComponent.h"
#include "Sound/SoundBase.h"
#include "Stats/StatsManagerComponent.h"

namespace
{
	constexpr EAutomationTestFlags AccessoryTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** A temporary game world with a player who can hold accessories. Everyone has 1000 health and no Defense. */
	struct FAccessoryTestWorld
	{
		UWorld* World = nullptr;
		UDataTable* StatsTable = nullptr;
		UDataTable* Accessories = nullptr;
		ACharacter* Player = nullptr;

		FAccessoryTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("PathfinderAccessoryWorld"));
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			World->SetBegunPlay(true); // normally done by the game mode, which this world doesn't have

			StatsTable = NewObject<UDataTable>();
			StatsTable->AddToRoot();
			StatsTable->RowStruct = FCharacterStatsRow::StaticStruct();
			FCharacterStatsRow Stats;
			Stats.BaseMaxHealth = 1000.f;
			Stats.BaseDefense = 0.f;
			StatsTable->AddRow(TEXT("Test"), Stats);

			Accessories = NewObject<UDataTable>();
			Accessories->AddToRoot();
			Accessories->RowStruct = FAccessoryData::StaticStruct();

			Player = Spawn(FVector::ZeroVector, true);
		}

		~FAccessoryTestWorld()
		{
			StatsTable->RemoveFromRoot();
			Accessories->RemoveFromRoot();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		void Run(float Seconds)
		{
			for (float Time = 0.f; Time < Seconds; Time += 1.f / 60.f)
			{
				World->Tick(LEVELTICK_All, 1.f / 60.f);
				++GFrameCounter;
			}
		}

		ACharacter* Spawn(const FVector& Location, bool bPlayer = false)
		{
			const FTransform Transform(Location);
			ACharacter* Character = World->SpawnActorDeferred<ACharacter>(ACharacter::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Character->GetCharacterMovement()->GravityScale = 0.f;
			UStatsManagerComponent* Stats = NewObject<UStatsManagerComponent>(Character);
			Stats->ClassStatsRow.DataTable = StatsTable;
			Stats->ClassStatsRow.RowName = TEXT("Test");
			Character->AddInstanceComponent(Stats);
			Character->AddInstanceComponent(NewObject<UHealthComponent>(Character));
			Character->AddInstanceComponent(NewObject<UStatusEffectComponent>(Character));
			if (bPlayer)
			{
				UAccessoryManagerComponent* Manager = NewObject<UAccessoryManagerComponent>(Character);
				const FObjectProperty* Table = FindFProperty<FObjectProperty>(UAccessoryManagerComponent::StaticClass(), TEXT("AccessoryTable"));
				Table->SetObjectPropertyValue_InContainer(Manager, Accessories);
				Character->AddInstanceComponent(Manager);
				Character->AddInstanceComponent(NewObject<USkillComponent>(Character));
			}
			Character->FinishSpawning(Transform);
			Character->RegisterAllComponents();
			Stats->InitializeStats();
			return Character;
		}

		/** Adds a row that uses this effect and gives the player one copy. Give() with the same name adds a copy. */
		void Add(FName Id, UClass* Effect, TFunctionRef<void(FAccessoryData&)> Fill)
		{
			FAccessoryData Row;
			Row.Effect = Effect;
			Fill(Row);
			Accessories->AddRow(Id, Row);
			Give(Id);
		}

		void Give(FName Id) const { Player->FindComponentByClass<UAccessoryManagerComponent>()->AddAccessory(Id); }

		/** One hit of the player. Returns what it did. */
		float Hit(AActor* Target, EHitSource Source, float Amount = 100.f, bool bCrit = false) const
		{
			FDamageInfo Info;
			Info.Amount = Amount;
			Info.Source = Source;
			Info.bIsCritical = bCrit;
			Info.Instigator = Player;
			float Done = 0.f;
			UHealthComponent::FindHealthComponent(Target)->TakeDamage(Info, Done);
			return Done;
		}

		/** The player gets hit. */
		void Hurt(AActor* Attacker, float Amount) const
		{
			FDamageInfo Info;
			Info.Amount = Amount;
			Info.Instigator = Attacker;
			float Done = 0.f;
			Health()->TakeDamage(Info, Done);
		}

		void Kill() { UHealthComponent::FindHealthComponent(Spawn(FVector(5000.f, 0.f, 0.f)))->Kill(Player); }

		/** What a dash announces. There is no real dash here (game test), so for the effects it is over at once. */
		void Dash() const { Skills()->OnSkillActivated.Broadcast(ESkillSlot::Dash); }

		USkillComponent* Skills() const { return Player->FindComponentByClass<USkillComponent>(); }
		UHealthComponent* Health() const { return UHealthComponent::FindHealthComponent(Player); }
		float Stat(ECharacterStatType Type) const { return Player->FindComponentByClass<UStatsManagerComponent>()->GetTotal(Type); }
	};

	float AccessoryHealthOf(const AActor* Actor) { return UHealthComponent::FindHealthComponent(Actor)->GetCurrentHealth(); }
	void AccessorySetHealth(const AActor* Actor, float Health) { UHealthComponent::FindHealthComponent(Actor)->RestoreCurrentHealth(Health); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccessoryNoChangeTest, "Pathfinder.Accessories.NoChange", AccessoryTestFlags)
bool FAccessoryNoChangeTest::RunTest(const FString& Parameters)
{
	FAccessoryTestWorld Test;
	AActor* Enemy = Test.Spawn(FVector(200.f, 0.f, 0.f));
	for (const EHitSource Source : { EHitSource::Other, EHitSource::WeaponMelee, EHitSource::WeaponRanged, EHitSource::Skill, EHitSource::Accessory })
	{
		TestEqual(TEXT("no accessories: damage is what it was"), Test.Hit(Enemy, Source), 100.f);
	}
	const float Before = Test.Health()->GetCurrentHealth();
	Test.Hurt(Enemy, 50.f);
	TestEqual(TEXT("enemies hit as hard as before"), Test.Health()->GetCurrentHealth(), Before - 50.f);
	Test.Hurt(nullptr, 50.f);
	TestEqual(TEXT("damage from nobody"), Test.Health()->GetCurrentHealth(), Before - 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccessoryDamageTest, "Pathfinder.Accessories.Damage", AccessoryTestFlags)
bool FAccessoryDamageTest::RunTest(const FString& Parameters)
{
	{
		FAccessoryTestWorld Test;
		AActor* Enemy = Test.Spawn(FVector(200.f, 0.f, 0.f));
		Test.Add(TEXT("Signet"), UAccessoryEffect_HealthyTarget::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.4f; Row.PerStack = 0.2f; Row.Threshold = 0.9f; });
		TestEqual(TEXT("healthy enemy: +40%"), Test.Hit(Enemy, EHitSource::Skill), 140.f, 0.01f);
		TestEqual(TEXT("at 86% health: nothing"), Test.Hit(Enemy, EHitSource::Skill), 100.f, 0.01f);
		AccessorySetHealth(Enemy, 1000.f);
		Test.Give(TEXT("Signet"));
		TestEqual(TEXT("two copies: +60%"), Test.Hit(Enemy, EHitSource::WeaponRanged), 160.f, 0.01f);
		AccessorySetHealth(Enemy, 1000.f);
		TestEqual(TEXT("not for damage from accessories"), Test.Hit(Enemy, EHitSource::Accessory), 100.f, 0.01f);

		// Bonuses add up, Glass Pact multiplies on top.
		AccessorySetHealth(Enemy, 1000.f);
		Test.Add(TEXT("Wraps"), UAccessoryEffect_CloseRange::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.15f; Row.Radius = 500.f; });
		TestEqual(TEXT("60% + 15%"), Test.Hit(Enemy, EHitSource::Skill), 175.f, 0.01f);
		AccessorySetHealth(Enemy, 1000.f);
		Test.Add(TEXT("Glass"), UAccessoryEffect_DamageMultiplier::StaticClass(), [](FAccessoryData& Row)
		{
			Row.Magnitude = 0.4f;
			FStatModifier& Cost = Row.StatModifiers.AddDefaulted_GetRef();
			Cost.StatType = ECharacterStatType::MaxHealth;
			Cost.Mode = EModifierMode::Percent;
			Cost.BaseValue = -0.3f;
		});
		TestEqual(TEXT("1.75 x 1.4"), Test.Hit(Enemy, EHitSource::Skill), 245.f, 0.01f);
		TestEqual(TEXT("30% less health"), Test.Health()->GetMaxHealth(), 700.f, 0.01f);
		AActor* FarAway = Test.Spawn(FVector(800.f, 0.f, 0.f));
		AccessorySetHealth(FarAway, 500.f);
		TestEqual(TEXT("far and hurt: only Glass Pact"), Test.Hit(FarAway, EHitSource::Skill), 140.f, 0.01f);
	}
	{
		FAccessoryTestWorld Test;
		AActor* Enemy = Test.Spawn(FVector(200.f, 0.f, 0.f));
		Test.Add(TEXT("Band"), UAccessoryEffect_WoundedTarget::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.2f; Row.Threshold = 0.35f; });
		TestEqual(TEXT("healthy: nothing"), Test.Hit(Enemy, EHitSource::Skill), 100.f, 0.01f);
		AccessorySetHealth(Enemy, 340.f);
		TestEqual(TEXT("below 35%: +20%"), Test.Hit(Enemy, EHitSource::Skill), 120.f, 0.01f);
	}
	{
		FAccessoryTestWorld Test;
		AActor* Enemy = Test.Spawn(FVector(200.f, 0.f, 0.f));
		Test.Add(TEXT("Grips"), UAccessoryEffect_Weave::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.15f; Row.PerStack = 0.1f; Row.Duration = 2.f; });
		TestEqual(TEXT("first hit: nothing yet"), Test.Hit(Enemy, EHitSource::WeaponMelee), 100.f, 0.01f);
		TestEqual(TEXT("then a shot: +15%"), Test.Hit(Enemy, EHitSource::WeaponRanged), 115.f, 0.01f);
		TestEqual(TEXT("only one shot"), Test.Hit(Enemy, EHitSource::WeaponRanged), 100.f, 0.01f);
		TestEqual(TEXT("and back"), Test.Hit(Enemy, EHitSource::WeaponMelee), 115.f, 0.01f);
		Test.Run(2.1f);
		TestEqual(TEXT("too late"), Test.Hit(Enemy, EHitSource::WeaponRanged), 100.f, 0.01f);
	}
	{
		FAccessoryTestWorld Test;
		AActor* Enemy = Test.Spawn(FVector(200.f, 0.f, 0.f));
		Test.Add(TEXT("Bracer"), UAccessoryEffect_AfterSkill::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.25f; Row.Count = 2; Row.Duration = 4.f; });
		TestEqual(TEXT("no skill used"), Test.Hit(Enemy, EHitSource::WeaponRanged), 100.f, 0.01f);
		Test.Skills()->OnSkillActivated.Broadcast(ESkillSlot::Basic);
		TestEqual(TEXT("the skill itself gets nothing"), Test.Hit(Enemy, EHitSource::Skill), 100.f, 0.01f);
		TestEqual(TEXT("first weapon hit"), Test.Hit(Enemy, EHitSource::WeaponRanged), 125.f, 0.01f);
		TestEqual(TEXT("second weapon hit"), Test.Hit(Enemy, EHitSource::WeaponMelee), 125.f, 0.01f);
		TestEqual(TEXT("third: nothing"), Test.Hit(Enemy, EHitSource::WeaponMelee), 100.f, 0.01f);
		Test.Skills()->OnSkillActivated.Broadcast(ESkillSlot::Basic);
		Test.Run(4.1f);
		TestEqual(TEXT("too late"), Test.Hit(Enemy, EHitSource::WeaponMelee), 100.f, 0.01f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccessoryKillsTest, "Pathfinder.Accessories.Kills", AccessoryTestFlags)
bool FAccessoryKillsTest::RunTest(const FString& Parameters)
{
	FAccessoryTestWorld Test;
	Test.Add(TEXT("Locket"), UAccessoryEffect_KillHeal::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.02f; Row.PerStack = 0.02f; });
	Test.Add(TEXT("Frenzy"), UAccessoryEffect_KillFrenzy::StaticClass(), [](FAccessoryData& Row)
	{
		Row.Magnitude = 0.3f; Row.SecondMagnitude = 0.2f; Row.Threshold = 1.5f; Row.Count = 3; Row.Duration = 5.f;
	});
	const float AttackSpeed = Test.Stat(ECharacterStatType::AttackSpeed);
	const float MoveSpeed = Test.Stat(ECharacterStatType::MovementSpeed);

	Test.Health()->RestoreCurrentHealth(500.f);
	AActor* Enemy = Test.Spawn(FVector(200.f, 0.f, 0.f));
	Test.Hit(Enemy, EHitSource::Skill, 5000.f);
	TestEqual(TEXT("a skill kill heals 2%"), Test.Health()->GetCurrentHealth(), 520.f, 0.01f);
	Test.Give(TEXT("Locket"));
	Test.Kill();
	TestEqual(TEXT("two copies: 4%, and instant kills count"), Test.Health()->GetCurrentHealth(), 560.f, 0.01f);

	Test.Run(1.6f);
	Test.Kill();
	TestEqual(TEXT("third kill, but too slow"), Test.Stat(ECharacterStatType::AttackSpeed), AttackSpeed, 0.001f);
	Test.Kill();
	Test.Kill();
	TestEqual(TEXT("3 fast kills: attack speed"), Test.Stat(ECharacterStatType::AttackSpeed), AttackSpeed * 1.3f, 0.001f);
	TestEqual(TEXT("3 fast kills: move speed"), Test.Stat(ECharacterStatType::MovementSpeed), MoveSpeed * 1.2f, 0.01f);
	Test.Run(4.9f);
	TestEqual(TEXT("still there"), Test.Stat(ECharacterStatType::AttackSpeed), AttackSpeed * 1.3f, 0.001f);
	Test.Run(0.2f);
	TestEqual(TEXT("over: attack speed"), Test.Stat(ECharacterStatType::AttackSpeed), AttackSpeed, 0.001f);
	TestEqual(TEXT("over: move speed"), Test.Stat(ECharacterStatType::MovementSpeed), MoveSpeed, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccessoryDashTest, "Pathfinder.Accessories.Dash", AccessoryTestFlags)
bool FAccessoryDashTest::RunTest(const FString& Parameters)
{
	FAccessoryTestWorld Test;
	AActor* Enemy = Test.Spawn(FVector(200.f, 0.f, 0.f));
	Test.Add(TEXT("Windcaller"), UAccessoryEffect_DashSpeed::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.2f; Row.Duration = 2.f; Row.DurationPerStack = 1.f; });
	Test.Add(TEXT("Hairsbreadth"), UAccessoryEffect_DashDodge::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 1.f; Row.Duration = 2.f; Row.InternalCooldown = 3.f; });
	const float MoveSpeed = Test.Stat(ECharacterStatType::MovementSpeed);

	Test.Skills()->OnSkillActivated.Broadcast(ESkillSlot::Basic);
	Test.Run(0.2f);
	TestEqual(TEXT("only the dash"), Test.Stat(ECharacterStatType::MovementSpeed), MoveSpeed, 0.01f);
	Test.Dash();
	Test.Run(0.2f);
	TestEqual(TEXT("after a dash: +20%"), Test.Stat(ECharacterStatType::MovementSpeed), MoveSpeed * 1.2f, 0.01f);
	Test.Dash();
	Test.Run(1.9f);
	TestEqual(TEXT("a second dash starts the time again, and doesn't add up"), Test.Stat(ECharacterStatType::MovementSpeed), MoveSpeed * 1.2f, 0.01f);
	Test.Run(0.4f);
	TestEqual(TEXT("over"), Test.Stat(ECharacterStatType::MovementSpeed), MoveSpeed, 0.01f);
	Test.Give(TEXT("Windcaller"));
	Test.Dash();
	Test.Run(2.8f);
	TestEqual(TEXT("two copies: a second longer, not faster"), Test.Stat(ECharacterStatType::MovementSpeed), MoveSpeed * 1.2f, 0.01f);
	Test.Run(1.f);

	auto CritReady = [&]() { return Test.Skills()->HasStateTag(TAG_State_AmbushCrit); };
	Test.Dash();
	Test.Hurt(Enemy, 10.f);
	TestFalse(TEXT("got hit during the dash: no reward"), CritReady());
	Test.Skills()->AddStateTag(TAG_State_Invincible);
	Test.Hurt(Enemy, 10.f);
	TestTrue(TEXT("dodged: the next weapon hit is a crit"), CritReady());
	TestTrue(TEXT("used by one hit"), Test.Skills()->ConsumeAmbushCrit() && !Test.Skills()->ConsumeAmbushCrit());
	Test.Dash();
	Test.Hurt(Enemy, 10.f);
	TestFalse(TEXT("not again within 3 s"), CritReady());
	Test.Run(3.1f);
	Test.Hurt(Enemy, 10.f);
	TestFalse(TEXT("invincible for another reason: no reward"), CritReady());
	Test.Dash();
	Test.Hurt(Enemy, 10.f);
	TestTrue(TEXT("ready again"), CritReady());
	Test.Run(2.1f);
	TestFalse(TEXT("lost after 2 s"), CritReady());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccessoryHitsTest, "Pathfinder.Accessories.Hits", AccessoryTestFlags)
bool FAccessoryHitsTest::RunTest(const FString& Parameters)
{
	{
		FAccessoryTestWorld Test;
		AActor* Enemy = Test.Spawn(FVector(200.f, 0.f, 0.f));
		Test.Add(TEXT("Monocle"), UAccessoryEffect_CritFrenzy::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.08f; Row.Count = 3; Row.Duration = 3.f; });
		const float AttackSpeed = Test.Stat(ECharacterStatType::AttackSpeed);
		Test.Hit(Enemy, EHitSource::WeaponRanged, 10.f);
		TestEqual(TEXT("no crit, no speed"), Test.Stat(ECharacterStatType::AttackSpeed), AttackSpeed, 0.001f);
		for (const float Expected : { 1.08f, 1.16f, 1.24f, 1.24f })
		{
			Test.Hit(Enemy, EHitSource::Skill, 10.f, true);
			TestEqual(TEXT("adds up to 3 times"), Test.Stat(ECharacterStatType::AttackSpeed), AttackSpeed * Expected, 0.001f);
		}
		Test.Run(3.1f);
		TestEqual(TEXT("over"), Test.Stat(ECharacterStatType::AttackSpeed), AttackSpeed, 0.001f);
		Test.Hit(Enemy, EHitSource::Skill, 10.f, true);
		TestEqual(TEXT("starts at one again"), Test.Stat(ECharacterStatType::AttackSpeed), AttackSpeed * 1.08f, 0.001f);

		Test.Add(TEXT("Choker"), UAccessoryEffect_HurtBarrier::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.08f; Row.Threshold = 0.1f; Row.InternalCooldown = 8.f; });
		Test.Hurt(Enemy, 90.f);
		TestEqual(TEXT("small hit: no barrier"), Test.Health()->GetBarrier(), 0.f);
		Test.Hurt(Enemy, 150.f);
		TestEqual(TEXT("big hit: 8% barrier"), Test.Health()->GetBarrier(), 80.f, 0.01f);
		Test.Run(7.f);
		TestEqual(TEXT("faded"), Test.Health()->GetBarrier(), 0.f);
		Test.Hurt(Enemy, 150.f);
		TestEqual(TEXT("not again within 8 s"), Test.Health()->GetBarrier(), 0.f);
	}
	{
		FAccessoryTestWorld Test;
		AActor* Enemy = Test.Spawn(FVector(2000.f, 0.f, 0.f));
		AActor* Near = Test.Spawn(FVector(2200.f, 0.f, 0.f));
		AActor* Far = Test.Spawn(FVector(2700.f, 0.f, 0.f));
		Test.Add(TEXT("Oculus"), UAccessoryEffect_WeaponExplosion::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.4f; Row.Radius = 300.f; Row.InternalCooldown = 0.1f; });
		Test.Hit(Enemy, EHitSource::WeaponRanged);
		TestEqual(TEXT("the enemy hit: 100 + 40"), AccessoryHealthOf(Enemy), 860.f, 0.01f);
		TestEqual(TEXT("next to it: 40, and only once"), AccessoryHealthOf(Near), 960.f, 0.01f);
		TestEqual(TEXT("too far"), AccessoryHealthOf(Far), 1000.f);
		TestEqual(TEXT("never the player"), Test.Health()->GetCurrentHealth(), 1000.f);
		Test.Hit(Near, EHitSource::WeaponMelee);
		TestEqual(TEXT("same swing, second enemy: no second explosion"), AccessoryHealthOf(Near), 860.f, 0.01f);
		Test.Run(0.2f);
		Test.Hit(Enemy, EHitSource::Skill);
		TestEqual(TEXT("skills don't explode"), AccessoryHealthOf(Near), 860.f, 0.01f);
	}
	{
		FAccessoryTestWorld Test;
		TArray<AActor*> Row;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Row.Add(Test.Spawn(FVector(300.f + Index * 500.f, 0.f, 0.f)));
		}
		Test.Add(TEXT("Sigil"), UAccessoryEffect_ChainLightning::StaticClass(), [](FAccessoryData& Data) { Data.Magnitude = 0.4f; Data.Radius = 600.f; Data.Count = 3; Data.InternalCooldown = 0.2f; });
		Test.Hit(Row[0], EHitSource::WeaponRanged);
		TestEqual(TEXT("not for shots"), AccessoryHealthOf(Row[1]), 1000.f);
		Test.Hit(Row[0], EHitSource::WeaponMelee);
		TestEqual(TEXT("the enemy hit gets no lightning"), AccessoryHealthOf(Row[0]), 800.f, 0.01f);
		for (int32 Index = 1; Index < 4; ++Index)
		{
			TestEqual(TEXT("jumps from one to the next"), AccessoryHealthOf(Row[Index]), 960.f, 0.01f);
		}
		TestEqual(TEXT("three jumps, not four"), AccessoryHealthOf(Row[4]), 1000.f);
	}
	{
		// Together: lightning kills, explosions don't start more lightning, and the kill still counts.
		FAccessoryTestWorld Test;
		AActor* Enemy = Test.Spawn(FVector(300.f, 0.f, 0.f));
		AActor* Weak = Test.Spawn(FVector(500.f, 0.f, 0.f));
		AccessorySetHealth(Weak, 10.f);
		Test.Health()->RestoreCurrentHealth(500.f);
		Test.Add(TEXT("Oculus"), UAccessoryEffect_WeaponExplosion::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.4f; Row.Radius = 300.f; });
		Test.Add(TEXT("Sigil"), UAccessoryEffect_ChainLightning::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.4f; Row.Radius = 600.f; Row.Count = 3; });
		Test.Add(TEXT("Locket"), UAccessoryEffect_KillHeal::StaticClass(), [](FAccessoryData& Row) { Row.Magnitude = 0.02f; });
		Test.Hit(Enemy, EHitSource::WeaponMelee);
		TestTrue(TEXT("killed by an accessory"), UHealthComponent::FindHealthComponent(Weak)->IsDead());
		TestEqual(TEXT("one kill, one heal"), Test.Health()->GetCurrentHealth(), 520.f, 0.01f);
		TestEqual(TEXT("100 + 40, no chain back"), AccessoryHealthOf(Enemy), 860.f, 0.01f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAccessoryTableTest, "Pathfinder.Accessories.Table", AccessoryTestFlags)
bool FAccessoryTableTest::RunTest(const FString& Parameters)
{
	const UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Systems/Structures_And_Data_Tables_Instances/DataTables/Accessory/DT_AccessoriesCPP.DT_AccessoriesCPP"));
	if (!TestNotNull(TEXT("table"), Table))
	{
		return false;
	}
	TSet<const UClass*> Used;
	Table->ForeachRow<FAccessoryData>(TEXT("AccessoryTest"), [&](const FName& Id, const FAccessoryData& Row)
	{
		const FString Name = Id.ToString();
		TestFalse(Name + TEXT(": has a name"), Row.DisplayName.IsEmpty());
		TestFalse(Name + TEXT(": has a description"), Row.Description.IsEmpty());
		const UClass* Effect = Row.Effect.LoadSynchronous();
		TestTrue(Name + TEXT(": its effect exists"), Row.Effect.IsNull() || Effect);
		TestTrue(Name + TEXT(": its FX and sound exist"), (Row.TriggerFX.IsNull() || Row.TriggerFX.LoadSynchronous()) && (Row.TriggerSound.IsNull() || Row.TriggerSound.LoadSynchronous()));
		const bool bDoesSomething = Effect || Row.StatModifiers.Num() > 0 || Row.SkillModifiers.Num() > 0 || !Row.GrantedTags.IsEmpty();
		TestTrue(Name + TEXT(": in chests or the shop only if it does something"), bDoesSomething || (!Row.bInChestPool && !Row.bInShopPool));
		for (const FStatModifier& Mod : Row.StatModifiers)
		{
			const bool bPercentStat = UStatsManagerComponent::IsPercentStat(Mod.StatType);
			TestTrue(Name + TEXT(": crit and cooldown bonuses must be Flat"), !bPercentStat || Mod.Mode == EModifierMode::Flat);
		}
		if (!Effect)
		{
			return;
		}
		Used.Add(Effect);
		TestTrue(Name + TEXT(": Magnitude is set"), Row.Magnitude > 0.f);

		// The numbers each effect can't work without.
		auto Needs = [&](std::initializer_list<const UClass*> Effects, bool bSet, const TCHAR* What)
		{
			for (const UClass* Class : Effects)
			{
				TestTrue(Name + TEXT(": ") + What, !Effect->IsChildOf(Class) || bSet);
			}
		};
		Needs({ UAccessoryEffect_Weave::StaticClass(), UAccessoryEffect_AfterSkill::StaticClass(), UAccessoryEffect_KillFrenzy::StaticClass(), UAccessoryEffect_DashSpeed::StaticClass(),
			UAccessoryEffect_DashDodge::StaticClass(), UAccessoryEffect_CritFrenzy::StaticClass() }, Row.Duration > 0.f, TEXT("Duration is set"));
		Needs({ UAccessoryEffect_CloseRange::StaticClass(), UAccessoryEffect_DashShockwave::StaticClass(), UAccessoryEffect_WeaponExplosion::StaticClass(),
			UAccessoryEffect_ChainLightning::StaticClass() }, Row.Radius > 0.f, TEXT("Radius is set"));
		Needs({ UAccessoryEffect_AfterSkill::StaticClass(), UAccessoryEffect_KillFrenzy::StaticClass(), UAccessoryEffect_DashShockwave::StaticClass(), UAccessoryEffect_CritFrenzy::StaticClass(),
			UAccessoryEffect_ChainLightning::StaticClass() }, Row.Count > 0, TEXT("Count is set"));
		Needs({ UAccessoryEffect_HealthyTarget::StaticClass(), UAccessoryEffect_WoundedTarget::StaticClass(), UAccessoryEffect_KillFrenzy::StaticClass(),
			UAccessoryEffect_HurtBarrier::StaticClass() }, Row.Threshold > 0.f, TEXT("Threshold is set"));
		Needs({ UAccessoryEffect_DashDodge::StaticClass(), UAccessoryEffect_KillCooldown::StaticClass(), UAccessoryEffect_HurtBarrier::StaticClass(),
			UAccessoryEffect_WeaponExplosion::StaticClass(), UAccessoryEffect_ChainLightning::StaticClass() }, Row.InternalCooldown > 0.f, TEXT("Internal Cooldown is set"));
	});
	for (const UClass* Class : std::initializer_list<const UClass*>{ UAccessoryEffect_HealthyTarget::StaticClass(), UAccessoryEffect_WoundedTarget::StaticClass(), UAccessoryEffect_CloseRange::StaticClass(),
		UAccessoryEffect_Weave::StaticClass(), UAccessoryEffect_AfterSkill::StaticClass(), UAccessoryEffect_DamageMultiplier::StaticClass(), UAccessoryEffect_KillHeal::StaticClass(),
		UAccessoryEffect_KillFrenzy::StaticClass(), UAccessoryEffect_KillCooldown::StaticClass(), UAccessoryEffect_DashSpeed::StaticClass(), UAccessoryEffect_DashDodge::StaticClass(),
		UAccessoryEffect_DashShockwave::StaticClass(), UAccessoryEffect_CritFrenzy::StaticClass(), UAccessoryEffect_HurtBarrier::StaticClass(),
		UAccessoryEffect_WeaponExplosion::StaticClass(), UAccessoryEffect_ChainLightning::StaticClass() })
	{
		TestTrue(Class->GetName() + TEXT(" is used by a row"), Used.Contains(Class));
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
