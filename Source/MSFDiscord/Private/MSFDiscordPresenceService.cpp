// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFDiscordPresenceService.h"

#include "MSFLog.h"

void UMSFDiscordPresenceService::Initialize()
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordPresenceService: Initialized"));
}

void UMSFDiscordPresenceService::Shutdown()
{
	IMSFPresenceInterface::Shutdown();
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
		Party->SetId(TEXT("msf_party"));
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
		FDiscordClientUpdateRichPresenceCallback::CreateLambda([this](UDiscordClientResult* Result)
		{
			if (Result->Successful())
			{
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordPresenceService: Rich Presence updated successfully"));
				FMSFPresenceResult Res;
				Res.bWasSuccessful = true;
				Res.ServiceUsed = EMSFServiceType::Discord;
				OnUpdatePresenceCompleteDelegate.Broadcast(Res);
			}
			else
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordPresenceService: Failed to update Rich Presence: %s"),
				       *Result->Error());
				OnUpdatePresenceCompleteDelegate.Broadcast(
					FMSFPresenceResult::MakeFail(EMSFServiceType::Discord, Result->Error()));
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

	UDiscordActivity* Activity = NewObject<UDiscordActivity>();
	Activity->Init();
	Activity->SetType(EDiscordActivityTypes::Playing);
	Activity->SetState(TEXT(""));

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordPresenceService: Clearing Rich Presence"));

	Discord->Client->UpdateRichPresence(
		Activity,
		FDiscordClientUpdateRichPresenceCallback::CreateLambda([this](UDiscordClientResult* Result)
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
		if (const ULocalPlayer* LP = World->GetGameInstance()->GetFirstGamePlayer())
		{
			return LP->GetSubsystem<UDiscordLocalPlayerSubsystem>();
		}
	}
	return nullptr;
}
