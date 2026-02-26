// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFGameInstanceSubsystem.h"

#include "MSFEOSAuthenticationService.h"
#include "MSFLog.h"
#include "MSFServiceRegistry.h"
#include "MSFSettings.h"

void UMSFGameInstanceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Initialized"));
	
	ServiceRegistry = NewObject<UMSFServiceRegistry>(this);
	
	InitializeServices();
}

void UMSFGameInstanceSubsystem::Deinitialize()
{
	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Deinitialized"));
	
	if (ServiceRegistry)
	{
		ServiceRegistry = nullptr;
	}
	
	Super::Deinitialize();
}

void UMSFGameInstanceSubsystem::InitializeServices()
{
	const UMSFSettings* Settings = UMSFSettings::Get();
	if (!Settings)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: Failed to get settings"));
		return;
	}
	
	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Initializing services"));
	
	if (Settings->bEnableEOS)
	{
		UMSFEOSAuthenticationService* EOSAuthService = NewObject<UMSFEOSAuthenticationService>(this);
		EOSAuthService->Initialize();
        
		ServiceRegistry->RegisterAuthenticationService(EMSFServiceType::EOS, EOSAuthService);
	}
	
	if (!ServiceRegistry->HasAnyService())
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No services available"));
	}
}
