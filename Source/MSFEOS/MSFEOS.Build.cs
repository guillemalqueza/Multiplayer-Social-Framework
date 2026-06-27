// Copyright Guillem Alqueza Mayench. All Rights Reserved.

using UnrealBuildTool;

public class MSFEOS : ModuleRules
{
	public MSFEOS(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"MSFCore",
				"OnlineSubsystem",
				"OnlineSubsystemEOS",
				"OnlineSubsystemUtils",
				"VoiceChat"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"AndroidPermission"
			}
		);
	}
}