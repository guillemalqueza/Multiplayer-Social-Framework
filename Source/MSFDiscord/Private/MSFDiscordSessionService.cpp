// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFDiscordSessionService.h"

#include "DiscordPartnerSDKSettings.h"
#include "MSFGameInstanceSubsystem.h"
#include "MSFLog.h"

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
	const FString LobbySecret = FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens);

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Creating lobby"));

	Discord->Client->CreateOrJoinLobby(
		LobbySecret,
		FDiscordClientCreateOrJoinLobbyCallback::CreateLambda(
			[this, LobbySecret](UDiscordClientResult* Result, FDiscordUniqueID LobbyId)
			{
				if (!Result->Successful())
				{
					UE_LOG(LogMSFDiscord, Error,
					       TEXT("MSFDiscordSessionService: CreateOrJoinLobby failed: %s"), *Result->Error());
					OnCreateSessionCompleteDelegate.Broadcast(
						FMSFSessionResult::MakeFail(EMSFServiceType::Discord, Result->Error()));
					return;
				}

				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Lobby created. Id=%llu"),
				       LobbyId.Value);

				FMSFSessionResult Res;
				Res.bWasSuccessful = true;
				Res.ServiceUsed = EMSFServiceType::Discord;
				Res.SessionSecret = LobbySecret;
				OnCreateSessionCompleteDelegate.Broadcast(Res);
			})
	);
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

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Joining lobby"));

	Discord->Client->CreateOrJoinLobby(
		Options.JoinSecret,
		FDiscordClientCreateOrJoinLobbyCallback::CreateLambda(
			[this](UDiscordClientResult* Result, FDiscordUniqueID LobbyId)
			{
				if (!Result->Successful())
				{
					UE_LOG(LogMSFDiscord, Error,
					       TEXT("MSFDiscordSessionService: JoinSession failed: %s"), *Result->Error());
					OnJoinSessionCompleteDelegate.Broadcast(
						FMSFSessionResult::MakeFail(EMSFServiceType::Discord, Result->Error()));
					return;
				}

				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Joined lobby. Id=%llu"),
				       LobbyId.Value);

				FMSFSessionResult Res;
				Res.bWasSuccessful = true;
				Res.ServiceUsed = EMSFServiceType::Discord;
				OnJoinSessionCompleteDelegate.Broadcast(Res);
			})
	);
}

void UMSFDiscordSessionService::LeaveSession(FName SessionName)
{
	LeaveLobbyInternal(OnLeaveSessionCompleteDelegate, TEXT("leave"));
}

void UMSFDiscordSessionService::DestroySession(FName SessionName)
{
	LeaveLobbyInternal(OnDestroySessionCompleteDelegate, TEXT("destroy"));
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

	uint64 TargetId = FCString::Strtoui64(*FriendUserId, nullptr, 10);
	if (TargetId == 0)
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
		FDiscordClientSendActivityInviteCallback::CreateLambda([this, TargetId](UDiscordClientResult* Result)
		{
			if (Result->Successful())
			{
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Invite sent to %llu"), TargetId);
				FMSFInviteResult Res;
				Res.bWasSuccessful = true;
				Res.ServiceUsed = EMSFServiceType::Discord;
				OnSendInviteCompleteDelegate.Broadcast(Res);
			}
			else
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: SendActivityInvite failed: %s"),
				       *Result->Error());
				OnSendInviteCompleteDelegate.Broadcast(
					FMSFInviteResult::MakeFail(EMSFServiceType::Discord, Result->Error()));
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

	if (!PendingDiscordInvites.IsValidIndex(Invite.InviteHandle))
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordSessionService: Invalid invite handle %d"), Invite.InviteHandle);
		OnJoinSessionCompleteDelegate.Broadcast(
			FMSFSessionResult::MakeFail(EMSFServiceType::Discord, TEXT("Invalid invite handle")));
		return;
	}

	UDiscordActivityInvite* DiscordInvite = PendingDiscordInvites[Invite.InviteHandle];

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Accepting activity invite (handle=%d)"),
	       Invite.InviteHandle);

	Discord->Client->AcceptActivityInvite(
		DiscordInvite,
		FDiscordClientAcceptActivityInviteCallback::CreateLambda(
			[this](UDiscordClientResult* Result, FString JoinSecret)
			{
				if (!Result->Successful())
				{
					UE_LOG(LogMSFDiscord, Error,
					       TEXT("MSFDiscordSessionService: AcceptActivityInvite failed: %s"), *Result->Error());
					OnJoinSessionCompleteDelegate.Broadcast(
						FMSFSessionResult::MakeFail(EMSFServiceType::Discord, Result->Error()));
					return;
				}

				UE_LOG(LogMSFDiscord, Log,
				       TEXT("MSFDiscordSessionService: Invite accepted, joining lobby with secret"));

				UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
				if (!Discord || !Discord->Client)
				{
					OnJoinSessionCompleteDelegate.Broadcast(
						FMSFSessionResult::MakeFail(EMSFServiceType::Discord,
						                            TEXT("Discord client lost after AcceptActivityInvite")));
					return;
				}

				Discord->Client->CreateOrJoinLobby(
					JoinSecret,
					FDiscordClientCreateOrJoinLobbyCallback::CreateLambda(
						[this](UDiscordClientResult* LobbyResult, FDiscordUniqueID LobbyId)
						{
							if (!LobbyResult->Successful())
							{
								UE_LOG(LogMSFDiscord, Error,
								       TEXT("MSFDiscordSessionService: CreateOrJoinLobby after invite failed: %s"),
								       *LobbyResult->Error());
								OnJoinSessionCompleteDelegate.Broadcast(
									FMSFSessionResult::MakeFail(EMSFServiceType::Discord, LobbyResult->Error()));
								return;
							}

							UE_LOG(LogMSFDiscord, Log,
							       TEXT("MSFDiscordSessionService: Joined lobby via invite. Id=%llu"), LobbyId.Value);

							FMSFSessionResult Res;
							Res.bWasSuccessful = true;
							Res.ServiceUsed = EMSFServiceType::Discord;
							OnJoinSessionCompleteDelegate.Broadcast(Res);
						})
				);
			})
	);
}

