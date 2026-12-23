// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFDiscordChatService.h"
#include "MSFDiscordSessionService.h"

#include "DiscordLocalPlayerSubsystem.h"
#include "MSFGameInstanceSubsystem.h"
#include "MSFLog.h"

void UMSFDiscordChatService::Initialize()
{
	if (UMSFGameInstanceSubsystem* Subsystem = Cast<UMSFGameInstanceSubsystem>(GetOuter()))
	{
		Subsystem->OnLoginComplete.AddDynamic(this, &UMSFDiscordChatService::HandleSubsystemLogin);
		Subsystem->OnLogoutComplete.AddDynamic(this, &UMSFDiscordChatService::HandleSubsystemLogout);
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Initialized"));
}

void UMSFDiscordChatService::HandleSubsystemLogin(const FMSFLoginResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::Discord)
	{
		BindDiscordEvents();
	}
}

void UMSFDiscordChatService::HandleSubsystemLogout(const FMSFLogoutResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::Discord)
	{
		UnbindDiscordEvents();
	}
}

void UMSFDiscordChatService::Shutdown()
{
	UnbindDiscordEvents();

	if (UMSFGameInstanceSubsystem* Subsystem = Cast<UMSFGameInstanceSubsystem>(GetOuter()))
	{
		Subsystem->OnLoginComplete.RemoveDynamic(this, &UMSFDiscordChatService::HandleSubsystemLogin);
		Subsystem->OnLogoutComplete.RemoveDynamic(this, &UMSFDiscordChatService::HandleSubsystemLogout);
	}

	Super::Shutdown();

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Shutdown"));
}

void UMSFDiscordChatService::BindDiscordEvents()
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		UnbindDiscordEvents();

		Discord->OnMessageCreated.AddDynamic(this, &UMSFDiscordChatService::OnDiscordMessageCreated);
		Discord->OnMessageUpdated.AddDynamic(this, &UMSFDiscordChatService::OnDiscordMessageUpdated);
		Discord->OnMessageDeleted.AddDynamic(this, &UMSFDiscordChatService::OnDiscordMessageDeleted);
	}
}

void UMSFDiscordChatService::UnbindDiscordEvents()
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		Discord->OnMessageCreated.RemoveDynamic(this, &UMSFDiscordChatService::OnDiscordMessageCreated);
		Discord->OnMessageUpdated.RemoveDynamic(this, &UMSFDiscordChatService::OnDiscordMessageUpdated);
		Discord->OnMessageDeleted.RemoveDynamic(this, &UMSFDiscordChatService::OnDiscordMessageDeleted);
	}
}

void UMSFDiscordChatService::SendDirectMessage(const FString& RecipientId, const FString& Message)
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		bool bSuccess = false;
		FDiscordUniqueID TargetId = FDiscordUniqueID::FromString(FMSFUserId::ToPlatformId(RecipientId), bSuccess);
		if (bSuccess && Discord->Client)
		{
			Discord->Client->SendUserMessage(TargetId, Message, FDiscordClientSendUserMessageCallbackDynamic());
			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Sending DM to %s"), *RecipientId);
		}
		else
		{
			UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordChatService: Failed to parse recipient ID: %s"), *RecipientId);
		}
	}
}

FString UMSFDiscordChatService::ResolveLobbyId(const FString& LobbyId) const
{
	if (LobbyId.IsEmpty())
	{
		const uint64 ActiveLobby = UMSFDiscordSessionService::GetActiveLobbyIdFromSibling(this);
		return ActiveLobby != 0 ? FString::Printf(TEXT("%llu"), ActiveLobby) : FString();
	}
	return FMSFUserId::ToPlatformId(LobbyId);
}

void UMSFDiscordChatService::SendLobbyMessage(const FString& LobbyId, const FString& Message)
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		bool bSuccess = false;
		FDiscordUniqueID TargetId = FDiscordUniqueID::FromString(ResolveLobbyId(LobbyId), bSuccess);
		if (bSuccess && Discord->Client)
		{
			Discord->Client->SendLobbyMessage(TargetId, Message, FDiscordClientSendUserMessageCallbackDynamic());
			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Sending Lobby Message to %s"), *LobbyId);
		}
		else
		{
			UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordChatService: Failed to parse lobby ID: %s"), *LobbyId);
		}
	}
}

