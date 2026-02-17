// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

class FMSFDiscordModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static FMSFDiscordModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FMSFDiscordModule>("MSFDiscord");
	}

	static bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("MSFDiscord");
	}
};
