// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFDiscordSessionService.h"

#include "DiscordPartnerSDKSettings.h"
#include "MSFGameInstanceSubsystem.h"
#include "MSFLog.h"
#include "UObject/UObjectHash.h"

namespace MSFDiscordSession
{
	/** Parses a Discord user id, accepting both "2:123456" and "123456". Returns false if it is not a valid id. */
	static bool ParseDiscordUserId(const FString& InId, uint64& OutId)
	{
		const FString RawId = FMSFUserId::ToPlatformId(InId);
		if (RawId.IsEmpty())
		{
			return false;
		}

		for (const TCHAR Char : RawId)
		{
			if (!FChar::IsDigit(Char))
			{
				return false;
			}
		}

		OutId = FCString::Strtoui64(*RawId, nullptr, 10);
		return OutId != 0;
	}

	/**
	 * Creates the secret of a new lobby, formatted as "Guid_HostId". Discord lobbies have no owner, and the secret
	 * is the only data that every player who joins already has.
	 */
	static FString MakeLobbySecret(const FMSFUserId& HostUserId)
	{
		const FString Guid = FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens);
		const FString HostId = HostUserId.GetPlatformId();
		return HostId.IsEmpty() ? Guid : FString::Printf(TEXT("%s_%s"), *Guid, *HostId);
	}

	/** Gets the host stored in a lobby secret. Empty if the secret was not created by MakeLobbySecret. */
	static FMSFUserId GetHostFromSecret(const FString& Secret)
	{
		FString Guid;
		FString HostId;
		uint64 ParsedId = 0;
		if (!Secret.Split(TEXT("_"), &Guid, &HostId) || !ParseDiscordUserId(HostId, ParsedId))
		{
			return FMSFUserId();
		}
		return FMSFUserId(EMSFServiceType::Discord, HostId);
	}

	/** Gets the display name of a user, or the id if Discord has not sent the user data to this client. */
	static FString GetUserDisplayName(UDiscordClient* Client, FDiscordUniqueID UserId)
	{
		FString DisplayName;
		if (UDiscordUserHandle* User = Client ? Client->GetUser(UserId) : nullptr)
		{
			DisplayName = User->DisplayName();
		}
		return DisplayName.IsEmpty() ? FString::Printf(TEXT("%llu"), UserId.Value) : DisplayName;
	}
}

void UMSFDiscordSessionService::Initialize()
{
	if (UMSFGameInstanceSubsystem* Subsystem = Cast<UMSFGameInstanceSubsystem>(GetOuter()))
	{
		Subsystem->OnLoginComplete.AddDynamic(this, &UMSFDiscordSessionService::HandleSubsystemLogin);
		Subsystem->OnLogoutComplete.AddDynamic(this, &UMSFDiscordSessionService::HandleSubsystemLogout);
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Initialized"));
}

void UMSFDiscordSessionService::Shutdown()
{
	UnbindDiscordCallbacks();

	PendingDiscordInvites.Empty();
	PendingJoinSecret.Empty();
	InFlightJoinSecret.Empty();
	ActiveLobbyId = 0;
	ActiveSession = FMSFSessionInfo();

	Super::Shutdown();

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Shutdown"));
}

void UMSFDiscordSessionService::CreateSession(const FMSFCreateSessionOptions& Options)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: Discord client not available"));
		OnCreateSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available")));
		return;
	}

	CachedMaxPlayers = Options.MaxPublicConnections;

	FMSFUserId LocalUserId;
	if (const UMSFGameInstanceSubsystem* Subsystem = Cast<UMSFGameInstanceSubsystem>(GetOuter()))
	{
		LocalUserId = Subsystem->GetCurrentUser(EMSFServiceType::Discord).UserId;
	}
	const FString LobbySecret = MSFDiscordSession::MakeLobbySecret(LocalUserId);

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Creating lobby"));

	Discord->Client->CreateOrJoinLobby(
		LobbySecret,
		FDiscordClientCreateOrJoinLobbyCallback::CreateLambda(
			[WeakThis = TWeakObjectPtr<UMSFDiscordSessionService>(this), LobbySecret, SessionName = Options.SessionName](
				UDiscordClientResult* Result, FDiscordUniqueID LobbyId)
			{
				UMSFDiscordSessionService* This = WeakThis.Get();
				if (!This)
				{
					return;
				}

				if (!Result || !Result->Successful())
				{
					const FString Error = Result ? Result->Error() : TEXT("Unknown error");
					UE_LOG(LogMSFDiscord, Error,
					       TEXT("MSFDiscordSessionService: CreateOrJoinLobby failed: %s"), *Error);
					This->OnCreateSessionCompleteDelegate.Broadcast(
						FMSFSessionResult::MakeFail(EMSFServiceType::Discord, Error));
					return;
				}

				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Lobby created. Id=%llu"),
				       LobbyId.Value);
				This->SetActiveLobby(LobbyId.Value, SessionName, LobbySecret, true);

				FMSFSessionResult Res;
				Res.bWasSuccessful = true;
				Res.ServiceUsed = EMSFServiceType::Discord;
				Res.SessionSecret = LobbySecret;
				Res.SessionId = FString::Printf(TEXT("%llu"), LobbyId.Value);
				This->OnCreateSessionCompleteDelegate.Broadcast(Res);
			})
	);
}

