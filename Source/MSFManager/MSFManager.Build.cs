// Copyright Guillem Alqueza Mayench. All Rights Reserved.

using System.IO;
using UnrealBuildTool;

public class MSFManager : ModuleRules
{
	public MSFManager(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"MSFCore"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"DeveloperSettings",
				"MSFEOS",
				"MSFDiscord"
			}
		);
	}
}