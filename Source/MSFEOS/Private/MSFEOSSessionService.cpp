// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFEOSSessionService.h"

#include "MSFLog.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"

IOnlineSessionPtr UMSFEOSSessionService::GetSessionInterface() const
{
	const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM);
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

	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (SessionInterface.IsValid())
	{
		InviteReceivedHandle = SessionInterface->AddOnSessionInviteReceivedDelegate_Handle(
			FOnSessionInviteReceivedDelegate::CreateUObject(this, &UMSFEOSSessionService::OnInviteReceived));
		
		SessionUserInviteAcceptedDelegateHandle = SessionInterface->AddOnSessionUserInviteAcceptedDelegate_Handle(
			FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &UMSFEOSSessionService::OnSessionUserInviteAccepted));
	}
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
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsDelegateHandle);
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionDelegateHandle);
		SessionInterface->ClearOnSessionInviteReceivedDelegate_Handle(InviteReceivedHandle);
		
		SessionInterface->ClearOnSessionUserInviteAcceptedDelegate_Handle(SessionUserInviteAcceptedDelegateHandle);
	}

	SessionSearch.Reset();
	PendingInvites.Empty();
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
	SessionSettings.bUseLobbiesVoiceChatIfAvailable = Options.bUseLobbiesVoiceChatIfAvailable;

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

	if (!SessionInterface->CreateSession(LocalUserIndex, Options.SessionName, SessionSettings))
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

void UMSFEOSSessionService::FindSessions(const FMSFFindSessionsOptions& Options)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available for FindSessions"));
		OnFindSessionsCompleteDelegate.Broadcast(
			FMSFFindSessionsResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
		return;
	}

	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->MaxSearchResults = Options.MaxResults;
	SessionSearch->bIsLanQuery = false;
	SessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
	SessionSearch->QuerySettings.Set(SETTING_SESSION_TEMPLATE_NAME, Options.SessionTemplateName, EOnlineComparisonOp::Equals);

	FindSessionsDelegateHandle = SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &UMSFEOSSessionService::OnFindSessionsComplete));

	if (!SessionInterface->FindSessions(LocalUserIndex, SessionSearch.ToSharedRef()))
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: FindSessions call failed synchronously"));
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsDelegateHandle);
		SessionSearch.Reset();
		OnFindSessionsCompleteDelegate.Broadcast(
			FMSFFindSessionsResult::MakeFail(EMSFServiceType::EOS, TEXT("OSS FindSessions call failed.")));
	}
}

void UMSFEOSSessionService::JoinSession(const FMSFJoinSessionOptions& Options)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available for JoinSession"));
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
		return;
	}

	const FOnlineSessionSearchResult* SearchResult = nullptr;

	if (PendingInvites.IsValidIndex(Options.SearchResultHandle) && !SessionSearch.IsValid())
	{
		SearchResult = &PendingInvites[Options.SearchResultHandle];
	}
	else if (SessionSearch.IsValid() && SessionSearch->SearchResults.IsValidIndex(Options.SearchResultHandle))
	{
		SearchResult = &SessionSearch->SearchResults[Options.SearchResultHandle];
	}

	if (!SearchResult)
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: Invalid SearchResultHandle %d — call FindSessions first"),
		       Options.SearchResultHandle);
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Invalid search result handle.")));
		return;
	}

	PendingJoinSessionName = Options.SessionName;

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Joining session '%s' (handle=%d)"),
	       *Options.SessionName.ToString(), Options.SearchResultHandle);

	JoinSessionDelegateHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &UMSFEOSSessionService::OnJoinSessionComplete));

	if (!SessionInterface->JoinSession(LocalUserIndex, Options.SessionName, *SearchResult))
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: JoinSession call failed synchronously for '%s'"),
		       *Options.SessionName.ToString());
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionDelegateHandle);
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("OSS JoinSession call failed.")));
	}
}


