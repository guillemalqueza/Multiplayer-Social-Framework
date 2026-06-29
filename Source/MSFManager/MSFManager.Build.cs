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
				"CoreUObject",
				"Engine",
				"MSFCore"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"DeveloperSettings"
			}
		);
	}
}