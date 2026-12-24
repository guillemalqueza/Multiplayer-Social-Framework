// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFEOSSessionService.h"

#include "MSFLog.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "UObject/UObjectHash.h"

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

		AnySessionDestroyedHandle = SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(
			FOnDestroySessionCompleteDelegate::CreateUObject(this, &UMSFEOSSessionService::OnAnySessionDestroyed));
		ParticipantJoinedHandle = SessionInterface->AddOnSessionParticipantJoinedDelegate_Handle(
			FOnSessionParticipantJoinedDelegate::CreateUObject(this, &UMSFEOSSessionService::OnParticipantJoined));
		ParticipantLeftHandle = SessionInterface->AddOnSessionParticipantLeftDelegate_Handle(
			FOnSessionParticipantLeftDelegate::CreateUObject(this, &UMSFEOSSessionService::OnParticipantLeft));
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
		for (FDelegateHandle& Handle : PendingDestroyHandles)
		{
			SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(Handle);
		}
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsDelegateHandle);
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionDelegateHandle);
		SessionInterface->ClearOnSessionInviteReceivedDelegate_Handle(InviteReceivedHandle);
		
		SessionInterface->ClearOnSessionUserInviteAcceptedDelegate_Handle(SessionUserInviteAcceptedDelegateHandle);
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(AnySessionDestroyedHandle);
		SessionInterface->ClearOnSessionParticipantJoinedDelegate_Handle(ParticipantJoinedHandle);
		SessionInterface->ClearOnSessionParticipantLeftDelegate_Handle(ParticipantLeftHandle);
	}

	PendingDestroyHandles.Empty();
	SessionsBeingDestroyed.Empty();
	SessionSearch.Reset();
	PendingInvites.Empty();
	NextInviteHandle = 0;
	
	Super::Shutdown();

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

		const bool bStarted = DestroySessionWithCallback(Options.SessionName, [this, Options](bool bWasSuccessful)
		{
			if (!bWasSuccessful)
			{
				UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Could not destroy the existing session '%s'"),
				       *Options.SessionName.ToString());
				OnCreateSessionCompleteDelegate.Broadcast(FMSFSessionResult::MakeFail(
					EMSFServiceType::EOS, TEXT("Could not destroy the existing session.")));
				return;
			}
			CreateSessionInternal(Options);
		});

		if (!bStarted)
		{
			OnCreateSessionCompleteDelegate.Broadcast(FMSFSessionResult::MakeFail(
				EMSFServiceType::EOS, TEXT("Could not destroy the existing session.")));
		}
		return;
	}

	CreateSessionInternal(Options);
}

void UMSFEOSSessionService::CreateSessionInternal(const FMSFCreateSessionOptions& Options)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		OnCreateSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
		return;
	}

	CurrentSessionName = Options.SessionName;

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
	SessionSettings.bUseLobbiesIfAvailable = true;
	SessionSettings.bUseLobbiesVoiceChatIfAvailable = Options.bUseLobbiesVoiceChatIfAvailable;

	if (!Options.CustomSettings.Contains(SETTING_SESSION_TEMPLATE_NAME.ToString()))
	{
		SessionSettings.Set(SETTING_SESSION_TEMPLATE_NAME, FMSFFindSessionsOptions().SessionTemplateName,
		                    EOnlineDataAdvertisementType::ViaOnlineService);
	}

	for (const auto& Pair : Options.CustomSettings)
	{
		SessionSettings.Set(
			FName(*Pair.Key),
			Pair.Value,
			EOnlineDataAdvertisementType::ViaOnlineService
		);
	}

	SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionDelegateHandle);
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

	SessionInterface->ClearOnStartSessionCompleteDelegate_Handle(StartSessionDelegateHandle);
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

	SessionInterface->ClearOnEndSessionCompleteDelegate_Handle(EndSessionDelegateHandle);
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

	const bool bStarted = DestroySessionWithCallback(SessionName, [this, SessionName](bool bWasSuccessful)
	{
		OnDestroySessionCompleteDelegate.Broadcast(MakeSessionResult(SessionName, bWasSuccessful, TEXT("destroy")));
	});

	if (!bStarted)
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: DestroySession OSS call failed synchronously for session '%s'"),
		       *SessionName.ToString());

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

	SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsDelegateHandle);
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

	TOptional<FOnlineSessionSearchResult> SearchResult;
	if (Options.InviteHandle != INDEX_NONE)
	{
		FOnlineSessionSearchResult Invite;
		if (!PendingInvites.RemoveAndCopyValue(Options.InviteHandle, Invite))
		{
			UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Invalid InviteHandle %d"), Options.InviteHandle);
			OnJoinSessionCompleteDelegate.Broadcast(
				FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Invalid invite handle.")));
			return;
		}
		SearchResult = MoveTemp(Invite);
	}
	else if (SessionSearch.IsValid() && SessionSearch->SearchResults.IsValidIndex(Options.SearchResultHandle))
	{
		SearchResult = SessionSearch->SearchResults[Options.SearchResultHandle];
	}

	if (!SearchResult.IsSet())
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: Invalid SearchResultHandle %d — call FindSessions first"),
		       Options.SearchResultHandle);
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Invalid search result handle.")));
		return;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Joining session '%s' (search handle=%d, invite handle=%d)"),
	       *Options.SessionName.ToString(), Options.SearchResultHandle, Options.InviteHandle);

	if (SessionInterface->GetNamedSession(Options.SessionName))
	{
		UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSSessionService: Leaving current session '%s' before joining"),
		       *Options.SessionName.ToString());

		const FName SessionName = Options.SessionName;
		const bool bStarted = DestroySessionWithCallback(SessionName,
			[this, SessionName, Result = SearchResult.GetValue()](bool bWasSuccessful)
			{
				if (!bWasSuccessful)
				{
					OnJoinSessionCompleteDelegate.Broadcast(FMSFSessionResult::MakeFail(
						EMSFServiceType::EOS, TEXT("Could not leave the current session.")));
					return;
				}
				JoinSessionInternal(SessionName, Result);
			});

		if (!bStarted)
		{
			OnJoinSessionCompleteDelegate.Broadcast(FMSFSessionResult::MakeFail(
				EMSFServiceType::EOS, TEXT("Could not leave the current session.")));
		}
		return;
	}

	JoinSessionInternal(Options.SessionName, SearchResult.GetValue());
}

