// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFDiscordChatService.h"

#include "DiscordLocalPlayerSubsystem.h"
#include "MSFLog.h"

void UMSFDiscordChatService::Initialize()
{
	BindDiscordEvents();

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Initialized"));
}

void UMSFDiscordChatService::Shutdown()
{
	UnbindDiscordEvents();

	Super::Shutdown();

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Shutdown"));
}

void UMSFDiscordChatService::BindDiscordEvents()
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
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
		FDiscordUniqueID TargetId = FDiscordUniqueID::FromString(RecipientId, bSuccess);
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

void UMSFDiscordChatService::SendLobbyMessage(const FString& LobbyId, const FString& Message)
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		bool bSuccess = false;
		FDiscordUniqueID TargetId = FDiscordUniqueID::FromString(LobbyId, bSuccess);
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
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		bool bSuccess = false;
		FDiscordUniqueID TargetId = FDiscordUniqueID::FromString(LobbyId, bSuccess);
		if (bSuccess && Discord->Client)
		{
			FDiscordClientGetLobbyMessagesCallbackDynamic Callback;
			Callback.BindDynamic(this, &UMSFDiscordChatService::OnLobbyHistoryRetrieved);
            
			Discord->Client->GetLobbyMessagesWithLimit(TargetId, Limit, Callback);
			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Requesting lobby history for %s (limit: %d)"),
				*LobbyId, Limit);
		}
	}
}

void UMSFDiscordChatService::RequestDirectMessageHistory(const FString& RecipientId, int32 Limit)
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		bool bSuccess = false;
		FDiscordUniqueID TargetId = FDiscordUniqueID::FromString(RecipientId, bSuccess);
		if (bSuccess && Discord->Client)
		{
			FDiscordClientUserMessagesWithLimitCallbackDynamic Callback;
			Callback.BindDynamic(this, &UMSFDiscordChatService::OnDMHistoryRetrieved);
            
			Discord->Client->GetUserMessagesWithLimit(TargetId, Limit, Callback);
			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Requesting DM history for %s (limit: %d)"),
				*RecipientId, Limit);
		}
	}
}

void UMSFDiscordChatService::EditMessage(const FString& RecipientId, const FString& MessageId,
	const FString& NewContent)
{
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
	{
		bool bSuccessRec = false;
		bool bSuccessMsg = false;
		FDiscordUniqueID TargetRecipient = FDiscordUniqueID::FromString(RecipientId, bSuccessRec);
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
		FDiscordUniqueID TargetRecipient = FDiscordUniqueID::FromString(RecipientId, bSuccessRec);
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
		if (const ULocalPlayer* LP = World->GetGameInstance()->GetFirstGamePlayer())
		{
			return LP->GetSubsystem<UDiscordLocalPlayerSubsystem>();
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
	OutMsg.SenderName = DiscordMsg->Author()->Username();
    OutMsg.Content = DiscordMsg->Content();
    OutMsg.ChannelId = DiscordMsg->ChannelId().ToString();

    if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
    {
        if (auto Channel = Discord->Client->GetChannelHandle(DiscordMsg->ChannelId()))
        {
            OutMsg.bIsLobbyMessage = (Channel->Type() != EDiscordChannelType::Dm);
        }
    }

    return OutMsg;
}

void UMSFDiscordChatService::OnLobbyHistoryRetrieved(class UDiscordClientResult* Result,
	const TArray<class UDiscordMessageHandle*>& Messages)
{
	if (Result && Result->Successful() && Messages.Num() > 0)
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Retrieved %d lobby messages"), Messages.Num());

		TArray<FMSFChatMessage> MSFMessages;
		FString TargetChannelId = Messages[0]->ChannelId().ToString();

		for (int32 i = Messages.Num() - 1; i >= 0; --i)
		{
			MSFMessages.Add(ConvertDiscordMessageToMSF(Messages[i]));
		}

		OnHistoryReceivedDelegate.Broadcast(TargetChannelId, MSFMessages);
	}
}

void UMSFDiscordChatService::OnDMHistoryRetrieved(class UDiscordClientResult* Result,
	const TArray<class UDiscordMessageHandle*>& Messages)
{
	if (Result && Result->Successful() && Messages.Num() > 0)
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordChatService: Retrieved %d DM messages"), Messages.Num());

		TArray<FMSFChatMessage> MSFMessages;
		FString TargetChannelId = Messages[0]->ChannelId().ToString();

		for (int32 i = Messages.Num() - 1; i >= 0; --i)
		{
			MSFMessages.Add(ConvertDiscordMessageToMSF(Messages[i]));
		}

		OnHistoryReceivedDelegate.Broadcast(TargetChannelId, MSFMessages);
	}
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
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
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
	if (UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem())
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
