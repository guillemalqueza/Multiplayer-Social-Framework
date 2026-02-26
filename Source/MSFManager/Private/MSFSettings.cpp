// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFSettings.h"

#define LOCTEXT_NAMESPACE "MSFSettings"

UMSFSettings::UMSFSettings()
	: bEnableEOS(true)
	, bEnableDiscord(true)
{
}

FName UMSFSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}

#if WITH_EDITOR
FText UMSFSettings::GetSectionText() const
{
	return LOCTEXT("SettingsDisplayName", "Multiplayer Social Framework");
}

FText UMSFSettings::GetSectionDescription() const
{
	return LOCTEXT("SettingsDescription", "Configure settings for the Multiplayer Social Framework plugin");
}
#endif

#undef LOCTEXT_NAMESPACE