void UMSFDiscordSessionService::StartSession(FName SessionName)
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Session '%s' started"),
	       *SessionName.ToString());

	FMSFSessionResult Res;
	Res.bWasSuccessful = true;
	Res.ServiceUsed = EMSFServiceType::Discord;
	OnStartSessionCompleteDelegate.Broadcast(Res);
}

void UMSFDiscordSessionService::EndSession(FName SessionName)
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Session '%s' ended"),
	       *SessionName.ToString());

	FMSFSessionResult Res;
	Res.bWasSuccessful = true;
	Res.ServiceUsed = EMSFServiceType::Discord;
	OnEndSessionCompleteDelegate.Broadcast(Res);
}

void UMSFDiscordSessionService::FindSessions(const FMSFFindSessionsOptions& Options)
{
	UE_LOG(LogMSFDiscord, Warning,
	       TEXT(
		       "MSFDiscordSessionService: FindSessions is not supported by Discord lobbies. Use invites or join secrets."
	       ));

	OnFindSessionsCompleteDelegate.Broadcast(FMSFFindSessionsResult::MakeFail(
		EMSFServiceType::Discord,TEXT("Discord lobbies cannot be searched. Use invites or join secrets instead.")));
}

void UMSFDiscordSessionService::JoinSession(const FMSFJoinSessionOptions& Options)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: Discord client not available"));
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available")));
		return;
	}

	if (Options.JoinSecret.IsEmpty())
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: JoinSecret is empty"));
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::Discord, TEXT("JoinSecret is empty")));
		return;
	}

	if (Options.JoinSecret == InFlightJoinSecret)
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Join for this lobby already in progress"));
		return;
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Joining lobby"));
	InFlightJoinSecret = Options.JoinSecret;

	Discord->Client->CreateOrJoinLobby(
		Options.JoinSecret,
		FDiscordClientCreateOrJoinLobbyCallback::CreateLambda(
			[WeakThis = TWeakObjectPtr<UMSFDiscordSessionService>(this), JoinSecret = Options.JoinSecret, SessionName = Options.SessionName](
				UDiscordClientResult* Result, FDiscordUniqueID LobbyId)
			{
				UMSFDiscordSessionService* This = WeakThis.Get();
				if (!This)
				{
					return;
				}

				This->InFlightJoinSecret.Empty();

				if (!Result || !Result->Successful())
				{
					const FString Error = Result ? Result->Error() : TEXT("Unknown error");
					UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: JoinSession failed: %s"), *Error);
					This->OnJoinSessionCompleteDelegate.Broadcast(
						FMSFSessionResult::MakeFail(EMSFServiceType::Discord, Error));
					return;
				}

				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Joined lobby. Id=%llu"),
				       LobbyId.Value);
				This->SetActiveLobby(LobbyId.Value, SessionName, JoinSecret, false);

				FMSFSessionResult Res;
				Res.bWasSuccessful = true;
				Res.ServiceUsed = EMSFServiceType::Discord;
				Res.HostUserId = This->ActiveSession.HostUserId;
				Res.SessionSecret = JoinSecret;
				Res.SessionId = FString::Printf(TEXT("%llu"), LobbyId.Value);
				This->OnJoinSessionCompleteDelegate.Broadcast(Res);
			})
	);
}