void UMSFEOSSessionService::LeaveSession(FName SessionName)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available to leave '%s'"),
		       *SessionName.ToString());
		OnLeaveSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
		return;
	}

	DestroySessionDelegateHandle = SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(
		FOnDestroySessionCompleteDelegate::CreateLambda(
			[this, SessionName](FName Name, bool bWasSuccessful)
			{
				if (const IOnlineSessionPtr SessionInterface = GetSessionInterface())
				{
					SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionDelegateHandle);
				}

				UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: LeaveSession '%s' %s"),
				       *Name.ToString(), bWasSuccessful ? TEXT("succeeded") : TEXT("failed"));

				FMSFSessionResult Result;
				Result.bWasSuccessful = bWasSuccessful;
				Result.ServiceUsed = EMSFServiceType::EOS;
				if (!bWasSuccessful)
				{
					Result.ErrorMessage = FString::Printf(
						TEXT("EOS failed to leave session '%s'."), *Name.ToString());
				}
				OnLeaveSessionCompleteDelegate.Broadcast(Result);
			}));

	if (!SessionInterface->DestroySession(SessionName))
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: LeaveSession (DestroySession) failed synchronously for '%s'"),
		       *SessionName.ToString());
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionDelegateHandle);
		OnLeaveSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("OSS DestroySession (leave) call failed.")));
	}
}

void UMSFEOSSessionService::SendInvite(FName SessionName, const FString& FriendUserId)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Session interface not available for SendInvite"));
		OnSendInviteCompleteDelegate.Broadcast(
			FMSFInviteResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
		return;
	}

	const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM);
	if (!OSS)
	{
		OnSendInviteCompleteDelegate.Broadcast(
			FMSFInviteResult::MakeFail(EMSFServiceType::EOS, TEXT("Online subsystem not available.")));
		return;
	}

	const IOnlineIdentityPtr Identity = OSS->GetIdentityInterface();
	if (!Identity.IsValid())
	{
		OnSendInviteCompleteDelegate.Broadcast(
			FMSFInviteResult::MakeFail(EMSFServiceType::EOS, TEXT("Identity interface not available.")));
		return;
	}

	FUniqueNetIdPtr FriendId = Identity->CreateUniquePlayerId(FriendUserId);
	if (!FriendId.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Could not create UniqueNetId from '%s'"), *FriendUserId);
		OnSendInviteCompleteDelegate.Broadcast(
			FMSFInviteResult::MakeFail(EMSFServiceType::EOS, TEXT("Invalid friend user id.")));
		return;
	}

	const bool bOk = SessionInterface->SendSessionInviteToFriend(LocalUserIndex, SessionName, *FriendId);

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: SendInvite to '%s' for session '%s': %s"),
	       *FriendUserId, *SessionName.ToString(), bOk ? TEXT("sent") : TEXT("failed"));

	if (bOk)
	{
		FMSFInviteResult Result;
		Result.bWasSuccessful = true;
		Result.ServiceUsed = EMSFServiceType::EOS;
		OnSendInviteCompleteDelegate.Broadcast(Result);
	}
	else
	{
		OnSendInviteCompleteDelegate.Broadcast(
			FMSFInviteResult::MakeFail(EMSFServiceType::EOS, TEXT("SendSessionInviteToFriend failed.")));
	}
}

void UMSFEOSSessionService::AcceptInvite(const FMSFSessionInvite& Invite)
{
	if (!PendingInvites.IsValidIndex(Invite.InviteHandle))
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: AcceptInvite — invalid handle %d"), Invite.InviteHandle);
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Invalid invite handle.")));
		return;
	}

	FMSFJoinSessionOptions Options;
	Options.SessionName = NAME_GameSession;
	Options.SearchResultHandle = Invite.InviteHandle;
	JoinSession(Options);
}

void UMSFEOSSessionService::OnInviteReceived(const FUniqueNetId& UserId, const FUniqueNetId& FromId,
	const FString& AppId, const FOnlineSessionSearchResult& InviteResult)
{
	const int32 Handle = PendingInvites.Add(InviteResult);

	FMSFSessionInvite Invite;
	Invite.ServiceUsed = EMSFServiceType::EOS;
	Invite.SenderUserId = FromId.ToString();
	Invite.InviteHandle = Handle;

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Invite received from '%s' (handle=%d)"),
	       *Invite.SenderUserId, Handle);

	OnSessionInviteReceivedDelegate.Broadcast(Invite);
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

