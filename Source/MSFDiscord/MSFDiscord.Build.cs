// Copyright Guillem Alqueza Mayench. All Rights Reserved.

using UnrealBuildTool;

public class MSFDiscord : ModuleRules
{
	public MSFDiscord(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"MSFCore",
				"DiscordPartnerSDK"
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