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
		SessionInterface->ClearOnEndSessionCompleteDelegate_Handle(EndSessionDelegateHandle);
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionDelegateHandle);
	}

	IMSFSessionInterface::Shutdown();

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Shutdown"));
}

void UMSFEOSSessionService::CreateSession(const FMSFCreateSessionOptions& Options)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available"));
		OnCreateSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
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

	if (!SessionInterface->CreateSession(0, Options.SessionName, SessionSettings))
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: CreateSession OSS call failed synchronously for session '%s'"),
		       *Options.SessionName.ToString());

		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionDelegateHandle);
		OnCreateSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("OSS CreateSession call failed.")));
	}
}

void UMSFEOSSessionService::StartSession(FName SessionName)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available to start session '%s'"),
		       *SessionName.ToString());
		OnStartSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
		return;
	}

	FOnStartSessionCompleteDelegate Delegate = FOnStartSessionCompleteDelegate::CreateUObject(
		this, &UMSFEOSSessionService::OnStartSessionComplete);
	StartSessionDelegateHandle = SessionInterface->AddOnStartSessionCompleteDelegate_Handle(Delegate);

	if (!SessionInterface->StartSession(SessionName))
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: StartSession OSS call failed synchronously for session '%s'"),
		       *SessionName.ToString());

		SessionInterface->ClearOnStartSessionCompleteDelegate_Handle(StartSessionDelegateHandle);
		OnStartSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("OSS StartSession call failed.")));
	}
}

void UMSFEOSSessionService::EndSession(FName SessionName)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available to end session '%s'"),
		       *SessionName.ToString());
		OnEndSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
		return;
	}

	FOnEndSessionCompleteDelegate Delegate = FOnEndSessionCompleteDelegate::CreateUObject(
		this, &UMSFEOSSessionService::OnEndSessionComplete);
	EndSessionDelegateHandle = SessionInterface->AddOnEndSessionCompleteDelegate_Handle(Delegate);

	if (!SessionInterface->EndSession(SessionName))
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: EndSession OSS call failed synchronously for session '%s'"),
		       *SessionName.ToString());

		SessionInterface->ClearOnEndSessionCompleteDelegate_Handle(EndSessionDelegateHandle);
		OnEndSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("OSS EndSession call failed.")));
	}
}

void UMSFEOSSessionService::DestroySession(FName SessionName)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available to destroy session '%s'"),
		       *SessionName.ToString());
		OnDestroySessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
		return;
	}

	FOnDestroySessionCompleteDelegate Delegate = FOnDestroySessionCompleteDelegate::CreateUObject(
		this, &UMSFEOSSessionService::OnDestroySessionComplete);
	DestroySessionDelegateHandle = SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(Delegate);

	if (!SessionInterface->DestroySession(SessionName))
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: DestroySession OSS call failed synchronously for session '%s'"),
		       *SessionName.ToString());

		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionDelegateHandle);
		OnDestroySessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("OSS DestroySession call failed.")));
	}
}

void UMSFEOSSessionService::OnSessionOperationComplete(FName SessionName, bool bWasSuccessful, FDelegateHandle& Handle,
	TFunction<void(const IOnlineSessionPtr&, FDelegateHandle&)> ClearFn, FOnMSFSessionComplete& Delegate,
	const TCHAR* ActionName)
{
	if (const IOnlineSessionPtr SI = GetSessionInterface())
	{
		ClearFn(SI, Handle);
	}

	if (bWasSuccessful)
	{
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Session '%s' %s successfully"),
		       *SessionName.ToString(), ActionName);
	}
	else
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Failed to %s session '%s'"),
		       ActionName, *SessionName.ToString());
	}

	FMSFSessionResult Result;
	Result.bWasSuccessful = bWasSuccessful;
	Result.ServiceUsed = EMSFServiceType::EOS;
	Result.ErrorMessage = bWasSuccessful
		? TEXT("")
		: FString::Printf(TEXT("EOS failed to %s session '%s'."), ActionName, *SessionName.ToString());

	Delegate.Broadcast(Result);
}

void UMSFEOSSessionService::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	OnSessionOperationComplete(
		SessionName, bWasSuccessful,
		CreateSessionDelegateHandle,
		[](const IOnlineSessionPtr& SI, FDelegateHandle& Handle)
		{
			SI->ClearOnCreateSessionCompleteDelegate_Handle(Handle);
		},
		OnCreateSessionCompleteDelegate,
		TEXT("create"));
}

void UMSFEOSSessionService::OnStartSessionComplete(FName SessionName, bool bWasSuccessful)
{
	OnSessionOperationComplete(
		SessionName, bWasSuccessful,
		StartSessionDelegateHandle,
		[](const IOnlineSessionPtr& SI, FDelegateHandle& Handle)
		{
			SI->ClearOnStartSessionCompleteDelegate_Handle(Handle);
		},
		OnStartSessionCompleteDelegate,
		TEXT("start"));
}

void UMSFEOSSessionService::OnEndSessionComplete(FName SessionName, bool bWasSuccessful)
{
	OnSessionOperationComplete(
		SessionName, bWasSuccessful,
		EndSessionDelegateHandle,
		[](const IOnlineSessionPtr& SI, FDelegateHandle& Handle)
		{
			SI->ClearOnEndSessionCompleteDelegate_Handle(Handle);
		},
		OnEndSessionCompleteDelegate,
		TEXT("end"));
}

void UMSFEOSSessionService::OnDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	OnSessionOperationComplete(
		SessionName, bWasSuccessful,
		DestroySessionDelegateHandle,
		[](const IOnlineSessionPtr& SI, FDelegateHandle& Handle)
		{
			SI->ClearOnDestroySessionCompleteDelegate_Handle(Handle);
		},
		OnDestroySessionCompleteDelegate,
		TEXT("destroy"));
}
