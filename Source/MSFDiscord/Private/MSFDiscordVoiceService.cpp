// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFDiscordVoiceService.h"
 
#include "MSFLog.h"
 
void UMSFDiscordVoiceService::Initialize()
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Initialized"));
}
 
void UMSFDiscordVoiceService::Shutdown()
{
	if (bIsInVoice)
	{
		UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
		if (Discord && Discord->Client && ActiveLobbyId.Value != 0)
		{
			Discord->Client->EndCall(
				ActiveLobbyId,
				FDiscordClientEndCallCallback::CreateLambda([]()
				{
					UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Call ended on shutdown"));
				})
			);
		}
	}
 
	bIsInVoice = false;
	bIsMuted = false;
	bIsDeafened = false;
	ActiveLobbyId.Value = 0;
 
	IMSFVoiceInterface::Shutdown();
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Shutdown"));
}
 
UDiscordLocalPlayerSubsystem* UMSFDiscordVoiceService::GetDiscordSubsystem() const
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
 
void UMSFDiscordVoiceService::JoinVoice(const FMSFVoiceOptions& Options)
{
	if (bIsInVoice)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Already in voice"));
		FMSFVoiceResult Result;
		Result.bWasSuccessful = true;
		Result.ServiceUsed = EMSFServiceType::Discord;
		OnJoinVoiceCompleteDelegate.Broadcast(Result);
		return;
	}
 
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: Discord client not available"));
		OnJoinVoiceCompleteDelegate.Broadcast(
			FMSFVoiceResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available.")));
		return;
	}

	TArray<FDiscordUniqueID> LobbyIds = Discord->Client->GetLobbyIds();
	if (LobbyIds.IsEmpty())
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: No active lobby to join voice"));
		OnJoinVoiceCompleteDelegate.Broadcast(
			FMSFVoiceResult::MakeFail(EMSFServiceType::Discord,
				TEXT("No active Discord lobby. Create or join a lobby before joining voice.")));
		return;
	}
 
	ActiveLobbyId = LobbyIds[0];
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Starting call in lobby %llu"),
		ActiveLobbyId.Value);
 
	UDiscordCall* Call = Discord->Client->StartCall(ActiveLobbyId);
	if (!Call)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: StartCall returned null for lobby %llu"),
			ActiveLobbyId.Value);
		OnJoinVoiceCompleteDelegate.Broadcast(
			FMSFVoiceResult::MakeFail(EMSFServiceType::Discord, TEXT("StartCall failed.")));
		return;
	}
 
	if (Options.bMuted)
	{
		Call->SetSelfMute(true);
		bIsMuted = true;
	}
 
	if (Options.bDeafened)
	{
		Call->SetSelfDeaf(true);
		bIsDeafened = true;
	}
 
	bIsInVoice = true;
 
	FMSFVoiceResult Result;
	Result.bWasSuccessful = true;
	Result.ServiceUsed = EMSFServiceType::Discord;
	OnJoinVoiceCompleteDelegate.Broadcast(Result);
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Joined voice successfully in lobby %llu"),
		ActiveLobbyId.Value);
}
 
void UMSFDiscordVoiceService::LeaveVoice(FName SessionName)
{
	if (!bIsInVoice)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Not in voice"));
		FMSFVoiceResult Result;
		Result.bWasSuccessful = true;
		Result.ServiceUsed = EMSFServiceType::Discord;
		OnLeaveVoiceCompleteDelegate.Broadcast(Result);
		return;
	}
 
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: Discord client not available"));
		OnLeaveVoiceCompleteDelegate.Broadcast(
			FMSFVoiceResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available.")));
		return;
	}
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Ending call in lobby %llu"),
		ActiveLobbyId.Value);
 
	TWeakObjectPtr<UMSFDiscordVoiceService> WeakThis(this);
	Discord->Client->EndCall(
		ActiveLobbyId,
		FDiscordClientEndCallCallback::CreateLambda([WeakThis]()
		{
			if (!WeakThis.IsValid()) return;

			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Left voice successfully"));
			WeakThis->bIsInVoice = false;
			WeakThis->bIsMuted = false;
			WeakThis->bIsDeafened = false;
			WeakThis->ActiveLobbyId.Value = 0;

			FMSFVoiceResult VoiceResult;
			VoiceResult.bWasSuccessful = true;
			VoiceResult.ServiceUsed = EMSFServiceType::Discord;
			WeakThis->OnLeaveVoiceCompleteDelegate.Broadcast(VoiceResult);
		})
	);
}
 
void UMSFDiscordVoiceService::SetMuted(bool bNewMuted)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for SetMuted"));
		return;
	}
 
	Discord->Client->SetSelfMuteAll(bNewMuted);
	bIsMuted = bNewMuted;
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Mute set to %s"),
		bNewMuted ? TEXT("true") : TEXT("false"));
}
 
void UMSFDiscordVoiceService::SetDeafened(bool bNewDeafened)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for SetDeafened"));
		return;
	}
 
	Discord->Client->SetSelfDeafAll(bNewDeafened);
	bIsDeafened = bNewDeafened;
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Deafened set to %s"),
		bNewDeafened ? TEXT("true") : TEXT("false"));
}
