// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFDiscord.h
 * @brief Main module interface for the MSF Discord plugin.
 */

#pragma once

#include "Modules/ModuleManager.h"

/**
 * @class FMSFDiscordModule
 * @brief Module class for the Discord Social SDK integration.
 */
class FMSFDiscordModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/**
	 * @brief Gets a reference to the MSF Discord module instance.
	 * @return A reference to the FMSFDiscordModule instance.
	 */
	static FMSFDiscordModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FMSFDiscordModule>("MSFDiscord");
	}

	/**
	 * @brief Checks if the MSF Discord module is currently loaded and available.
	 * @return True if the module is loaded, false otherwise.
	 */
	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("MSFDiscord");
	}
};
