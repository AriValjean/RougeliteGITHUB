#include "UI/PathfinderPrimaryLayout.h"

#include "CommonActivatableWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "UI/PathfinderUITypes.h"

void UPathfinderPrimaryLayout::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Register the bound stacks under their layer tags.
	Layers.Add(PathfinderUITags::Layer_Game,     GameLayer);
	Layers.Add(PathfinderUITags::Layer_GameMenu, GameMenuLayer);
	Layers.Add(PathfinderUITags::Layer_Menu,     MenuLayer);
	Layers.Add(PathfinderUITags::Layer_Modal,    ModalLayer);
}

UCommonActivatableWidget* UPathfinderPrimaryLayout::PushWidgetToLayer(FGameplayTag LayerTag,
	TSubclassOf<UCommonActivatableWidget> WidgetClass)
{
	if (!WidgetClass)
	{
		return nullptr;
	}

	UCommonActivatableWidgetContainerBase* Layer = GetLayer(LayerTag);
	if (!Layer)
	{
		UE_LOG(LogTemp, Warning, TEXT("PrimaryLayout: no layer registered for tag %s"), *LayerTag.ToString());
		return nullptr;
	}

	return Layer->AddWidget<UCommonActivatableWidget>(WidgetClass);
}

UCommonActivatableWidgetContainerBase* UPathfinderPrimaryLayout::GetLayer(FGameplayTag LayerTag) const
{
	const TObjectPtr<UCommonActivatableWidgetContainerBase>* Found = Layers.Find(LayerTag);
	return Found ? Found->Get() : nullptr;
}

bool UPathfinderPrimaryLayout::IsAnyMenuOpen() const
{
	const UCommonActivatableWidgetContainerBase* MenuLayers[] = { GameMenuLayer, MenuLayer, ModalLayer };
	for (const UCommonActivatableWidgetContainerBase* Layer : MenuLayers)
	{
		if (Layer && Layer->GetActiveWidget() != nullptr)
		{
			return true;
		}
	}
	return false;
}
