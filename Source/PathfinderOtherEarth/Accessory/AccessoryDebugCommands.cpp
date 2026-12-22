// AccessoryDebugCommands.cpp
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryDebugCommands.cpp
//
// Debug-only console commands for testing accessories without looting chests.
// Not compiled into Shipping builds.
//
//   Accessory.Give <Name> [Count]   Gives the player copies of one accessory (default 1).
//                                   <Name> = the row ID, the display name, or any part of either.
//                                   Upper/lower case, spaces and underscores don't matter.
//                                   e.g. Accessory.Give swifties / Accessory.Give iron 3 / Accessory.Give Final Verse
//   Accessory.List [Filter]         Prints every accessory (or only the matching ones) to the Output Log.
//   Accessory.Held                  Prints what the player holds right now, on screen and in the Output Log.
//
// Uses the normal Add Accessory function, so stats, effects, skill modifiers, the HUD and Max Stacks behave exactly
// like a real pickup. Class, subclass and Required Tags only print a warning, so anything can be tested on any class.

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Accessory/AccessoryManagerComponent.h"
#include "Accessory/AccessoryTypes.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogAccessoryDebug, Log, All);

namespace PathfinderAccessoryDebug
{
	/** Prints to the Output Log and to the top left of the screen. */
	static void Report(const FString& Message, bool bSuccess)
	{
		if (bSuccess)
		{
			UE_LOG(LogAccessoryDebug, Log, TEXT("%s"), *Message);
		}
		else
		{
			UE_LOG(LogAccessoryDebug, Warning, TEXT("%s"), *Message);
		}

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 5.f, bSuccess ? FColor::Green : FColor::Orange, Message);
		}
	}

	static UAccessoryManagerComponent* FindPlayerAccessories(const UWorld* World)
	{
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		UAccessoryManagerComponent* Accessories = Pawn ? Pawn->FindComponentByClass<UAccessoryManagerComponent>() : nullptr;
		if (!Accessories)
		{
			Report(TEXT("Accessory: no player with an Accessory Manager found. Press Play first."), false);
		}
		return Accessories;
	}

	/** Lower case, letters and digits only, so "Final Verse" matches "Acc_Earrings_FinalVerse". */
	static FString Normalize(const FString& Text)
	{
		FString Result;
		for (const TCHAR Char : Text)
		{
			if (FChar::IsAlnum(Char))
			{
				Result.AppendChar(FChar::ToLower(Char));
			}
		}
		return Result;
	}

	/** Rows whose ID or display name contains the search text. An exact match returns only that row. Empty text = every row. */
	static TArray<FName> FindMatches(const UAccessoryManagerComponent& Accessories, const FString& Search)
	{
		const FString Wanted = Normalize(Search);
		TArray<FName> Matches;

		for (const FName ID : Accessories.GetAllAccessoryIDs())
		{
			FAccessoryData Data;
			if (!Accessories.GetAccessoryData(ID, Data))
			{
				continue;
			}

			const FString IDText = Normalize(ID.ToString());
			const FString NameText = Normalize(Data.DisplayName.ToString());

			if (!Wanted.IsEmpty() && (IDText == Wanted || NameText == Wanted))
			{
				return { ID };
			}
			if (Wanted.IsEmpty() || IDText.Contains(Wanted) || NameText.Contains(Wanted))
			{
				Matches.Add(ID);
			}
		}
		return Matches;
	}

	/** One readable line: display name, ID, rarity, copies held. */
	static FString Describe(const UAccessoryManagerComponent& Accessories, FName ID)
	{
		FAccessoryData Data;
		Accessories.GetAccessoryData(ID, Data);

		const FString MaxText = Data.MaxStacks > 0 ? FString::FromInt(Data.MaxStacks) : FString(TEXT("no limit"));
		return FString::Printf(TEXT("%s  [%s]  %s  held %d (max %s)"),
			*Data.DisplayName.ToString(),
			*ID.ToString(),
			*UEnum::GetDisplayValueAsText(Data.Rarity).ToString(),
			Accessories.GetStackCount(ID),
			*MaxText);
	}

	static void Give(const TArray<FString>& Args, UWorld* World)
	{
		UAccessoryManagerComponent* Accessories = FindPlayerAccessories(World);
		if (!Accessories)
		{
			return;
		}

		// A number at the end is the count; everything before it is the name.
		TArray<FString> NameParts = Args;
		int32 Count = 1;
		if (NameParts.Num() > 1 && NameParts.Last().IsNumeric())
		{
			Count = FMath::Clamp(FCString::Atoi(*NameParts.Last()), 1, 99);
			NameParts.Pop();
		}

		const FString Search = FString::Join(NameParts, TEXT(" "));
		if (Normalize(Search).IsEmpty())
		{
			Report(TEXT("Usage: Accessory.Give <Name or ID> [Count]. Use Accessory.List to see them all."), false);
			return;
		}

		const TArray<FName> Matches = FindMatches(*Accessories, Search);
		if (Matches.IsEmpty())
		{
			Report(FString::Printf(TEXT("Accessory.Give: nothing matches '%s'. Use Accessory.List to see them all."), *Search), false);
			return;
		}
		if (Matches.Num() > 1)
		{
			Report(FString::Printf(TEXT("Accessory.Give: '%s' matches %d accessories. Be more specific:"), *Search, Matches.Num()), false);
			for (const FName ID : Matches)
			{
				Report(FString::Printf(TEXT("    %s"), *Describe(*Accessories, ID)), false);
			}
			return;
		}

		const FName ID = Matches[0];
		FAccessoryData Data;
		Accessories->GetAccessoryData(ID, Data);

		// Checked before adding, because the accessory itself can grant tags or reach Max Stacks.
		const bool bAtMax = Data.MaxStacks > 0 && Accessories->GetStackCount(ID) >= Data.MaxStacks;
		const bool bNormallyLocked = !bAtMax && !Accessories->MeetsRequirements(ID);

		int32 Given = 0;
		while (Given < Count && Accessories->AddAccessory(ID))
		{
			++Given;
		}

		if (Given == 0)
		{
			Report(FString::Printf(TEXT("Not given, already at Max Stacks: %s"), *Describe(*Accessories, ID)), false);
			return;
		}

		Report(FString::Printf(TEXT("Gave %d x %s"), Given, *Describe(*Accessories, ID)), true);

		if (bNormallyLocked)
		{
			Report(FString::Printf(TEXT("    Note: the game wouldn't offer this yet (class, subclass or Required Tags: %s)."),
				Data.RequiredTags.IsEmpty() ? TEXT("none") : *Data.RequiredTags.ToStringSimple()), false);
		}
	}

	static void List(const TArray<FString>& Args, UWorld* World)
	{
		const UAccessoryManagerComponent* Accessories = FindPlayerAccessories(World);
		if (!Accessories)
		{
			return;
		}

		const TArray<FName> Matches = FindMatches(*Accessories, FString::Join(Args, TEXT(" ")));
		for (const FName ID : Matches)
		{
			UE_LOG(LogAccessoryDebug, Log, TEXT("%s"), *Describe(*Accessories, ID));
		}
		Report(FString::Printf(TEXT("Accessory.List: %d accessories printed to the Output Log."), Matches.Num()), true);
	}

	static void Held(UWorld* World)
	{
		const UAccessoryManagerComponent* Accessories = FindPlayerAccessories(World);
		if (!Accessories)
		{
			return;
		}

		if (Accessories->GetAccessoryCounts().IsEmpty())
		{
			Report(TEXT("Accessory.Held: none."), true);
			return;
		}
		for (const TPair<FName, int32>& Pair : Accessories->GetAccessoryCounts())
		{
			Report(Describe(*Accessories, Pair.Key), true);
		}
	}
}

static FAutoConsoleCommandWithWorldAndArgs GPathfinderAccessoryGiveCommand(
	TEXT("Accessory.Give"),
	TEXT("Debug: Accessory.Give <Name or ID> [Count] gives the player an accessory. Part of the name is enough."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PathfinderAccessoryDebug::Give),
	ECVF_Cheat);

static FAutoConsoleCommandWithWorldAndArgs GPathfinderAccessoryListCommand(
	TEXT("Accessory.List"),
	TEXT("Debug: Accessory.List [Filter] prints every accessory (or the matching ones) to the Output Log."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PathfinderAccessoryDebug::List),
	ECVF_Cheat);

static FAutoConsoleCommandWithWorld GPathfinderAccessoryHeldCommand(
	TEXT("Accessory.Held"),
	TEXT("Debug: prints the accessories the player holds right now."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&PathfinderAccessoryDebug::Held),
	ECVF_Cheat);

#endif // !UE_BUILD_SHIPPING