void UMSFDiscordSessionService::OnDiscordActivityInvite(UDiscordActivityInvite* Invite)
{
	const int32 Handle = PendingDiscordInvites.Add(Invite);

	FMSFSessionInvite MSFInvite;
	MSFInvite.ServiceUsed = EMSFServiceType::Discord;
	MSFInvite.SenderUserId = FString::Printf(TEXT("%llu"), Invite->SenderId().Value);
	MSFInvite.InviteHandle = Handle;

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Activity invite received from %s (handle=%d)"),
	       *MSFInvite.SenderUserId, Handle);

	OnSessionInviteReceivedDelegate.Broadcast(MSFInvite);
}

void UMSFDiscordSessionService::OnDiscordActivityJoin(FString Secret)
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: ActivityJoin fired. Secret='%s'"), *Secret);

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

void UMSFDiscordSessionService::JoinLobbyWithSecret(FString Secret)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client) return;

	Discord->Client->CreateOrJoinLobby(
		Secret,
		FDiscordClientCreateOrJoinLobbyCallback::CreateLambda(
			[this](UDiscordClientResult* Result, FDiscordUniqueID LobbyId)
			{
				if (!Result->Successful())
				{
					UE_LOG(LogMSFDiscord, Error,
						TEXT("MSFDiscordSessionService: JoinSession failed: %s"), *Result->Error());
					return;
				}

				UE_LOG(LogMSFDiscord, Log,
					TEXT("MSFDiscordSessionService: Joined lobby successfully after login. Id=%llu"), LobbyId.Value);
			})
	);
}

void UMSFDiscordSessionService::CheckAndProcessPendingInvite()
{
	if (!PendingJoinSecret.IsEmpty())
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Processing pending Discord invite"));
		FString SecretToUse = PendingJoinSecret;

		PendingJoinSecret.Empty(); 
		
		JoinLobbyWithSecret(SecretToUse);
	}
}

void UMSFDiscordSessionService::LeaveLobbyInternal(FOnMSFSessionComplete& Delegate, const TCHAR* ActionName) const
{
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

	const FDiscordUniqueID LobbyId = LobbyIds[0];

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: %s lobby %llu"), ActionName, LobbyId.Value);

	Discord->Client->LeaveLobby(
		LobbyId,
		FDiscordClientLeaveLobbyCallback::CreateLambda(
			[this, &Delegate, ActionName](UDiscordClientResult* Result)
			{
				if (Result->Successful())
				{
					UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Lobby %s successfully"),
					       ActionName);
				}
				else
				{
					UE_LOG(LogMSFDiscord, Error,
					       TEXT("MSFDiscordSessionService: Failed to %s lobby: %s"), ActionName, *Result->Error());
				}

				FMSFSessionResult Res;
				Res.bWasSuccessful = Result->Successful();
				Res.ServiceUsed = EMSFServiceType::Discord;
				if (!Result->Successful())
					Res.ErrorMessage = Result->Error();

				Delegate.Broadcast(Res);
			})
	);
}

UDiscordLocalPlayerSubsystem* UMSFDiscordSessionService::GetDiscordSubsystem() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const ULocalPlayer* LP = World->GetGameInstance()->GetFirstGamePlayer())
		{
			return LP->GetSubsystem<UDiscordLocalPlayerSubsystem>();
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
}

void UMSFDiscordSessionService::OnLobbyMemberRemoved(FDiscordUniqueID LobbyId, FDiscordUniqueID UserId)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client) return;

	UDiscordLobbyHandle* Lobby = Discord->Client->GetLobbyHandle(LobbyId);
	if (!Lobby) return;

	const int32 MemberCount = Lobby->LobbyMemberIds().Num();
	OnLobbyMembersChangedDelegate.Broadcast(MemberCount, CachedMaxPlayers);
}
