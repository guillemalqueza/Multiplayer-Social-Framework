// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MSFChatInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFChatInterface : public UInterface
{
    GENERATED_BODY()
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageReceived, const FMSFChatMessage& /*Message*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageUpdated, const FMSFChatMessage& /*Message*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageDeleted, const FString& /*MessageId*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFChatHistoryReceived, const FString& /*ChannelOrLobbyId*/, const TArray<FMSFChatMessage>& /*Messages*/);

class MSFCORE_API IMSFChatInterface
{
    GENERATED_BODY()

public:
    virtual void Initialize() = 0;
    virtual void Shutdown() {}
    
    virtual void SendDirectMessage(const FString& RecipientId, const FString& Message) = 0;
    virtual void SendLobbyMessage(const FString& LobbyId, const FString& Message) = 0;

    virtual void RequestLobbyHistory(const FString& LobbyId, int32 Limit = 50) = 0;
    virtual void RequestDirectMessageHistory(const FString& RecipientId, int32 Limit = 50) = 0;
    virtual void EditMessage(const FString& RecipientId, const FString& MessageId, const FString& NewContent) = 0;
    virtual void DeleteMessage(const FString& RecipientId, const FString& MessageId) = 0;
    virtual void OpenMessageInDiscordApp(const FString& MessageId) = 0;

    virtual void SetChatVisible(bool bIsVisible) = 0;

    virtual FOnMSFChatMessageReceived& GetOnMessageReceivedDelegate() = 0;
    virtual FOnMSFChatMessageUpdated& GetOnMessageUpdatedDelegate() = 0;
    virtual FOnMSFChatMessageDeleted& GetOnMessageDeletedDelegate() = 0;

    virtual FOnMSFChatHistoryReceived& GetOnHistoryReceivedDelegate() = 0;
};