void UMSFDiscordSessionService::LeaveSession(FName SessionName)
{
	LeaveLobbyInternal(false);
}

void UMSFDiscordSessionService::DestroySession(FName SessionName)
{
	LeaveLobbyInternal(true);
}

void UMSFDiscordSessionService::SendInvite(FName SessionName, const FString& FriendUserId)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: Discord client not available for SendInvite"));
		OnSendInviteCompleteDelegate.Broadcast(
			FMSFInviteResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available")));
		return;
	}

	uint64 TargetId = 0;
	if (!MSFDiscordSession::ParseDiscordUserId(FriendUserId, TargetId))
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: Invalid FriendUserId '%s'"), *FriendUserId);
		OnSendInviteCompleteDelegate.Broadcast(
			FMSFInviteResult::MakeFail(EMSFServiceType::Discord, TEXT("Invalid Discord user id")));
		return;
	}

	FDiscordUniqueID TargetDiscordId;
	TargetDiscordId.Value = TargetId;

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Sending activity invite to %llu"), TargetId);

	Discord->Client->SendActivityInvite(
		TargetDiscordId,
		TEXT("Join my game!"),
		FDiscordClientSendActivityInviteCallback::CreateLambda(
			[WeakThis = TWeakObjectPtr<UMSFDiscordSessionService>(this), TargetId](UDiscordClientResult* Result)
			{
				UMSFDiscordSessionService* This = WeakThis.Get();
				if (!This)
				{
					return;
				}

				if (Result && Result->Successful())
				{
					UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Invite sent to %llu"), TargetId);
					FMSFInviteResult Res;
					Res.bWasSuccessful = true;
					Res.ServiceUsed = EMSFServiceType::Discord;
					This->OnSendInviteCompleteDelegate.Broadcast(Res);
				}
				else
				{
					const FString Error = Result ? Result->Error() : TEXT("Unknown error");
					UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: SendActivityInvite failed: %s"),
					       *Error);
					This->OnSendInviteCompleteDelegate.Broadcast(
						FMSFInviteResult::MakeFail(EMSFServiceType::Discord, Error));
				}
			})
	);
}

void UMSFDiscordSessionService::AcceptInvite(const FMSFSessionInvite& Invite)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: Discord client not available for AcceptInvite"));
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available")));
		return;
	}

	if (!PendingDiscordInvites.IsValidIndex(Invite.InviteHandle) || !PendingDiscordInvites[Invite.InviteHandle])
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: Invalid invite handle %d"), Invite.InviteHandle);
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::Discord, TEXT("Invalid invite handle")));
		return;
	}

	UDiscordActivityInvite* DiscordInvite = PendingDiscordInvites[Invite.InviteHandle];
	PendingDiscordInvites[Invite.InviteHandle] = nullptr;

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Accepting activity invite (handle=%d)"),
	       Invite.InviteHandle);

	Discord->Client->AcceptActivityInvite(
		DiscordInvite,
		FDiscordClientAcceptActivityInviteCallback::CreateLambda(
			[WeakThis = TWeakObjectPtr<UMSFDiscordSessionService>(this)](
				UDiscordClientResult* Result, FString JoinSecret)
			{
				UMSFDiscordSessionService* This = WeakThis.Get();
				if (!This)
				{
					return;
				}

				if (!Result || !Result->Successful())
				{
					const FString Error = Result ? Result->Error() : TEXT("Unknown error");
					UE_LOG(LogMSFDiscord, Error,
					       TEXT("MSFDiscordSessionService: AcceptActivityInvite failed: %s"), *Error);
					This->OnJoinSessionCompleteDelegate.Broadcast(
						FMSFSessionResult::MakeFail(EMSFServiceType::Discord, Error));
					return;
				}

				UE_LOG(LogMSFDiscord, Log,
				       TEXT("MSFDiscordSessionService: Invite accepted, joining lobby with secret"));

				FMSFJoinSessionOptions Options;
				Options.JoinSecret = JoinSecret;
				This->JoinSession(Options);
			})
	);
}

