// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFDiscordChatService.h
 * @brief Discord implementation of the MSF Chat service.
 */

#pragma once

#include "CoreMinimal.h"
#include "MSFTypes.h"
#include "Services/Base/MSFChatServiceBase.h"
#include "MSFDiscordChatService.generated.h"

class UDiscordLocalPlayerSubsystem;
class UDiscordMessageHandle;
class UDiscordClientResult;

/**
 * @class UMSFDiscordChatService
 * @brief Handles text chat and direct messaging using the Discord Social SDK.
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
	/// Callback triggered when a new Discord message is created.
	UFUNCTION()
	void OnDiscordMessageCreated(FDiscordUniqueID MessageId);

	/// Callback triggered when a Discord message is updated.
	UFUNCTION()
	void OnDiscordMessageUpdated(FDiscordUniqueID MessageId);

	/// Callback triggered when a Discord message is deleted.
	UFUNCTION()
	void OnDiscordMessageDeleted(FDiscordUniqueID MessageId, FDiscordUniqueID ChannelId);

private:
	/// Binds the Discord SDK message events.
	void BindDiscordEvents();

	/// Unbinds the Discord SDK message events.
	void UnbindDiscordEvents();

	/// Retrieves the Discord local player subsystem.
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	/// Returns the Discord lobby ID to use: the given one without prefix, or the active lobby if it is empty.
	FString ResolveLobbyId(const FString& LobbyId) const;

	/// Converts a Discord message handle to the standardized MSF format.
	FMSFChatMessage ConvertDiscordMessageToMSF(UDiscordMessageHandle* DiscordMsg);

	/// Callback triggered when editing a message completes.
	UFUNCTION()
	void OnMessageEditComplete(UDiscordClientResult* Result);

	/// Callback triggered when deleting a message completes.
	UFUNCTION()
	void OnMessageDeleteComplete(UDiscordClientResult* Result);

	/// Callback triggered when opening a message externally completes.
	UFUNCTION()
	void OnOpenMessageExternalComplete(UDiscordClientResult* Result);

	/// Callback triggered when a provisional merge is required.
	UFUNCTION()
	void OnProvisionalMergeRequired();

	/// Converts and broadcasts a history result; always broadcasts, even when it is empty or failed.
	void BroadcastHistory(const FString& RequestedId, UDiscordClientResult* Result, const TArray<UDiscordMessageHandle*>& Messages);

	/// Binds Discord chat events once the Discord login completes.
	UFUNCTION()
	void HandleSubsystemLogin(const FMSFLoginResult& Result);

	/// Unbinds Discord chat events after a Discord logout.
	UFUNCTION()
	void HandleSubsystemLogout(const FMSFLogoutResult& Result);
};
