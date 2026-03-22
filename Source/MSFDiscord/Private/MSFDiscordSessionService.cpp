// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFDiscordSessionService.h"

#include "MSFLog.h"

void UMSFDiscordSessionService::Initialize()
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordSessionService: Initialized"));
}

void UMSFDiscordSessionService::Shutdown()
{
	IMSFSessionInterface::Shutdown();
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
			[this, JoinSecret = Options.JoinSecret](UDiscordClientResult* Result, FDiscordUniqueID LobbyId)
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