UDiscordLobbyHandle* UMSFDiscordSessionService::GetActiveLobby() const
{
	UMSFGameInstanceSubsystem* Subsystem = Cast<UMSFGameInstanceSubsystem>(GetOuter());
	const UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (ActiveLobbyId == 0 || !Subsystem || !Subsystem->IsLoggedIn(EMSFServiceType::Discord) || !Discord || !Discord->Client)
	{
		return nullptr;
	}

	FDiscordUniqueID LobbyId;
	LobbyId.Value = ActiveLobbyId;
	return Discord->Client->GetLobbyHandle(LobbyId);
}

bool UMSFDiscordSessionService::GetCurrentSession(FMSFSessionInfo& OutSession) const
{
	UDiscordLobbyHandle* Lobby = GetActiveLobby();
	if (!Lobby)
	{
		return false;
	}

	OutSession = ActiveSession;
	OutSession.CurrentPlayers = Lobby->LobbyMemberIds().Num();
	return true;
}

TArray<FMSFSessionMember> UMSFDiscordSessionService::GetSessionMembers() const
{
	TArray<FMSFSessionMember> Members;

	UDiscordLobbyHandle* Lobby = GetActiveLobby();
	if (!Lobby)
	{
		return Members;
	}

	const UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	for (const FDiscordUniqueID& MemberId : Lobby->LobbyMemberIds())
	{
		FMSFSessionMember& Member = Members.AddDefaulted_GetRef();
		Member.UserId = FMSFUserId(EMSFServiceType::Discord, FString::Printf(TEXT("%llu"), MemberId.Value));
		Member.DisplayName = MSFDiscordSession::GetUserDisplayName(Discord->Client, MemberId);
		Member.bIsHost = Member.UserId.InternalId == ActiveSession.HostUserId.InternalId;
	}

	return Members;
}

void UMSFDiscordSessionService::SetActiveLobby(uint64 LobbyId, FName SessionName, const FString& Secret,
	bool bCreatedByLocalPlayer)
{
	if (ActiveLobbyId == LobbyId)
	{
		return;
	}

	ActiveLobbyId = LobbyId;

	ActiveSession = FMSFSessionInfo();
	ActiveSession.ServiceUsed = EMSFServiceType::Discord;
	ActiveSession.SessionName = SessionName;
	ActiveSession.SessionId = FString::Printf(TEXT("%llu"), LobbyId);
	ActiveSession.SessionSecret = Secret;
	ActiveSession.HostUserId = MSFDiscordSession::GetHostFromSecret(Secret);

	if (bCreatedByLocalPlayer)
	{
		ActiveSession.bIsHost = true;
		ActiveSession.MaxPlayers = CachedMaxPlayers;
	}
}

void UMSFDiscordSessionService::OnDiscordActivityInvite(UDiscordActivityInvite* Invite)
{
	if (!Invite)
	{
		return;
	}

	const int32 Handle = PendingDiscordInvites.Add(Invite);

	FMSFSessionInvite MSFInvite;
	MSFInvite.ServiceUsed = EMSFServiceType::Discord;
	MSFInvite.SenderUserId = FString::Printf(TEXT("%llu"), Invite->SenderId().Value);
	const UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	MSFInvite.SenderDisplayName = MSFDiscordSession::GetUserDisplayName(
		Discord ? Discord->Client : nullptr, Invite->SenderId());
	MSFInvite.InviteHandle = Handle;

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Activity invite received from %s (handle=%d)"),
	       *MSFInvite.SenderUserId, Handle);

	OnSessionInviteReceivedDelegate.Broadcast(MSFInvite);
}

void UMSFDiscordSessionService::OnDiscordActivityJoin(FString Secret)
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: ActivityJoin fired"));

	bool bIsPlayerLoggedIn = false; 

	if (UMSFGameInstanceSubsystem* Subsystem = Cast<UMSFGameInstanceSubsystem>(GetOuter()))
	{
		bIsPlayerLoggedIn = Subsystem->IsLoggedIn(EMSFServiceType::Discord);
	}

	if (!bIsPlayerLoggedIn)
	{
		UE_LOG(LogMSFDiscord, Log,
			TEXT("MSFDiscordSessionService: Player is not logged in. Saving secret until after login."));
		PendingJoinSecret = Secret;
		return;
	}

	JoinLobbyWithSecret(Secret);
}

