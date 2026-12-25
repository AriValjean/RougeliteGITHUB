// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class PathfinderOtherEarth : ModuleRules
{
	public PathfinderOtherEarth(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// CommonUI + CommonInput = menu framework (activatable widget stacks, Back/Escape routing, gamepad).
		// GameplayTags is public because UI layer tags appear in public headers.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "Niagara", "DeveloperSettings", "UMG","AIModule", "GameplayTasks","NavigationSystem"
			,"StateTreeModule", "GameplayStateTreeModule"
			,"CommonUI", "CommonInput", "GameplayTags"
			,"ModelViewViewModel", "FieldNotification"
		});
		PublicIncludePaths.Add(ModuleDirectory);

		// AIModule = EQS + AI controllers, NavigationSystem = navmesh queries (spawn points snap onto the navmesh).
		PrivateDependencyModuleNames.AddRange(new string[] { "GameplayAbilities", "GameplayTasks", "AIModule", "NavigationSystem" });

		// Slate is needed by CommonUI widgets.
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Boss intros, phase changes and final blows are Level Sequences.
		PrivateDependencyModuleNames.AddRange(new string[] { "LevelSequence", "MovieScene", "MovieSceneTracks" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}