void UMSFDiscordChatService::RequestLobbyHistory(const FString& LobbyId, int32 Limit)
{
	const FString PlatformId = ResolveLobbyId(LobbyId);
	bool bSuccess = false;
	const FDiscordUniqueID TargetId = FDiscordUniqueID::FromString(PlatformId, bSuccess);

	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!bSuccess || !Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordChatService: Cannot request lobby history for %s"), *LobbyId);
		OnHistoryReceivedDelegate.Broadcast(PlatformId, TArray<FMSFChatMessage>());
		return;
	}

	Discord->Client->GetLobbyMessagesWithLimit(TargetId, Limit,
		FDiscordClientGetLobbyMessagesCallback::CreateWeakLambda(this,
			[this, PlatformId](UDiscordClientResult* Result, const TArray<UDiscordMessageHandle*>& Messages)
			{
				BroadcastHistory(PlatformId, Result, Messages);
			}));
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Requesting lobby history for %s (limit: %d)"),
		*LobbyId, Limit);
}

void UMSFDiscordChatService::RequestDirectMessageHistory(const FString& RecipientId, int32 Limit)
{
	const FString PlatformId = FMSFUserId::ToPlatformId(RecipientId);
	bool bSuccess = false;
	const FDiscordUniqueID TargetId = FDiscordUniqueID::FromString(PlatformId, bSuccess);

	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!bSuccess || !Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordChatService: Cannot request DM history for %s"), *RecipientId);
		OnHistoryReceivedDelegate.Broadcast(PlatformId, TArray<FMSFChatMessage>());
		return;
	}

	Discord->Client->GetUserMessagesWithLimit(TargetId, Limit,
		FDiscordClientUserMessagesWithLimitCallback::CreateWeakLambda(this,
			[this, PlatformId](UDiscordClientResult* Result, const TArray<UDiscordMessageHandle*>& Messages)
			{
				BroadcastHistory(PlatformId, Result, Messages);
			}));
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Requesting DM history for %s (limit: %d)"),
		*RecipientId, Limit);
}

void UMSFDiscordChatService::EditMessage(const FString& RecipientId, const FString& MessageId,
	const FString& NewContent)
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		bool bSuccessRec = false;
		bool bSuccessMsg = false;
		FDiscordUniqueID TargetRecipient = FDiscordUniqueID::FromString(FMSFUserId::ToPlatformId(RecipientId), bSuccessRec);
		FDiscordUniqueID TargetMessage = FDiscordUniqueID::FromString(MessageId, bSuccessMsg);
        
		if (bSuccessRec && bSuccessMsg && Discord->Client)
		{
			FDiscordClientEditUserMessageCallbackDynamic Callback;
			Callback.BindDynamic(this, &UMSFDiscordChatService::OnMessageEditComplete);
            
			Discord->Client->EditUserMessage(TargetRecipient, TargetMessage, NewContent, Callback);
			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Editing message %s for recipient %s"),
				*MessageId, *RecipientId);
		}
	}
}

void UMSFDiscordChatService::DeleteMessage(const FString& RecipientId, const FString& MessageId)
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		bool bSuccessRec = false;
		bool bSuccessMsg = false;
		FDiscordUniqueID TargetRecipient = FDiscordUniqueID::FromString(FMSFUserId::ToPlatformId(RecipientId), bSuccessRec);
		FDiscordUniqueID TargetMessage = FDiscordUniqueID::FromString(MessageId, bSuccessMsg);
        
		if (bSuccessRec && bSuccessMsg && Discord->Client)
		{
			FDiscordClientDeleteUserMessageCallbackDynamic Callback;
			Callback.BindDynamic(this, &UMSFDiscordChatService::OnMessageDeleteComplete);
            
			Discord->Client->DeleteUserMessage(TargetRecipient, TargetMessage, Callback);
			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Deleting message %s for recipient %s"),
				*MessageId, *RecipientId);
		}
	}
}

void UMSFDiscordChatService::OpenMessageInApp(const FString& MessageId)
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		bool bSuccess = false;
		FDiscordUniqueID TargetMsgId = FDiscordUniqueID::FromString(MessageId, bSuccess);
        
		if (bSuccess && Discord->Client)
		{
			if (Discord->Client->CanOpenMessageInDiscord(TargetMsgId))
			{
				FDiscordClientProvisionalUserMergeRequiredCallbackDynamic MergeCallback;
				MergeCallback.BindDynamic(this, &UMSFDiscordChatService::OnProvisionalMergeRequired);

				FDiscordClientOpenMessageInDiscordCallbackDynamic OpenCallback;
				OpenCallback.BindDynamic(this, &UMSFDiscordChatService::OnOpenMessageExternalComplete);

				Discord->Client->OpenMessageInDiscord(TargetMsgId, MergeCallback, OpenCallback);

				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Opening message %s in Discord app"), *MessageId);
			}
			else
			{
				UE_LOG(LogMSFDiscord, Warning,
					TEXT("MSFDiscordChatService: Message %s cannot be opened in Discord"),
					*MessageId);
			}
		}
	}
}