void UMSFEOSSessionService::JoinSessionInternal(FName SessionName, const FOnlineSessionSearchResult& SearchResult)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Session interface not available.")));
		return;
	}

	CurrentSessionName = SessionName;

	SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionDelegateHandle);
	JoinSessionDelegateHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &UMSFEOSSessionService::OnJoinSessionComplete));

	if (!SessionInterface->JoinSession(LocalUserIndex, SessionName, SearchResult))
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: JoinSession call failed synchronously for '%s'"),
		       *SessionName.ToString());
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

	const bool bStarted = DestroySessionWithCallback(SessionName, [this, SessionName](bool bWasSuccessful)
	{
		OnLeaveSessionCompleteDelegate.Broadcast(MakeSessionResult(SessionName, bWasSuccessful, TEXT("leave")));
	});

	if (!bStarted)
	{
		UE_LOG(LogMSFEOS, Error,
		       TEXT("MSFEOSSessionService: LeaveSession (DestroySession) failed synchronously for '%s'"),
		       *SessionName.ToString());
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

	FUniqueNetIdPtr FriendId = Identity->CreateUniquePlayerId(FMSFUserId::ToPlatformId(FriendUserId));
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
	if (!PendingInvites.Contains(Invite.InviteHandle))
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: AcceptInvite — invalid handle %d"), Invite.InviteHandle);
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::EOS, TEXT("Invalid invite handle.")));
		return;
	}

	FMSFJoinSessionOptions Options;
	Options.SessionName = NAME_GameSession;
	Options.InviteHandle = Invite.InviteHandle;
	JoinSession(Options);
}

const FNamedOnlineSession* UMSFEOSSessionService::GetActiveSession() const
{
	if (CurrentSessionName.IsNone() || CreateSessionDelegateHandle.IsValid() || JoinSessionDelegateHandle.IsValid())
	{
		return nullptr;
	}

	const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM);
	const IOnlineSessionPtr SessionInterface = OSS ? OSS->GetSessionInterface() : nullptr;
	const FNamedOnlineSession* Session = SessionInterface.IsValid() ? SessionInterface->GetNamedSession(CurrentSessionName) : nullptr;
	if (!Session || Session->SessionState == EOnlineSessionState::NoSession
		|| Session->SessionState == EOnlineSessionState::Creating
		|| Session->SessionState == EOnlineSessionState::Destroying)
	{
		return nullptr;
	}
	return Session;
}

