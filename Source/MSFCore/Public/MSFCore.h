// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

class FMSFCoreModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static FMSFCoreModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FMSFCoreModule>("MSFCore");
	}

	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("MSFCore");
	}
};
