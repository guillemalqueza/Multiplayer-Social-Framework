// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFEOSSessionService.h"

#include "MSFLog.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"

IOnlineSessionPtr UMSFEOSSessionService::GetSessionInterface() const
{
	const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld());
	if (!OSS)
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: No Online Subsystem available"));
		return nullptr;
	}
	return OSS->GetSessionInterface();
}

void UMSFEOSSessionService::Initialize()
{
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Initialized"));
}

void UMSFEOSSessionService::Shutdown()
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionDelegateHandle);
		SessionInterface->ClearOnStartSessionCompleteDelegate_Handle(StartSessionDelegateHandle);
	}

	IMSFSessionInterface::Shutdown();

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Shutdown"));
}

void UMSFEOSSessionService::CreateSession(const FMSFCreateSessionOptions& Options)
{
	IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available"));

		FMSFSessionResult Fail;
		Fail.bWasSuccessful = false;
		Fail.ServiceUsed = EMSFServiceType::EOS;
		Fail.ErrorMessage = TEXT("Session interface not available.");
		OnCreateSessionCompleteDelegate.Broadcast(Fail);
		return;
	}

	if (SessionInterface->GetNamedSession(Options.SessionName))
	{
		UE_LOG(LogMSFEOS, Warning,
		       TEXT("MSFEOSSessionService: Session '%s' already exists, destroying it before creating a new one"),
		       *Options.SessionName.ToString());
		SessionInterface->DestroySession(Options.SessionName);
	}

	FOnlineSessionSettings SessionSettings;
	SessionSettings.NumPublicConnections = Options.MaxPublicConnections;
	SessionSettings.NumPrivateConnections = 0;
	SessionSettings.bShouldAdvertise = Options.bShouldAdvertise;
	SessionSettings.bUsesPresence = Options.bUsesPresence;
	SessionSettings.bAllowJoinInProgress = Options.bAllowJoinInProgress;
	SessionSettings.bAllowJoinViaPresence = Options.bAllowJoinViaPresence;
	SessionSettings.bAllowJoinViaPresenceFriendsOnly = false;
	SessionSettings.bAllowInvites = Options.bAllowInvites;
	SessionSettings.bIsDedicated = Options.bIsDedicated;
	SessionSettings.bIsLANMatch = false;
	SessionSettings.bAntiCheatProtected = false;
	SessionSettings.bUsesStats = false;
	SessionSettings.bUseLobbiesIfAvailable = Options.bUsesPresence;
	SessionSettings.bUseLobbiesVoiceChatIfAvailable = false;

	for (const auto& Pair : Options.CustomSettings)
	{
		SessionSettings.Set(
			FName(*Pair.Key),
			Pair.Value,
			EOnlineDataAdvertisementType::ViaOnlineService
		);
	}

	FOnCreateSessionCompleteDelegate Delegate = FOnCreateSessionCompleteDelegate::CreateUObject(
		this, &UMSFEOSSessionService::OnCreateSessionComplete);
	CreateSessionDelegateHandle = SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(Delegate);

	const bool bCallSucceeded = SessionInterface->CreateSession(0, Options.SessionName, SessionSettings);
	if (!bCallSucceeded)
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: CreateSession OSS call failed synchronously for session '%s'"),
		       *Options.SessionName.ToString());

		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionDelegateHandle);

		FMSFSessionResult Fail;
		Fail.bWasSuccessful = false;
		Fail.ServiceUsed = EMSFServiceType::EOS;
		Fail.ErrorMessage = TEXT("OSS CreateSession call failed.");
		OnCreateSessionCompleteDelegate.Broadcast(Fail);
	}
}

void UMSFEOSSessionService::StartSession(FName SessionName)
{
	IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available to start session '%s'"),
		       *SessionName.ToString());

		FMSFSessionResult Fail;
		Fail.bWasSuccessful = false;
		Fail.ServiceUsed = EMSFServiceType::EOS;
		Fail.ErrorMessage = TEXT("Session interface not available.");
		OnStartSessionCompleteDelegate.Broadcast(Fail);
		return;
	}

	FOnStartSessionCompleteDelegate Delegate = FOnStartSessionCompleteDelegate::CreateUObject(
		this, &UMSFEOSSessionService::OnStartSessionComplete);
	StartSessionDelegateHandle = SessionInterface->AddOnStartSessionCompleteDelegate_Handle(Delegate);

	const bool bCallSucceeded = SessionInterface->StartSession(SessionName);
	if (!bCallSucceeded)
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: StartSession OSS call failed synchronously for session '%s'"),
		       *SessionName.ToString());

		SessionInterface->ClearOnStartSessionCompleteDelegate_Handle(StartSessionDelegateHandle);

		FMSFSessionResult Fail;
		Fail.bWasSuccessful = false;
		Fail.ServiceUsed = EMSFServiceType::EOS;
		Fail.ErrorMessage = TEXT("OSS StartSession call failed.");
		OnStartSessionCompleteDelegate.Broadcast(Fail);
	}
}

void UMSFEOSSessionService::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionDelegateHandle);
	}

	if (bWasSuccessful)
	{
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Session '%s' created successfully"),
		       *SessionName.ToString());
	}
	else
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Failed to create session '%s'"), *SessionName.ToString());
	}

	FMSFSessionResult Result;
	Result.bWasSuccessful = bWasSuccessful;
	Result.ServiceUsed = EMSFServiceType::EOS;
	Result.ErrorMessage = bWasSuccessful
		                      ? TEXT("")
		                      : FString::Printf(TEXT("EOS failed to create session '%s'."), *SessionName.ToString());

	OnCreateSessionCompleteDelegate.Broadcast(Result);
}

void UMSFEOSSessionService::OnStartSessionComplete(FName SessionName, bool bWasSuccessful)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnStartSessionCompleteDelegate_Handle(StartSessionDelegateHandle);
	}

	if (bWasSuccessful)
	{
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Session '%s' started successfully"),
		       *SessionName.ToString());
	}
	else
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Failed to start session '%s'"), *SessionName.ToString());
	}

	FMSFSessionResult Result;
	Result.bWasSuccessful = bWasSuccessful;
	Result.ServiceUsed = EMSFServiceType::EOS;
	Result.ErrorMessage = bWasSuccessful
		                      ? TEXT("")
		                      : FString::Printf(TEXT("EOS failed to start session '%s'."), *SessionName.ToString());

	OnStartSessionCompleteDelegate.Broadcast(Result);
}