bool UMSFEOSSessionService::GetCurrentSession(FMSFSessionInfo& OutSession) const
{
	const FNamedOnlineSession* Session = GetActiveSession();
	if (!Session)
	{
		return false;
	}

	const FOnlineSessionSettings& Settings = Session->SessionSettings;

	FMSFSessionInfo Info;
	Info.ServiceUsed = EMSFServiceType::EOS;
	Info.SessionName = CurrentSessionName;
	Info.SessionId = Session->GetSessionIdStr();
	Info.CurrentPlayers = FMath::Max(1, Settings.MemberSettings.Num());
	Info.MaxPlayers = Settings.NumPublicConnections + Settings.NumPrivateConnections;

	if (Session->OwningUserId.IsValid())
	{
		Info.HostUserId = FMSFUserId(EMSFServiceType::EOS, Session->OwningUserId->ToString());

		const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM);
		const IOnlineIdentityPtr Identity = OSS ? OSS->GetIdentityInterface() : nullptr;
		const FUniqueNetIdPtr LocalUserId = Identity.IsValid() ? Identity->GetUniquePlayerId(LocalUserIndex) : nullptr;
		Info.bIsHost = LocalUserId.IsValid() && *LocalUserId == *Session->OwningUserId;
	}

	for (const auto& Kvp : Settings.Settings)
	{
		Info.CustomSettings.Add(Kvp.Key.ToString(), Kvp.Value.Data.ToString());
	}

	OutSession = MoveTemp(Info);
	return true;
}

TArray<FMSFSessionMember> UMSFEOSSessionService::GetSessionMembers() const
{
	TArray<FMSFSessionMember> Members;

	const FNamedOnlineSession* Session = GetActiveSession();
	if (!Session)
	{
		return Members;
	}

	const auto AddMember = [this, Session, &Members](const FUniqueNetId& UserId)
	{
		FMSFSessionMember& Member = Members.AddDefaulted_GetRef();
		Member.UserId = FMSFUserId(EMSFServiceType::EOS, UserId.ToString());
		Member.DisplayName = GetMemberDisplayName(*Session, UserId);
		Member.bIsHost = Session->OwningUserId.IsValid() && *Session->OwningUserId == UserId;
	};

	const auto& MemberSettings = Session->SessionSettings.MemberSettings;
	for (const auto& Kvp : MemberSettings)
	{
		AddMember(*Kvp.Key);
	}

	const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM);
	const IOnlineIdentityPtr Identity = OSS ? OSS->GetIdentityInterface() : nullptr;
	const FUniqueNetIdPtr LocalUserId = Identity.IsValid() ? Identity->GetUniquePlayerId(LocalUserIndex) : nullptr;
	if (LocalUserId.IsValid() && !MemberSettings.Contains(LocalUserId.ToSharedRef()))
	{
		AddMember(*LocalUserId);
	}

	return Members;
}

FString UMSFEOSSessionService::GetMemberDisplayName(const FNamedOnlineSession& Session, const FUniqueNetId& UserId) const
{
	const UWorld* World = GetWorld();

	const IOnlineSubsystem* OSS = Online::GetSubsystem(World, EOS_SUBSYSTEM);
	const IOnlineIdentityPtr Identity = OSS ? OSS->GetIdentityInterface() : nullptr;
	const FString Nickname = Identity.IsValid() ? Identity->GetPlayerNickname(UserId) : FString();
	if (!Nickname.IsEmpty())
	{
		return Nickname;
	}

	if (const AGameStateBase* GameState = World ? World->GetGameState() : nullptr)
	{
		for (const APlayerState* PlayerState : GameState->PlayerArray)
		{
			const FUniqueNetIdPtr PlayerId = PlayerState ? PlayerState->GetUniqueId().GetUniqueNetId() : nullptr;
			if (PlayerId.IsValid() && *PlayerId == UserId && !PlayerState->GetPlayerName().IsEmpty())
			{
				return PlayerState->GetPlayerName();
			}
		}
	}

	if (Session.OwningUserId.IsValid() && *Session.OwningUserId == UserId && !Session.OwningUserName.IsEmpty())
	{
		return Session.OwningUserName;
	}

	return UserId.ToString();
}

int32 UMSFEOSSessionService::AddPendingInvite(const FOnlineSessionSearchResult& InviteResult)
{
	const int32 Handle = NextInviteHandle++;
	FOnlineSession& InviteSession = PendingInvites.Add(Handle, InviteResult).Session;

	if (!InviteSession.OwningUserId.IsValid() && SessionSearch.IsValid())
	{
		const FString SessionId = InviteSession.GetSessionIdStr();
		for (const FOnlineSessionSearchResult& SearchResult : SessionSearch->SearchResults)
		{
			if (SearchResult.Session.OwningUserId.IsValid() && SearchResult.Session.GetSessionIdStr() == SessionId)
			{
				InviteSession.OwningUserId = SearchResult.Session.OwningUserId;
				InviteSession.OwningUserName = SearchResult.Session.OwningUserName;
				break;
			}
		}
	}
	return Handle;
}

