// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MSFTypes.h"
#include "Services/Base/MSFChatServiceBase.h"
#include "MSFDiscordChatService.generated.h"

class UDiscordLocalPlayerSubsystem;
class UDiscordMessageHandle;
class UDiscordClientResult;

/**
 * 
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordChatService : public UMSFChatServiceBase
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
	virtual void OpenMessageInApp(const FString& MessageId) override;

	virtual void SetChatVisible(bool bIsVisible) override;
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
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;
	FMSFChatMessage ConvertDiscordMessageToMSF(UDiscordMessageHandle* DiscordMsg);

	UFUNCTION()
	void OnLobbyHistoryRetrieved(UDiscordClientResult* Result, const TArray<UDiscordMessageHandle*>& Messages);

	UFUNCTION()
	void OnDMHistoryRetrieved(UDiscordClientResult* Result, const TArray<UDiscordMessageHandle*>& Messages);

	UFUNCTION()
	void OnMessageEditComplete(UDiscordClientResult* Result);

	UFUNCTION()
	void OnMessageDeleteComplete(UDiscordClientResult* Result);

	UFUNCTION()
	void OnOpenMessageExternalComplete(UDiscordClientResult* Result);

	UFUNCTION()
	void OnProvisionalMergeRequired();
};
