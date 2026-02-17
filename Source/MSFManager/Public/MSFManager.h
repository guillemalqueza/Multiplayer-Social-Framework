// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

class FMSFManagerModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static FMSFManagerModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FMSFManagerModule>("MSFManager");
	}

	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("MSFManager");
	}
};
