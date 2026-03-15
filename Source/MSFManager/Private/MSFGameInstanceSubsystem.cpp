// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFGameInstanceSubsystem.h"

#include "MSFDiscordAuthenticationService.h"
#include "MSFEOSAuthenticationService.h"
#include "MSFEOSSessionService.h"
#include "MSFLog.h"
#include "MSFServiceRegistry.h"
#include "MSFSettings.h"
#include "Interfaces/MSFAuthenticationInterface.h"
#include "Interfaces/MSFSessionInterface.h"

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
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Authentication);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No authentication service registered for type %d"),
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
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Authentication);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No authentication service registered for type %d"),
		       static_cast<int32>(ServiceType));
		OnLogoutComplete.Broadcast(false);
		return;
	}

	IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(ServiceObject);
	Service->GetOnLogoutCompleteDelegate().RemoveAll(this);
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
		ServiceRegistry->RegisterService(EMSFServiceType::EOS, EMSFServiceCategory::Authentication, EOSAuthService);

		UMSFEOSSessionService* EOSSessionService = NewObject<UMSFEOSSessionService>(this);
		EOSSessionService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::EOS, EMSFServiceCategory::Session, EOSSessionService);
	}
	
	if (Settings->bEnableDiscord)
	{
		UMSFDiscordAuthenticationService* DiscordAuthService = NewObject<UMSFDiscordAuthenticationService>(this);
		DiscordAuthService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::Discord, EMSFServiceCategory::Authentication, DiscordAuthService);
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

void UMSFGameInstanceSubsystem::CreateSession(EMSFServiceType ServiceType, FMSFCreateSessionOptions Options)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Session);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No session service registered for type %d"),
		       static_cast<int32>(ServiceType));

		FMSFSessionResult Fail;
		Fail.bWasSuccessful = false;
		Fail.ServiceUsed = ServiceType;
		Fail.ErrorMessage = TEXT("Session service not available or not enabled in project settings.");
		OnCreateSessionComplete.Broadcast(Fail);
		return;
	}

	IMSFSessionInterface* Service = Cast<IMSFSessionInterface>(ServiceObject);
	Service->GetOnCreateSessionCompleteDelegate().RemoveAll(this);
	Service->GetOnCreateSessionCompleteDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleCreateSessionComplete);
	Service->CreateSession(Options);
}

void UMSFGameInstanceSubsystem::StartSession(EMSFServiceType ServiceType, FName SessionName)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Session);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No session service registered for type %d"),
		       static_cast<int32>(ServiceType));

		FMSFSessionResult Fail;
		Fail.bWasSuccessful = false;
		Fail.ServiceUsed = ServiceType;
		Fail.ErrorMessage = TEXT("Session service not available or not enabled in project settings.");
		OnStartSessionComplete.Broadcast(Fail);
		return;
	}

	IMSFSessionInterface* Service = Cast<IMSFSessionInterface>(ServiceObject);
	Service->GetOnStartSessionCompleteDelegate().RemoveAll(this);
	Service->GetOnStartSessionCompleteDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleStartSessionComplete);
	Service->StartSession(SessionName);
}

void UMSFGameInstanceSubsystem::HandleCreateSessionComplete(const FMSFSessionResult& Result)
{
	OnCreateSessionComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleStartSessionComplete(const FMSFSessionResult& Result)
{
	OnStartSessionComplete.Broadcast(Result);
}
