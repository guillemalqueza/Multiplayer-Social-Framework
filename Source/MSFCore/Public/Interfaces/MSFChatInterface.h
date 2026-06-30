// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFChatInterface.h
 * @brief Interface for text chat and direct messaging services.
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MSFTypes.h"
#include "MSFChatInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFChatInterface : public UInterface
{
    GENERATED_BODY()
};

/// Delegate triggered when a new chat message is received.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageReceived, const FMSFChatMessage& /*Message*/);
/// Delegate triggered when an existing chat message is modified.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageUpdated, const FMSFChatMessage& /*Message*/);
/// Delegate triggered when a chat message is deleted.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageDeleted, const FString& /*MessageId*/);
/// Delegate triggered when chat history is retrieved.
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFChatHistoryReceived, const FString& /*ChannelOrLobbyId*/, const TArray<FMSFChatMessage>& /*Messages*/);

/**
 * @class IMSFChatInterface
 * @brief Interface for chat operations.
 */
class MSFCORE_API IMSFChatInterface
{
    GENERATED_BODY()

public:
	/**
	 * @brief Sends a direct message to a specific user.
	 * @param RecipientId The ID of the recipient.
	 * @param Message The text content to send.
	 */
	virtual void SendDirectMessage(const FString& RecipientId, const FString& Message) = 0;

	/**
	 * @brief Sends a message to a lobby or channel.
	 * @param LobbyId The ID of the lobby or channel.
	 * @param Message The text content to send.
	 */
	virtual void SendLobbyMessage(const FString& LobbyId, const FString& Message) = 0;

	/**
	 * @brief Requests the message history for a lobby.
	 * @param LobbyId The ID of the lobby.
	 * @param Limit Maximum number of messages to retrieve.
	 */
	virtual void RequestLobbyHistory(const FString& LobbyId, int32 Limit = 50) = 0;

	/**
	 * @brief Requests the direct message history with a user.
	 * @param RecipientId The ID of the user.
	 * @param Limit Maximum number of messages to retrieve.
	 */
	virtual void RequestDirectMessageHistory(const FString& RecipientId, int32 Limit = 50) = 0;

	/**
	 * @brief Edits an existing message.
	 * @param RecipientId The ID of the channel or recipient.
	 * @param MessageId The ID of the message to edit.
	 * @param NewContent The new text content.
	 */
	virtual void EditMessage(const FString& RecipientId, const FString& MessageId, const FString& NewContent) = 0;

	/**
	 * @brief Deletes an existing message.
	 * @param RecipientId The ID of the channel or recipient.
	 * @param MessageId The ID of the message to delete.
	 */
	virtual void DeleteMessage(const FString& RecipientId, const FString& MessageId) = 0;

	/**
	 * @brief Attempts to open a specific message in the native application.
	 * @param MessageId The ID of the message to open.
	 */
	virtual void OpenMessageInApp(const FString& MessageId) = 0;

	/**
	 * @brief Sets the visibility of the external chat overlay/window.
	 * @param bIsVisible True to show the chat, false to hide.
	 */
	virtual void SetChatVisible(bool bIsVisible) = 0;

	/// Gets the delegate triggered when a message is received.
	virtual FOnMSFChatMessageReceived& GetOnMessageReceivedDelegate() = 0;
	/// Gets the delegate triggered when a message is updated.
	virtual FOnMSFChatMessageUpdated& GetOnMessageUpdatedDelegate() = 0;
	/// Gets the delegate triggered when a message is deleted.
	virtual FOnMSFChatMessageDeleted& GetOnMessageDeletedDelegate() = 0;
	/// Gets the delegate triggered when chat history is received.
	virtual FOnMSFChatHistoryReceived& GetOnHistoryReceivedDelegate() = 0;
};
