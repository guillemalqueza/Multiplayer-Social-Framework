// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFGameInstanceSubsystem.h"

#include "MSFDiscordAuthenticationService.h"
#include "MSFEOSAuthenticationService.h"
#include "MSFLog.h"
#include "MSFServiceRegistry.h"
#include "MSFSettings.h"
#include "Interfaces/MSFAuthenticationInterface.h"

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
		ServiceRegistry->Shutdown();
		ServiceRegistry = nullptr;
	}
	
	Super::Deinitialize();
}

void UMSFGameInstanceSubsystem::Login(EMSFServiceType ServiceType, FMSFLoginOptions Options)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No service registered for type %d"),
		       static_cast<int32>(ServiceType));

		FMSFLoginResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.ServiceUsed = ServiceType;
		FailResult.ErrorMessage = TEXT("Service not available or not enabled in project settings.");
		OnLoginComplete.Broadcast(FailResult);
		return;
	}

	IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(ServiceObject);
	Service->GetOnLoginCompleteDelegate().RemoveAll(this);
	Service->GetOnLoginCompleteDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleLoginComplete);
	Service->Login(Options);
}

void UMSFGameInstanceSubsystem::Logout(EMSFServiceType ServiceType)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No service registered for type %d"),
		       static_cast<int32>(ServiceType));
		OnLogoutComplete.Broadcast(false);
		return;
	}

	IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(ServiceObject);
	Service->GetOnLogoutCompleteDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleLogoutComplete);
	Service->Logout();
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
	
	if (Settings->bEnableDiscord)
	{
		UMSFDiscordAuthenticationService* DiscordAuthService = NewObject<UMSFDiscordAuthenticationService>(this);
		DiscordAuthService->Initialize();
		ServiceRegistry->RegisterAuthenticationService(EMSFServiceType::Discord, DiscordAuthService);
	}

	if (!ServiceRegistry->HasAnyService())
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No services available"));
	}
}

void UMSFGameInstanceSubsystem::HandleLoginComplete(const FMSFLoginResult& Result)
{
	OnLoginComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleLogoutComplete(bool bWasSuccessful)
{
	OnLogoutComplete.Broadcast(bWasSuccessful);
}
