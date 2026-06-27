// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MSFTypes.h"
#include "Interfaces/MSFChatInterface.h"
#include "UObject/Object.h"
#include "MSFDiscordChatService.generated.h"

/**
 * 
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordChatService : public UObject, public IMSFChatInterface
{
	GENERATED_BODY()

public:
	//~ Begin IMSFChatInterface
	virtual void Initialize() override;
	virtual void Shutdown() override;

	virtual void SendDirectMessage(const FString& RecipientId, const FString& Message) override;
	virtual void SendLobbyMessage(const FString& LobbyId, const FString& Message) override;
	
	virtual void RequestLobbyHistory(const FString& LobbyId, int32 Limit = 50) override;
	virtual void RequestDirectMessageHistory(const FString& RecipientId, int32 Limit = 50) override;
	virtual void EditMessage(const FString& RecipientId, const FString& MessageId, const FString& NewContent) override;
	virtual void DeleteMessage(const FString& RecipientId, const FString& MessageId) override;
	virtual void OpenMessageInDiscordApp(const FString& MessageId) override;
	
	virtual void SetChatVisible(bool bIsVisible) override;

	virtual FOnMSFChatMessageReceived& GetOnMessageReceivedDelegate() override { return OnMessageReceived; }
	virtual FOnMSFChatMessageUpdated& GetOnMessageUpdatedDelegate() override { return OnMessageUpdated; }
	virtual FOnMSFChatMessageDeleted& GetOnMessageDeletedDelegate() override { return OnMessageDeleted; }
	virtual FOnMSFChatHistoryReceived& GetOnHistoryReceivedDelegate() override { return OnHistoryReceived; }
	//~ End IMSFChatInterface

protected:
	UFUNCTION()
	void OnDiscordMessageCreated(FDiscordUniqueID MessageId);

	UFUNCTION()
	void OnDiscordMessageUpdated(FDiscordUniqueID MessageId);

	UFUNCTION()
	void OnDiscordMessageDeleted(FDiscordUniqueID MessageId, FDiscordUniqueID ChannelId);

private:
	void BindDiscordEvents();
	void UnbindDiscordEvents();
	class UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;
	FMSFChatMessage ConvertDiscordMessageToMSF(class UDiscordMessageHandle* DiscordMsg);

	UFUNCTION()
	void OnLobbyHistoryRetrieved(class UDiscordClientResult* Result, const TArray<class UDiscordMessageHandle*>& Messages);

	UFUNCTION()
	void OnDMHistoryRetrieved(class UDiscordClientResult* Result, const TArray<class UDiscordMessageHandle*>& Messages);

	UFUNCTION()
	void OnMessageEditComplete(class UDiscordClientResult* Result);

	UFUNCTION()
	void OnMessageDeleteComplete(class UDiscordClientResult* Result);

	UFUNCTION()
	void OnOpenMessageExternalComplete(class UDiscordClientResult* Result);
    
	UFUNCTION()
	void OnProvisionalMergeRequired();

	FOnMSFChatMessageReceived OnMessageReceived;
	FOnMSFChatMessageUpdated OnMessageUpdated;
	FOnMSFChatMessageDeleted OnMessageDeleted;
	FOnMSFChatHistoryReceived OnHistoryReceived;
};