void UMSFEOSSessionService::OnInviteReceived(const FUniqueNetId& UserId, const FUniqueNetId& FromId,
	const FString& AppId, const FOnlineSessionSearchResult& InviteResult)
{
	if (!InviteResult.IsSessionInfoValid())
	{
		UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSSessionService: Ignoring invite from '%s', its session is no longer available"),
		       *FromId.ToString());
		return;
	}

	const int32 Handle = AddPendingInvite(InviteResult);

	FMSFSessionInvite Invite;
	Invite.ServiceUsed = EMSFServiceType::EOS;
	Invite.SenderUserId = FromId.ToString();
	Invite.InviteHandle = Handle;

	if (const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM))
	{
		if (const IOnlineFriendsPtr Friends = OSS->GetFriendsInterface())
		{
			if (const TSharedPtr<FOnlineFriend> Friend = Friends->GetFriend(LocalUserIndex, FromId, TEXT("Default")))
			{
				Invite.SenderDisplayName = Friend->GetDisplayName();
			}
		}
	}
	if (Invite.SenderDisplayName.IsEmpty())
	{
		const FString& OwnerName = PendingInvites.FindChecked(Handle).Session.OwningUserName;
		Invite.SenderDisplayName = !OwnerName.IsEmpty()
			                           ? OwnerName
			                           : Invite.SenderUserId;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Invite received from '%s' (handle=%d)"),
	       *Invite.SenderUserId, Handle);

	OnSessionInviteReceivedDelegate.Broadcast(Invite);
}

UMSFEOSSessionService* UMSFEOSSessionService::FindFromSibling(const UObject* SiblingService)
{
	const UObject* Owner = SiblingService ? SiblingService->GetOuter() : nullptr;
	if (!Owner)
	{
		return nullptr;
	}

	TArray<UObject*> Siblings;
	GetObjectsWithOuter(Owner, Siblings, false);
	for (UObject* Object : Siblings)
	{
		if (UMSFEOSSessionService* SessionService = Cast<UMSFEOSSessionService>(Object))
		{
			return SessionService;
		}
	}
	return nullptr;
}

void UMSFEOSSessionService::LeaveBeforeLogout(TFunction<void()> OnDone)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	const FName SessionName = CurrentSessionName;
	if (!SessionInterface.IsValid() || SessionName.IsNone() || !SessionInterface->GetNamedSession(SessionName))
	{
		OnDone();
		return;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Leaving session '%s' before the logout"), *SessionName.ToString());

	const bool bStarted = DestroySessionWithCallback(SessionName, [this, SessionName, OnDone](bool bWasSuccessful)
	{
		OnLeaveSessionCompleteDelegate.Broadcast(MakeSessionResult(SessionName, bWasSuccessful, TEXT("leave")));
		OnDone();
	});

	if (!bStarted)
	{
		OnDone();
	}
}

bool UMSFEOSSessionService::DestroySessionWithCallback(FName SessionName, TFunction<void(bool)> OnDone)
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		return false;
	}

	const bool bExisted = SessionInterface->GetNamedSession(SessionName) != nullptr;

	const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM);
	const IOnlineIdentityPtr Identity = OSS ? OSS->GetIdentityInterface() : nullptr;
	if (bExisted && (!Identity.IsValid() || !Identity->GetUniquePlayerId(LocalUserIndex).IsValid()))
	{
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Removing local session '%s', the user is not logged in"),
		       *SessionName.ToString());
		SessionInterface->RemoveNamedSession(SessionName);
		if (OnDone)
		{
			OnDone(true);
		}
		return true;
	}

	TSharedRef<FDelegateHandle> Handle = MakeShared<FDelegateHandle>();
	*Handle = SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(
		FOnDestroySessionCompleteDelegate::CreateWeakLambda(this,
			[this, SessionName, Handle, bExisted, OnDone = MoveTemp(OnDone)](FName Name, bool bWasSuccessful)
			{
				if (Name != SessionName)
				{
					return;
				}

				UMSFEOSSessionService* Self = this;
				const TFunction<void(bool)> Callback = OnDone;
				const bool bIsGone = bExisted && Self->IsLocalSessionGone(SessionName);
				Self->ReleaseDestroyHandle(*Handle);
				if (Callback)
				{
					Callback(bWasSuccessful || bIsGone);
				}
			}));
	PendingDestroyHandles.Add(*Handle);
	SessionsBeingDestroyed.Add(SessionName);

	if (!SessionInterface->DestroySession(SessionName))
	{
		SessionsBeingDestroyed.Remove(SessionName);
		ReleaseDestroyHandle(*Handle);
		return false;
	}
	return true;
}

