// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class VehicleProject : ModuleRules
{
	public VehicleProject(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
    "Core",
    "CoreUObject",
    "Engine",
    "InputCore",
    "EnhancedInput",
    "ChaosVehicles",
    "ChaosSolverEngine",
    "PhysicsCore",
    "ProceduralMeshComponent",
    "RenderCore",
    "RHI",
    "UMG",                // 必须
    "Slate",              // 必须
    "SlateCore",          // 必须
    "Landscape"           // 必须（因为使用了 Landscape.h）
});

        PrivateDependencyModuleNames.AddRange(new string[] {  });

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
