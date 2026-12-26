// PathfinderRunSubsystem.cpp

#include "PathfinderRunSubsystem.h"

#include "Accessory/AccessoryManagerComponent.h"
#include "Combat/HealthComponent.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogRunState, Log, All);

void UPathfinderRunSubsystem::SavePlayer(const APawn* Player)
{
    const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Player);
    if (!Health || Health->IsDead())
    {
       return;
    }

    PlayerState = FPlayerRunState();
    PlayerState.bHasData = true;
    PlayerState.CurrentHealth = Health->GetCurrentHealth();
    if (const UAccessoryManagerComponent* Accessories = Player->FindComponentByClass<UAccessoryManagerComponent>())
    {
       PlayerState.AccessoryCounts = Accessories->GetAccessoryCounts();
    }

    UE_LOG(LogRunState, Log, TEXT("Saved the player: %.0f health, %d different accessories."), PlayerState.CurrentHealth, PlayerState.AccessoryCounts.Num());
}

void UPathfinderRunSubsystem::RestorePlayer(APawn* Player)
{
    UHealthComponent* Health = UHealthComponent::FindHealthComponent(Player);
    if (!PlayerState.bHasData || !Health)
    {
       return;
    }

    if (UAccessoryManagerComponent* Accessories = Player->FindComponentByClass<UAccessoryManagerComponent>())
    {
       for (const TPair<FName, int32>& Held : PlayerState.AccessoryCounts)
       {
          // Only the missing copies, so calling this twice can't double them.
          for (int32 Count = Accessories->GetStackCount(Held.Key); Count < Held.Value; ++Count)
          {
             Accessories->RestoreAccessory(Held.Key);
          }
       }
    }
    Health->RestoreCurrentHealth(PlayerState.CurrentHealth);

    UE_LOG(LogRunState, Log, TEXT("Restored the player: %.0f / %.0f health, %d different accessories."), PlayerState.CurrentHealth, Health->GetMaxHealth(), PlayerState.AccessoryCounts.Num());
}

void UPathfinderRunSubsystem::ResetRun()
{
    PlayerState = FPlayerRunState();
    ResetSubclass();
}