bool UMSFEOSSessionService::IsLocalSessionGone(FName SessionName) const
{
	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	return SessionInterface.IsValid() && !SessionInterface->GetNamedSession(SessionName);
}

void UMSFEOSSessionService::OnAnySessionDestroyed(FName SessionName, bool bWasSuccessful)
{
	const bool bRequestedByMSF = SessionsBeingDestroyed.Remove(SessionName) > 0;
	if (!bRequestedByMSF && IsLocalSessionGone(SessionName))
	{
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Session '%s' was closed by EOS"), *SessionName.ToString());
		OnLeaveSessionCompleteDelegate.Broadcast(MakeSessionResult(SessionName, true, TEXT("leave")));
	}
}

void UMSFEOSSessionService::OnParticipantJoined(FName SessionName, const FUniqueNetId& UserId)
{
	NotifyMemberChanged(SessionName, UserId, true);
}

void UMSFEOSSessionService::OnParticipantLeft(FName SessionName, const FUniqueNetId& UserId,
	EOnSessionParticipantLeftReason Reason)
{
	NotifyMemberChanged(SessionName, UserId, false);
}

void UMSFEOSSessionService::NotifyMemberChanged(FName SessionName, const FUniqueNetId& UserId, bool bJoined)
{
	const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM);
	const IOnlineIdentityPtr Identity = OSS ? OSS->GetIdentityInterface() : nullptr;
	const FUniqueNetIdPtr LocalUserId = Identity.IsValid() ? Identity->GetUniquePlayerId(LocalUserIndex) : nullptr;
	if (LocalUserId.IsValid() && *LocalUserId == UserId)
	{
		return;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Player '%s' %s session '%s'"), *UserId.ToString(),
	       bJoined ? TEXT("joined") : TEXT("left"), *SessionName.ToString());

	OnSessionMemberChangedDelegate.Broadcast(FMSFUserId(EMSFServiceType::EOS, UserId.ToString()), bJoined);

	const IOnlineSessionPtr SessionInterface = GetSessionInterface();
	if (const FNamedOnlineSession* Session = SessionInterface.IsValid() ? SessionInterface->GetNamedSession(SessionName) : nullptr)
	{
		const FOnlineSessionSettings& Settings = Session->SessionSettings;
		OnLobbyMembersChangedDelegate.Broadcast(Settings.MemberSettings.Num(),
		                                        Settings.NumPublicConnections + Settings.NumPrivateConnections);
	}
}

void UMSFEOSSessionService::ReleaseDestroyHandle(FDelegateHandle Handle)
{
	PendingDestroyHandles.Remove(Handle);
	if (const IOnlineSessionPtr SessionInterface = GetSessionInterface())
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(Handle);
	}
}

FMSFSessionResult UMSFEOSSessionService::MakeSessionResult(FName SessionName, bool bWasSuccessful,
	const TCHAR* ActionName) const
{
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
	if (const IOnlineSessionPtr SessionInterface = GetSessionInterface())
	{
		if (const FNamedOnlineSession* Session = SessionInterface->GetNamedSession(SessionName))
		{
			Result.SessionId = Session->GetSessionIdStr();
		}
	}
	return Result;
}

void UMSFEOSSessionService::OnSessionOperationComplete(FName SessionName, bool bWasSuccessful, FDelegateHandle& Handle,
	TFunction<void(const IOnlineSessionPtr&, FDelegateHandle&)> ClearFn, FOnMSFSessionComplete& Delegate,
	const TCHAR* ActionName)
{
	if (const IOnlineSessionPtr SI = GetSessionInterface())
	{
		ClearFn(SI, Handle);
	}

	Delegate.Broadcast(MakeSessionResult(SessionName, bWasSuccessful, ActionName));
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
			Result.SessionId = Session->GetSessionIdStr();
			if (Session->OwningUserId.IsValid())
			{
				Result.HostUserId = FMSFUserId(EMSFServiceType::EOS, Session->OwningUserId->ToString());
			}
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
	if (!bWasSuccessful || !InviteResult.IsSessionInfoValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSSessionService: Failed to process invite accepted from Overlay (%s)"),
		       bWasSuccessful ? TEXT("invalid session") : TEXT("lobby data not available"));
		return;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSSessionService: Invite accepted from Overlay. Processing join."));

	FMSFJoinSessionOptions Options;
	Options.SessionName = NAME_GameSession;
	Options.InviteHandle = AddPendingInvite(InviteResult);

	OnJoinSessionRequestedDelegate.Broadcast(Options);
}
