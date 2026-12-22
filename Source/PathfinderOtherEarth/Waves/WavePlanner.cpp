// WavePlanner.cpp

#include "Waves/WavePlanner.h"

namespace
{
	/** Random waves tried per plan. Each one is a handful of table lookups, so this is cheap. */
	constexpr int32 NumCandidates = 64;

	/** Waves whose unspent credits are this close to the best one count as equally good, which keeps waves varied. */
	constexpr float GoodEnough = 3.f;

	/** Chance to try a squad before a single enemy. */
	constexpr float SquadChance = 0.65f;

	struct FCandidate
	{
		FWavePlan Plan;
		TMap<EEnemyRole, int32> Roles;
		int32 Credits = 0;
	};

	class FBuilder
	{
	public:
		FBuilder(const TArray<FWavePlanCard>& InCards, const TArray<FWavePlanSquad>& InSquads, const FWavePlanRules& InRules, FRandomStream& InStream)
			: Cards(InCards), Squads(InSquads), Rules(InRules), Stream(InStream)
		{
			for (const FWavePlanCard& Card : Cards)
			{
				ById.Add(Card.Id, &Card);
			}
		}

		int32 RoleRoom(const FCandidate& C, EEnemyRole Role) const
		{
			const int32* Max = Rules.MaxPerRole.Find(Role);
			return Max ? *Max - C.Roles.FindRef(Role) : MAX_int32;
		}

		/** Cheapest enemy that could still fill an empty spot without breaking a role limit. */
		int32 CheapestFiller(const FCandidate& C) const
		{
			int32 Cheapest = MAX_int32;
			for (const FWavePlanCard& Card : Cards)
			{
				// Limited roles run out, so they can't be counted on to fill the rest of the wave.
				if (Card.bSingle && Card.Weight > 0.f && !Rules.MaxPerRole.Contains(Card.Role))
				{
					Cheapest = FMath::Min(Cheapest, Card.Cost);
				}
			}
			return Cheapest == MAX_int32 ? 0 : Cheapest;
		}

		/** Affordable, under the enemy limit, and leaves enough credits to still reach the minimum number of enemies. */
		bool Fits(const FCandidate& C, int32 Cost, int32 Count) const
		{
			const int32 NewCount = C.Plan.Enemies.Num() + Count;
			if (Cost > C.Credits || NewCount > Rules.MaxEnemies)
			{
				return false;
			}
			return C.Credits - Cost >= FMath::Max(0, MinEnemies - NewCount) * CheapestFiller(C);
		}

		void Add(FCandidate& C, const FWavePlanCard& Card, int32 Group, bool bChampion) const
		{
			const int32 Cost = bChampion ? WavePlanner::GetChampionCost(Card.Cost, Rules.ChampionCostMultiplier) : Card.Cost;
			C.Plan.Enemies.Add({ Card.Id, Group, bChampion, Cost });
			C.Plan.Cost += Cost;
			C.Credits -= Cost;
			++C.Roles.FindOrAdd(Card.Role);
		}

		template <typename T>
		const T* Pick(const TArray<const T*>& Items) const
		{
			float Total = 0.f;
			for (const T* Item : Items)
			{
				Total += Item->Weight;
			}
			if (Items.Num() == 0 || Total <= 0.f)
			{
				return nullptr;
			}
			float Roll = Stream.FRandRange(0.f, Total);
			for (const T* Item : Items)
			{
				Roll -= Item->Weight;
				if (Roll <= 0.f)
				{
					return Item;
				}
			}
			return Items.Last();
		}

		bool AddCard(FCandidate& C, bool bChampion, const EEnemyRole* OnlyRole = nullptr) const
		{
			TArray<const FWavePlanCard*> Options;
			for (const FWavePlanCard& Card : Cards)
			{
				const int32 Cost = bChampion ? WavePlanner::GetChampionCost(Card.Cost, Rules.ChampionCostMultiplier) : Card.Cost;
				if (Card.bSingle && Card.Weight > 0.f && (!OnlyRole || Card.Role == *OnlyRole) && (!bChampion || Card.bCanBeChampion)
					&& RoleRoom(C, Card.Role) >= 1 && Fits(C, Cost, 1))
				{
					Options.Add(&Card);
				}
			}
			const FWavePlanCard* Card = Pick(Options);
			if (!Card)
			{
				return false;
			}
			Add(C, *Card, C.Plan.GroupCount++, bChampion);
			return true;
		}