void UMSFDiscordSessionService::JoinLobbyWithSecret(const FString& Secret)
{
	FMSFJoinSessionOptions Options;
	Options.JoinSecret = Secret;

	if (OnJoinSessionRequestedDelegate.IsBound())
	{
		OnJoinSessionRequestedDelegate.Broadcast(Options);
	}
	else
	{
		JoinSession(Options);
	}
}

void UMSFDiscordSessionService::CheckAndProcessPendingInvite()
{
	if (!PendingJoinSecret.IsEmpty())
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Processing pending Discord join request"));
		const FString SecretToUse = PendingJoinSecret;

		PendingJoinSecret.Empty();

		JoinLobbyWithSecret(SecretToUse);
	}
}

void UMSFDiscordSessionService::LeaveLobbyInternal(bool bIsDestroy)
{
	const TCHAR* ActionName = bIsDestroy ? TEXT("destroy") : TEXT("leave");
	FOnMSFSessionComplete& Delegate = bIsDestroy ? OnDestroySessionCompleteDelegate : OnLeaveSessionCompleteDelegate;

	const UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		Delegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available")));
		return;
	}

	TArray<FDiscordUniqueID> LobbyIds = Discord->Client->GetLobbyIds();
	if (LobbyIds.IsEmpty())
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordSessionService: No active lobby to %s"), ActionName);
		Delegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::Discord, TEXT("No active lobby")));
		return;
	}

	FDiscordUniqueID LobbyId = LobbyIds[0];
	const uint64 TrackedLobby = ActiveLobbyId;
	for (const FDiscordUniqueID& Id : LobbyIds)
	{
		if (Id.Value == TrackedLobby)
		{
			LobbyId = Id;
			break;
		}
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: %s lobby %llu"), ActionName, LobbyId.Value);

	Discord->Client->LeaveLobby(
		LobbyId,
		FDiscordClientLeaveLobbyCallback::CreateLambda(
			[WeakThis = TWeakObjectPtr<UMSFDiscordSessionService>(this), bIsDestroy, ActionName, LeftLobby = LobbyId.
				Value](
				UDiscordClientResult* Result)
			{
				UMSFDiscordSessionService* This = WeakThis.Get();
				if (!This)
				{
					return;
				}

				const bool bSuccess = Result && Result->Successful();
				if (bSuccess)
				{
					UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Lobby %s successfully"),
					       ActionName);
					if (This->ActiveLobbyId == LeftLobby)
					{
						This->ActiveLobbyId = 0;
						This->ActiveSession = FMSFSessionInfo();
					}
				}
				else
				{
					UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: Failed to %s lobby: %s"),
					       ActionName, Result ? *Result->Error() : TEXT("Unknown error"));
				}

				FMSFSessionResult Res;
				Res.bWasSuccessful = bSuccess;
				Res.ServiceUsed = EMSFServiceType::Discord;
				if (!bSuccess)
				{
					Res.ErrorMessage = Result ? Result->Error() : TEXT("Unknown error");
				}

				FOnMSFSessionComplete& TargetDelegate = bIsDestroy
					                                        ? This->OnDestroySessionCompleteDelegate
					                                        : This->OnLeaveSessionCompleteDelegate;
				TargetDelegate.Broadcast(Res);
			})
	);
}

UMSFDiscordSessionService* UMSFDiscordSessionService::FindFromSibling(const UObject* SiblingService)
{
	const UObject* Owner = SiblingService ? SiblingService->GetOuter() : nullptr;
	if (!Owner)
	{
		return nullptr;
	}

	if (const UMSFDiscordSessionService* Self = Cast<UMSFDiscordSessionService>(SiblingService))
	{
		return const_cast<UMSFDiscordSessionService*>(Self);
	}

	TArray<UObject*> Siblings;
	GetObjectsWithOuter(Owner, Siblings, false);
	for (UObject* Object : Siblings)
	{
		if (UMSFDiscordSessionService* SessionService = Cast<UMSFDiscordSessionService>(Object))
		{
			return SessionService;
		}
	}
	return nullptr;
}

