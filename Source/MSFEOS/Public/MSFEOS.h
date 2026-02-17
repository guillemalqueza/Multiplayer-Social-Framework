// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

class FMSFEOSModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static FMSFEOSModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FMSFEOSModule>("MSFEOS");
	}

	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("MSFEOS");
	}
};
