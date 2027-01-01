#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_FanStance.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_FanStance : public USkillBase
{
	GENERATED_BODY()

public:
	virtual void ActivateSkill_Implementation() override;
	bool IsClosed() const { return bClosed; }

protected:
	virtual void NativeOnRemoved() override;

private:
	void RefreshFan(bool bDraw);
	bool bClosed = false;
};