uint64 UMSFDiscordSessionService::GetActiveLobbyIdFromSibling(const UObject* SiblingService)
{
	const UMSFDiscordSessionService* SessionService = FindFromSibling(SiblingService);
	return SessionService ? SessionService->GetActiveLobbyId() : 0;
}

UDiscordLocalPlayerSubsystem* UMSFDiscordSessionService::GetDiscordSubsystem() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (const ULocalPlayer* LP = GameInstance->GetFirstGamePlayer())
			{
				return LP->GetSubsystem<UDiscordLocalPlayerSubsystem>();
			}
		}
	}
	return nullptr;
}

void UMSFDiscordSessionService::BindDiscordCallbacks()
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord) return;
	
	UnbindDiscordCallbacks();

	Discord->OnActivityInvite.AddDynamic(this, &UMSFDiscordSessionService::OnDiscordActivityInvite);
	Discord->OnActivityJoin.AddDynamic(this, &UMSFDiscordSessionService::OnDiscordActivityJoin);
	Discord->OnLobbyMemberAdded.AddDynamic(this, &UMSFDiscordSessionService::OnLobbyMemberAdded);
	Discord->OnLobbyMemberRemoved.AddDynamic(this, &UMSFDiscordSessionService::OnLobbyMemberRemoved);

#if !PLATFORM_ANDROID
	if (Discord->Client)
	{
		const int64 AppId = UDiscordPartnerSDKSettings::Get()->GetApplicationIdInt64();
		const FString ExecutablePath = FPlatformProcess::ExecutablePath();
		const bool bRegistered = Discord->Client->RegisterLaunchCommand(AppId, ExecutablePath);
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: RegisterLaunchCommand '%s' -> %s"),
			   *ExecutablePath, bRegistered ? TEXT("OK") : TEXT("FAILED"));
	}
#endif
}

void UMSFDiscordSessionService::UnbindDiscordCallbacks()
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord) return;

	Discord->OnActivityInvite.RemoveDynamic(this, &UMSFDiscordSessionService::OnDiscordActivityInvite);
	Discord->OnActivityJoin.RemoveDynamic(this, &UMSFDiscordSessionService::OnDiscordActivityJoin);
	Discord->OnLobbyMemberAdded.RemoveDynamic(this, &UMSFDiscordSessionService::OnLobbyMemberAdded);
	Discord->OnLobbyMemberRemoved.RemoveDynamic(this, &UMSFDiscordSessionService::OnLobbyMemberRemoved);
}

void UMSFDiscordSessionService::HandleSubsystemLogin(const FMSFLoginResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::Discord)
	{
		BindDiscordCallbacks();
		CheckAndProcessPendingInvite();
	}
}

void UMSFDiscordSessionService::HandleSubsystemLogout(const FMSFLogoutResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::Discord)
	{
		UnbindDiscordCallbacks();
	}
}

void UMSFDiscordSessionService::OnLobbyMemberAdded(FDiscordUniqueID LobbyId, FDiscordUniqueID UserId)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client) return;

	UDiscordLobbyHandle* Lobby = Discord->Client->GetLobbyHandle(LobbyId);
	if (!Lobby) return;

	const int32 MemberCount = Lobby->LobbyMemberIds().Num();
	OnLobbyMembersChangedDelegate.Broadcast(MemberCount, CachedMaxPlayers);
	OnSessionMemberChangedDelegate.Broadcast(
		FMSFUserId(EMSFServiceType::Discord, FString::Printf(TEXT("%llu"), UserId.Value)), true);
}

void UMSFDiscordSessionService::OnLobbyMemberRemoved(FDiscordUniqueID LobbyId, FDiscordUniqueID UserId)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client) return;

	UDiscordLobbyHandle* Lobby = Discord->Client->GetLobbyHandle(LobbyId);
	if (!Lobby) return;

	const int32 MemberCount = Lobby->LobbyMemberIds().Num();
	OnLobbyMembersChangedDelegate.Broadcast(MemberCount, CachedMaxPlayers);
	OnSessionMemberChangedDelegate.Broadcast(
		FMSFUserId(EMSFServiceType::Discord, FString::Printf(TEXT("%llu"), UserId.Value)), false);
}
