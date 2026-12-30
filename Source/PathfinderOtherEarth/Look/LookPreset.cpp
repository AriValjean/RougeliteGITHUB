// LookPreset.cpp

#include "Look/LookPreset.h"

#include "Look/LookDirector.h"
#include "UObject/UObjectIterator.h"

#if WITH_EDITOR
void ULookPreset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	for (TObjectIterator<ALookDirector> It; It; ++It)
	{
		if (IsValid(*It) && !It->IsTemplate() && It->GetWorld() && It->GetShownLook() == this)
		{
			It->ShowLook(this);
		}
	}
}
#endif
