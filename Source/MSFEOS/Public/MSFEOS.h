// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFEOS.h
 * @brief Main module interface for the MSF EOS plugin.
 */

#pragma once

#include "Modules/ModuleManager.h"

/**
 * @class FMSFEOSModule
 * @brief Module class for the Epic Online Services (EOS) integration.
 */
class FMSFEOSModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/**
	 * @brief Gets a reference to the MSF EOS module instance.
	 * @return A reference to the FMSFEOSModule instance.
	 */
	static FMSFEOSModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FMSFEOSModule>("MSFEOS");
	}

	/**
	 * @brief Checks if the MSF EOS module is currently loaded and available.
	 * @return True if the module is loaded, false otherwise.
	 */
	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("MSFEOS");
	}
};