void UMSFDiscordChatService::SetChatVisible(bool bIsVisible)
{
    if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
        if(Discord->Client)
        {
            Discord->Client->SetShowingChat(bIsVisible);
        	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Chat visibility set to %s"),
        		bIsVisible ? TEXT("true") : TEXT("false"));
        }
    }
}

UDiscordLocalPlayerSubsystem* UMSFDiscordChatService::GetDiscordSubsystem() const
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

FMSFChatMessage UMSFDiscordChatService::ConvertDiscordMessageToMSF(UDiscordMessageHandle* DiscordMsg)
{
    FMSFChatMessage OutMsg;
    if(!DiscordMsg) return OutMsg;

    OutMsg.MessageId = DiscordMsg->Id().ToString();
    OutMsg.SenderId = DiscordMsg->AuthorId().ToString();
	if (UDiscordUserHandle* Author = DiscordMsg->Author())
	{
		OutMsg.SenderName = Author->Username();
	}
    OutMsg.Content = DiscordMsg->Content();
    OutMsg.ChannelId = DiscordMsg->ChannelId().ToString();

    UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
    if (Discord && Discord->Client)
    {
        if (auto Channel = Discord->Client->GetChannelHandle(DiscordMsg->ChannelId()))
        {
            OutMsg.bIsLobbyMessage = (Channel->Type() != EDiscordChannelType::Dm);
        }
    }

    return OutMsg;
}

void UMSFDiscordChatService::BroadcastHistory(const FString& RequestedId, UDiscordClientResult* Result,
	const TArray<UDiscordMessageHandle*>& Messages)
{
	TArray<FMSFChatMessage> MSFMessages;

	if (Result && Result->Successful())
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Retrieved %d messages for %s"), Messages.Num(), *RequestedId);

		for (int32 i = Messages.Num() - 1; i >= 0; --i)
		{
			if (Messages[i])
			{
				MSFMessages.Add(ConvertDiscordMessageToMSF(Messages[i]));
			}
		}
	}
	else
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordChatService: Failed to retrieve history for %s: %s"),
			*RequestedId, Result ? *Result->Error() : TEXT("Unknown error"));
	}

	OnHistoryReceivedDelegate.Broadcast(RequestedId, MSFMessages);
}

void UMSFDiscordChatService::OnMessageEditComplete(class UDiscordClientResult* Result)
{
	if (Result && Result->Successful())
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Message edited successfully"));
	}
	else
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordChatService: Failed to edit message: %s"), *Result->Error());
	}
}

void UMSFDiscordChatService::OnMessageDeleteComplete(class UDiscordClientResult* Result)
{
	if (Result && Result->Successful())
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Message deleted successfully"));
	}
	else
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordChatService: Failed to delete message: %s"), *Result->Error());
	}
}

void UMSFDiscordChatService::OnOpenMessageExternalComplete(class UDiscordClientResult* Result)
{
	if (Result && Result->Successful())
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Message opened in Discord successfully"));
	}
	else
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordChatService: Failed to open message in Discord: %s"), *Result->Error());
	}
}

void UMSFDiscordChatService::OnProvisionalMergeRequired()
{
	UE_LOG(LogMSFDiscord, Warning,
		TEXT("MSFDiscordChatService: Provisional user merge required to open message in Discord"));
}

void UMSFDiscordChatService::OnDiscordMessageCreated(FDiscordUniqueID MessageId)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client)
	{
		if (auto MsgHandle = Discord->Client->GetMessageHandle(MessageId))
		{
			FMSFChatMessage MSFMsg = ConvertDiscordMessageToMSF(MsgHandle);
			OnMessageReceivedDelegate.Broadcast(MSFMsg);
		}
	}
}

void UMSFDiscordChatService::OnDiscordMessageUpdated(FDiscordUniqueID MessageId)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client)
	{
		if (auto MsgHandle = Discord->Client->GetMessageHandle(MessageId))
		{
			FMSFChatMessage MSFMsg = ConvertDiscordMessageToMSF(MsgHandle);
			OnMessageUpdatedDelegate.Broadcast(MSFMsg);
		}
	}
}

void UMSFDiscordChatService::OnDiscordMessageDeleted(FDiscordUniqueID MessageId, FDiscordUniqueID ChannelId)
{
	OnMessageDeletedDelegate.Broadcast(MessageId.ToString());
}
