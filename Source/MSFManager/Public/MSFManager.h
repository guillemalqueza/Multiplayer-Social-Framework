// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFManager.h
 * @brief Module interface for the MSF Manager plugin.
 */

#pragma once

#include "Modules/ModuleManager.h"

/**
 * @class FMSFManagerModule
 * @brief The primary module class for the Multiplayer Social Framework Manager.
 */
class FMSFManagerModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/**
	 * @brief Gets a reference to the MSF Manager module instance.
	 * @return A reference to the FMSFManagerModule instance.
	 */
	static FMSFManagerModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FMSFManagerModule>("MSFManager");
	}

	/**
	 * @brief Checks if the MSF Manager module is currently loaded.
	 * @return True if the module is loaded.
	 */
	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("MSFManager");
	}
};