		bool AddSquad(FCandidate& C) const
		{
			TArray<const FWavePlanSquad*> Options;
			for (const FWavePlanSquad& Squad : Squads)
			{
				int32 Cost = 0;
				int32 Count = 0;
				TMap<EEnemyRole, int32> Needed;
				bool bValid = Squad.Weight > 0.f && Squad.Members.Num() > 0;
				for (const TPair<FName, int32>& Member : Squad.Members)
				{
					const FWavePlanCard* const* Card = ById.Find(Member.Key);
					if (!Card)
					{
						bValid = false;
						break;
					}
					Cost += (*Card)->Cost * Member.Value;
					Count += Member.Value;
					Needed.FindOrAdd((*Card)->Role) += Member.Value;
				}
				for (const TPair<EEnemyRole, int32>& Need : Needed)
				{
					bValid &= RoleRoom(C, Need.Key) >= Need.Value;
				}
				if (bValid && Fits(C, Cost, Count))
				{
					Options.Add(&Squad);
				}
			}
			const FWavePlanSquad* Squad = Pick(Options);
			if (!Squad)
			{
				return false;
			}
			const int32 Group = C.Plan.GroupCount++;
			for (const TPair<FName, int32>& Member : Squad->Members)
			{
				for (int32 i = 0; i < Member.Value; ++i)
				{
					Add(C, *ById.FindChecked(Member.Key), Group, false);
				}
			}
			return true;
		}

		void AddRequired(FCandidate& C) const
		{
			for (const EEnemyRole Role : Rules.RequiredRoles)
			{
				if (C.Roles.FindRef(Role) == 0)
				{
					AddCard(C, false, &Role);
				}
			}
		}

		FCandidate Build(int32 Budget, bool bRequiredFirst)
		{
			FCandidate C;
			C.Credits = Budget;
			const int32 Filler = CheapestFiller(C);
			MinEnemies = Filler > 0 ? FMath::Min(Rules.MinEnemies, Budget / Filler) : 1;

			if (Rules.bWantChampion)
			{
				AddCard(C, true);
			}
			if (bRequiredFirst)
			{
				AddRequired(C);
			}
			else
			{
				AddSquad(C); // a squad may bring the required roles along
				AddRequired(C);
			}
			while (C.Plan.Enemies.Num() < Rules.MaxEnemies)
			{
				const bool bSquadFirst = Stream.FRand() < SquadChance;
				if (!(bSquadFirst ? (AddSquad(C) || AddCard(C, false)) : (AddCard(C, false) || AddSquad(C))))
				{
					break;
				}
			}
			return C;
		}

		/** Lower is better: unspent credits, plus heavy penalties for breaking a rule. */
		float Score(const FCandidate& C) const
		{
			float Result = C.Credits;
			Result += 100.f * FMath::Max(0, Rules.MinEnemies - C.Plan.Enemies.Num());
			for (const EEnemyRole Role : Rules.RequiredRoles)
			{
				Result += C.Roles.FindRef(Role) == 0 ? 1000.f : 0.f;
			}
			if (Rules.bWantChampion && !C.Plan.Enemies.ContainsByPredicate([](const FWavePlanEnemy& E) { return E.bChampion; }))
			{
				Result += 500.f;
			}
			return Result;
		}

	private:
		const TArray<FWavePlanCard>& Cards;
		const TArray<FWavePlanSquad>& Squads;
		const FWavePlanRules& Rules;
		FRandomStream& Stream;
		TMap<FName, const FWavePlanCard*> ById;
		int32 MinEnemies = 0;
	};
}

int32 WavePlanner::GetChampionCost(int32 NormalCost, float Multiplier)
{
	return FMath::Max(1, FMath::RoundToInt(NormalCost * Multiplier));
}

FWavePlan WavePlanner::PlanWave(const TArray<FWavePlanCard>& Cards, const TArray<FWavePlanSquad>& Squads,
	int32 Budget, const FWavePlanRules& Rules, FRandomStream& Stream)
{
	FBuilder Builder(Cards, Squads, Rules, Stream);

	TArray<FCandidate> Candidates;
	TArray<float> Scores;
	float Best = TNumericLimits<float>::Max();
	for (int32 i = 0; i < NumCandidates; ++i)
	{
		FCandidate& C = Candidates.Add_GetRef(Builder.Build(Budget, i % 2 == 0));
		Best = FMath::Min(Best, Scores.Add_GetRef(Builder.Score(C)));
	}

	TArray<int32> Good;
	for (int32 i = 0; i < Candidates.Num(); ++i)
	{
		if (Scores[i] <= Best + GoodEnough)
		{
			Good.Add(i);
		}
	}
	return Candidates[Good[Stream.RandHelper(Good.Num())]].Plan;
}
