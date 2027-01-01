#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Combat/HitReactionComponent.h"
#include "Combat/StatusEffectComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyOverlayTest, "PathfinderEnemy.OverlayPose",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemyOverlayTest::RunTest(const FString&)
{
	// Two transient enemy meshes only. No game mode, possession, AI or world tick.
	UWorld* W = UWorld::CreateWorld(EWorldType::EditorPreview, false);
	GEngine->CreateNewWorldContext(EWorldType::EditorPreview).SetCurrentWorld(W);
	auto* Class = LoadClass<AEnemyCharacterBase>(nullptr, TEXT("/Game/Characters/Enemies/Forest/BP_Enemy_Melee.BP_Enemy_Melee_C"));
	auto* Attack = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/Animations/Enemies/Melee_Montages/Rogue/Primary_Attack_C_Montage.Primary_Attack_C_Montage"));
	if (TestNotNull(TEXT("Forest melee"), Class) && TestNotNull(TEXT("Attack"), Attack))
	{
		for (int32 Case=0; Case<3; ++Case)
		{
			USkeletalMeshComponent* Mesh[2] = {};
			UAnimInstance* Anim[2] = {};
			UAnimMontage* Clip = nullptr;
			for (int32 I=0; I<2; ++I)
			{
				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				auto* E = W->SpawnActor<AEnemyCharacterBase>(Class, FVector::ZeroVector, FRotator::ZeroRotator, Params);
				if (!TestNotNull(TEXT("Enemy"), E)) break;
				auto* R = E->FindComponentByClass<UHitReactionComponent>();
				auto* S = E->FindComponentByClass<UStatusEffectComponent>();
				if (!R || !S) { AddError(TEXT("Missing components")); break; }
				Clip = Case==2 ? S->StaggerMontage.Get() : (Case ? R->FlinchBack.Get() : R->FlinchFront.Get());
				Mesh[I]=E->GetMesh();
				Mesh[I]->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
				Mesh[I]->InitAnim(true);
				Anim[I]=Mesh[I]->GetAnimInstance();
				if (Anim[I] && Case<2) TestTrue(TEXT("Attack starts"), Anim[I]->Montage_Play(Attack)>0);
			}
			if (!Anim[0] || !Anim[1] || !Clip) { AddError(TEXT("Missing animation or clip")); break; }
			TestTrue(TEXT("Reaction starts"), Anim[1]->Montage_Play(Clip,1.f,EMontagePlayReturnType::MontageLength,0.f,false)>0);
			float Peak=0, Weight=0;
			for (int32 Frame=0; Frame<12; ++Frame)
			{
				for (auto* M : Mesh) { M->TickAnimation(1.f/60.f,false); M->RefreshBoneTransforms(); }
				if (Case<2) TestTrue(TEXT("Attack continues"), Anim[1]->Montage_IsPlaying(Attack));
				Weight=FMath::Max(Weight,Anim[1]->GetSlotMontageGlobalWeight(Case<2 ? TEXT("UpperBody") : TEXT("DefaultSlot")));
				Peak=FMath::Max(Peak,float(FVector::Dist(Mesh[0]->GetSocketLocation(TEXT("head")),Mesh[1]->GetSocketLocation(TEXT("head")))));
			}
			AddInfo(FString::Printf(TEXT("POSE %s additive=%d peak head delta %.2f cm slot %.3f"),*Clip->GetName(),Clip->IsValidAdditive(),Peak,Weight));
			TestTrue(TEXT("Reaction affects final pose"), Peak>0.5f && Weight>0.f);
		}
	}
	GEngine->DestroyWorldContext(W);
	W->DestroyWorld(false);
	return true;
}
#endif
