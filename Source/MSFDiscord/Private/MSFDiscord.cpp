// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFDiscord.h"

#include "MSFDiscordAuthenticationService.h"
#include "MSFDiscordChatService.h"
#include "MSFDiscordFriendsService.h"
#include "MSFDiscordPresenceService.h"
#include "MSFDiscordSessionService.h"
#include "MSFDiscordVoiceService.h"
#include "MSFServiceRegistry.h"

#define LOCTEXT_NAMESPACE "FMSFDiscordModule"

void FMSFDiscordModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::Discord, EMSFServiceCategory::Authentication, UMSFDiscordAuthenticationService::StaticClass());
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::Discord, EMSFServiceCategory::Session, UMSFDiscordSessionService::StaticClass());
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::Discord, EMSFServiceCategory::Presence, UMSFDiscordPresenceService::StaticClass());
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::Discord, EMSFServiceCategory::Friends, UMSFDiscordFriendsService::StaticClass());
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::Discord, EMSFServiceCategory::Voice, UMSFDiscordVoiceService::StaticClass());
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::Discord, EMSFServiceCategory::Chat, UMSFDiscordChatService::StaticClass());
}

void FMSFDiscordModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMSFDiscordModule, MSFDiscord)
