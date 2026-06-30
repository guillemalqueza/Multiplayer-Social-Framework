// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFChatServiceBase.h
 * @brief Base implementation for chat services.
 */

#pragma once

#include "CoreMinimal.h"
#include "MSFServiceBase.h"
#include "Interfaces/MSFChatInterface.h"
#include "UObject/Object.h"
#include "MSFChatServiceBase.generated.h"

/**
 * @class UMSFChatServiceBase
 * @brief Abstract base implementation for chat and direct messaging services.
 */
UCLASS(Abstract, NotBlueprintable)
class MSFCORE_API UMSFChatServiceBase : public UMSFServiceBase, public IMSFChatInterface
{
	GENERATED_BODY()

public:
	//~ Begin IMSFChatInterface
	virtual void Initialize() override PURE_VIRTUAL(UMSFChatServiceBase::Initialize, );
	virtual void Shutdown() override;
	
	virtual void SendDirectMessage(const FString& RecipientId, const FString& Message) override PURE_VIRTUAL(UMSFChatServiceBase::SendDirectMessage, );
	virtual void SendLobbyMessage(const FString& LobbyId, const FString& Message) override PURE_VIRTUAL(UMSFChatServiceBase::SendLobbyMessage, );
	virtual void RequestLobbyHistory(const FString& LobbyId, int32 Limit = 50) override PURE_VIRTUAL(UMSFChatServiceBase::RequestLobbyHistory, );
	virtual void RequestDirectMessageHistory(const FString& RecipientId, int32 Limit = 50) override PURE_VIRTUAL(UMSFChatServiceBase::RequestDirectMessageHistory, );
	virtual void EditMessage(const FString& RecipientId, const FString& MessageId, const FString& NewContent) override PURE_VIRTUAL(UMSFChatServiceBase::EditMessage, );
	virtual void DeleteMessage(const FString& RecipientId, const FString& MessageId) override PURE_VIRTUAL(UMSFChatServiceBase::DeleteMessage, );
	virtual void OpenMessageInApp(const FString& MessageId) override PURE_VIRTUAL(UMSFChatServiceBase::OpenMessageInApp, );
	virtual void SetChatVisible(bool bIsVisible) override PURE_VIRTUAL(UMSFChatServiceBase::SetChatVisible, );

	virtual FOnMSFChatMessageReceived& GetOnMessageReceivedDelegate() override { return OnMessageReceivedDelegate; }
	virtual FOnMSFChatMessageUpdated& GetOnMessageUpdatedDelegate() override { return OnMessageUpdatedDelegate; }
	virtual FOnMSFChatMessageDeleted& GetOnMessageDeletedDelegate() override { return OnMessageDeletedDelegate; }
	virtual FOnMSFChatHistoryReceived& GetOnHistoryReceivedDelegate() override { return OnHistoryReceivedDelegate; }
	//~ End IMSFChatInterface

protected:

	/// Delegate triggered when a new chat message is received.
	FOnMSFChatMessageReceived OnMessageReceivedDelegate;

	/// Delegate triggered when a chat message is updated.
	FOnMSFChatMessageUpdated OnMessageUpdatedDelegate;

	/// Delegate triggered when a chat message is deleted.
	FOnMSFChatMessageDeleted OnMessageDeletedDelegate;

	/// Delegate triggered when chat history is retrieved.
	FOnMSFChatHistoryReceived OnHistoryReceivedDelegate;
};