void UMSFEOSSessionService::OnFindSessionsComplete(bool bWasSuccessful)
{
	if (const IOnlineSessionPtr SessionInterface = GetSessionInterface())
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsDelegateHandle);
	}

	if (!bWasSuccessful || !SessionSearch.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: FindSessions failed"));
		OnFindSessionsCompleteDelegate.Broadcast(
			FMSFFindSessionsResult::MakeFail(EMSFServiceType::EOS, TEXT("EOS FindSessions failed.")));
		SessionSearch.Reset();
		return;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: FindSessions succeeded — %d result(s)"),
	       SessionSearch->SearchResults.Num());

	FMSFFindSessionsResult FindResult;
	FindResult.bWasSuccessful = true;
	FindResult.ServiceUsed = EMSFServiceType::EOS;

	for (int32 i = 0; i < SessionSearch->SearchResults.Num(); ++i)
	{
		const FOnlineSessionSearchResult& SR = SessionSearch->SearchResults[i];

		FMSFSessionSearchResult Info;
		Info.ResultHandle = i;
		Info.OwningUserName = SR.Session.OwningUserName;
		Info.OpenPublicConnections = SR.Session.NumOpenPublicConnections;
		Info.MaxPublicConnections = SR.Session.SessionSettings.NumPublicConnections;
		Info.PingInMs = SR.PingInMs;
		
		for (const auto& Kvp : SR.Session.SessionSettings.Settings)
		{
			Info.CustomSettings.Add(Kvp.Key.ToString(), Kvp.Value.Data.ToString());
		}

		FindResult.Sessions.Add(Info);
	}

	OnFindSessionsCompleteDelegate.Broadcast(FindResult);
}

void UMSFEOSSessionService::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type JoinResult)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionDelegateHandle);
	}

	const bool bSuccess = (JoinResult == EOnJoinSessionCompleteResult::Success);

	if (!bSuccess)
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: JoinSession failed for '%s' (result=%d)"),
		       *SessionName.ToString(), static_cast<int32>(JoinResult));

		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS,
			                            FString::Printf(
				                            TEXT("EOS JoinSession failed (code %d)."),
				                            static_cast<int32>(JoinResult))));
		return;
	}

	FString ConnectString;
	if (SessionInterface.IsValid() && SessionInterface->GetResolvedConnectString(SessionName, ConnectString))
	{
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Joined session '%s'. ConnectString='%s'"),
		       *SessionName.ToString(), *ConnectString);
	}
	else
	{
		UE_LOG(LogMSFEOS, Warning,
		       TEXT("MSFEOSSessionService: Joined session '%s' but could not resolve connect string"),
		       *SessionName.ToString());
	}

	FMSFSessionResult Result;
	Result.bWasSuccessful = true;
	Result.ServiceUsed = EMSFServiceType::EOS;
	Result.ConnectString = ConnectString;
	
	if (SessionInterface.IsValid())
	{
		if (FNamedOnlineSession* Session = SessionInterface->GetNamedSession(SessionName))
		{
			for (const auto& Kvp : Session->SessionSettings.Settings)
			{
				Result.CustomSettings.Add(Kvp.Key.ToString(), Kvp.Value.Data.ToString());
			}
		}
	}

	OnJoinSessionCompleteDelegate.Broadcast(Result);
}

void UMSFEOSSessionService::OnSessionUserInviteAccepted(const bool bWasSuccessful, const int32 ControllerId,
	FUniqueNetIdPtr UserId, const FOnlineSessionSearchResult& InviteResult)
{
	if (!bWasSuccessful || !InviteResult.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Failed to process invite accepted from Overlay."));
		return;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Invite accepted from Overlay. Processing join."));

	const int32 Handle = PendingInvites.Add(InviteResult);

	FMSFJoinSessionOptions Options;
	Options.SessionName = NAME_GameSession;
	Options.SearchResultHandle = Handle;

	OnSessionUserInviteAcceptedInternal.Broadcast(Options);
}
