// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFDiscordPresenceService.h"

#include "MSFLog.h"
#include "MSFDiscordSessionService.h"

void UMSFDiscordPresenceService::Initialize()
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordPresenceService: Initialized"));
}

void UMSFDiscordPresenceService::Shutdown()
{
	if (UDiscordLocalPlayerSubsystem* Discord = BoundDiscord.Get())
	{
		Discord->OnStatusChanged.RemoveDynamic(this, &UMSFDiscordPresenceService::OnDiscordStatusChanged);
	}
	BoundDiscord.Reset();
	bHasPresence = false;
	bReconnecting = false;

	Super::Shutdown();
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordPresenceService: Shutdown"));
}

void UMSFDiscordPresenceService::UpdatePresence(const FMSFPresenceOptions& Options)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordPresenceService: Discord client is not available."));
		OnUpdatePresenceCompleteDelegate.Broadcast(
			FMSFPresenceResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available.")));
		return;
	}

	BindStatusChanged(Discord);
	LastPresenceOptions = Options;
	bHasPresence = true;

	SendPresence(Options, true);
}

void UMSFDiscordPresenceService::BindStatusChanged(UDiscordLocalPlayerSubsystem* Discord)
{
	if (BoundDiscord.Get() == Discord)
	{
		return;
	}

	if (UDiscordLocalPlayerSubsystem* Previous = BoundDiscord.Get())
	{
		Previous->OnStatusChanged.RemoveDynamic(this, &UMSFDiscordPresenceService::OnDiscordStatusChanged);
	}
	Discord->OnStatusChanged.AddUniqueDynamic(this, &UMSFDiscordPresenceService::OnDiscordStatusChanged);
	BoundDiscord = Discord;
}

void UMSFDiscordPresenceService::OnDiscordStatusChanged(EDiscordClientStatus Status, EDiscordClientError Error,
                                                        int32 ErrorDetail)
{
	if (Status == EDiscordClientStatus::Disconnected)
	{
		bHasPresence = false;
	}

	if (Status != EDiscordClientStatus::Ready)
	{
		bReconnecting = true;
		return;
	}

	if (bReconnecting && bHasPresence)
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordPresenceService: Client reconnected, restoring Rich Presence"));
		SendPresence(LastPresenceOptions, false);
	}
	bReconnecting = false;
}

void UMSFDiscordPresenceService::SendPresence(const FMSFPresenceOptions& Options, bool bBroadcastResult)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		if (bBroadcastResult)
		{
			OnUpdatePresenceCompleteDelegate.Broadcast(
				FMSFPresenceResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available.")));
		}
		return;
	}

	UDiscordActivity* Activity = NewObject<UDiscordActivity>();
	Activity->Init();
	Activity->SetType(EDiscordActivityTypes::Playing);

	if (!Options.Details.IsEmpty())
	{
		Activity->SetDetails(Options.Details);
	}

	if (!Options.StatusText.IsEmpty())
	{
		Activity->SetState(Options.StatusText);
	}

	if (Options.PartyMaxSize > 0)
	{
		UDiscordActivityParty* Party = NewObject<UDiscordActivityParty>();
		Party->Init();
		const uint64 LobbyId = UMSFDiscordSessionService::GetActiveLobbyIdFromSibling(this);
		if (LobbyId == 0 && SoloPartyId.IsEmpty())
		{
			SoloPartyId = FString::Printf(TEXT("msf_solo_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		}
		Party->SetId(LobbyId != 0 ? FString::Printf(TEXT("msf_lobby_%llu"), LobbyId) : SoloPartyId);
		Party->SetCurrentSize(Options.PartyCurrentSize);
		Party->SetMaxSize(Options.PartyMaxSize);
		Party->SetPrivacy(EDiscordActivityPartyPrivacy::Public);
		Activity->SetParty(Party);
	}

	if (!Options.JoinSecret.IsEmpty())
	{
		UDiscordActivitySecrets* Secrets = NewObject<UDiscordActivitySecrets>();
		Secrets->Init();
		Secrets->SetJoin(Options.JoinSecret);
		Activity->SetSecrets(Secrets);

		Activity->SetSupportedPlatforms(EDiscordActivityGamePlatforms::Desktop);
	}

	UE_LOG(LogMSFDiscord, Log,
	       TEXT(
		       "MSFDiscordPresenceService: Updating Rich Presence: details=\"%s\" state=\"%s\" party=%d/%d joinSecret=%s"
	       ),
	       *Options.Details, *Options.StatusText,
	       Options.PartyCurrentSize, Options.PartyMaxSize,
	       Options.JoinSecret.IsEmpty() ? TEXT("(none)") : TEXT("set"));

	Discord->Client->UpdateRichPresence(
		Activity,
		FDiscordClientUpdateRichPresenceCallback::CreateWeakLambda(this, [this, bBroadcastResult](UDiscordClientResult* Result)
		{
			const bool bSuccess = Result && Result->Successful();
			const FString Error = Result ? Result->Error() : TEXT("Unknown error");
			if (bSuccess)
			{
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordPresenceService: Rich Presence updated successfully"));
			}
			else
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordPresenceService: Failed to update Rich Presence: %s"),
				       *Error);
			}

			if (!bBroadcastResult)
			{
				return;
			}

			if (bSuccess)
			{
				FMSFPresenceResult Res;
				Res.bWasSuccessful = true;
				Res.ServiceUsed = EMSFServiceType::Discord;
				OnUpdatePresenceCompleteDelegate.Broadcast(Res);
			}
			else
			{
				OnUpdatePresenceCompleteDelegate.Broadcast(FMSFPresenceResult::MakeFail(EMSFServiceType::Discord, Error));
			}
		})
	);
}

void UMSFDiscordPresenceService::ClearPresence()
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Warning,
		       TEXT("MSFDiscordPresenceService: Discord client is not available."));
		OnClearPresenceCompleteDelegate.Broadcast(
			FMSFPresenceResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available.")));
		return;
	}

	bHasPresence = false;

	UDiscordActivity* Activity = NewObject<UDiscordActivity>();
	Activity->Init();
	Activity->SetType(EDiscordActivityTypes::Playing);
	Activity->SetState(TEXT(""));

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordPresenceService: Clearing Rich Presence"));

	Discord->Client->UpdateRichPresence(
		Activity,
		FDiscordClientUpdateRichPresenceCallback::CreateWeakLambda(this, [this](UDiscordClientResult* Result)
		{
			if (Result->Successful())
			{
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordPresenceService: Rich Presence cleared successfully"));
				FMSFPresenceResult Res;
				Res.bWasSuccessful = true;
				Res.ServiceUsed = EMSFServiceType::Discord;
				OnClearPresenceCompleteDelegate.Broadcast(Res);
			}
			else
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordPresenceService: Failed to clear Rich Presence: %s"),
				       *Result->Error());
				OnClearPresenceCompleteDelegate.Broadcast(
					FMSFPresenceResult::MakeFail(EMSFServiceType::Discord, Result->Error()));
			}
		})
	);
}

UDiscordLocalPlayerSubsystem* UMSFDiscordPresenceService::GetDiscordSubsystem() const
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
