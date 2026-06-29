// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFEOS.h"

#include "MSFEOSAuthenticationService.h"
#include "MSFEOSFriendsService.h"
#include "MSFEOSPresenceService.h"
#include "MSFEOSSessionService.h"
#include "MSFEOSVoiceService.h"
#include "MSFServiceRegistry.h"
#include "MSFTypes.h"

#define LOCTEXT_NAMESPACE "FMSFEOSModule"

void FMSFEOSModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::EOS, EMSFServiceCategory::Authentication, UMSFEOSAuthenticationService::StaticClass());
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::EOS, EMSFServiceCategory::Session, UMSFEOSSessionService::StaticClass());
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::EOS, EMSFServiceCategory::Presence, UMSFEOSPresenceService::StaticClass());
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::EOS, EMSFServiceCategory::Friends, UMSFEOSFriendsService::StaticClass());
	UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType::EOS, EMSFServiceCategory::Voice, UMSFEOSVoiceService::StaticClass());
}

void FMSFEOSModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMSFEOSModule, MSFEOS)
