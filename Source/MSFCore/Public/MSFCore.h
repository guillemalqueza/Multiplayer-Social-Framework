// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFCore.h
 * @brief Main module interface for the MSF Core plugin.
 */

#pragma once

#include "Modules/ModuleManager.h"

/**
 * @class FMSFCoreModule
 * @brief The primary module class for the Multiplayer Social Framework Core.
 *
 * This class handles the startup and shutdown phases of the MSF Core module within the Unreal Engine environment.
 */
class FMSFCoreModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/**
	 * @brief Gets a reference to the MSF Core module instance.
	 * @return A reference to the FMSFCoreModule instance.
	 */
	static FMSFCoreModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FMSFCoreModule>("MSFCore");
	}

	/**
	 * @brief Checks if the MSF Core module is currently loaded and available.
	 * @return True if the module is loaded, false otherwise.
	 */
	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("MSFCore");
	}
};
