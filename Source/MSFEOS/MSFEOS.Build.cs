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
				"Core"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreOnline",
				"CoreUObject",
				"EOSSDK",
				"EOSVoiceChat",
				"Engine",
				"MSFCore",
				"MSFManager",
				"OnlineSubsystem",
				"OnlineSubsystemEOS",
				"OnlineSubsystemUtils",
				"VoiceChat",
				"AndroidPermission"
			}
		);
	}
}