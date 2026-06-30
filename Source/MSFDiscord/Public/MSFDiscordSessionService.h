// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFDiscordSessionService.h
 * @brief Discord implementation of the MSF Session service.
 */

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "Services/Base/MSFSessionServiceBase.h"
#include "MSFDiscordSessionService.generated.h"

/**
 * @class UMSFDiscordSessionService
 * @brief Handles matchmaking and lobbies using the Discord Social SDK.
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordSessionService : public UMSFSessionServiceBase
{
	GENERATED_BODY()

public:
	//~ Begin IMSFSessionInterface
	virtual void Initialize() override;
	virtual void Shutdown() override;

	virtual void CreateSession(const FMSFCreateSessionOptions& Options) override;
	virtual void DestroySession(FName SessionName) override;
	virtual void JoinSession(const FMSFJoinSessionOptions& Options) override;
	virtual void LeaveSession(FName SessionName) override;

	virtual void SendInvite(FName SessionName, const FString& FriendUserId) override;
	virtual void AcceptInvite(const FMSFSessionInvite& Invite) override;
	//~ End IMSFSessionInterface

	/**
	 * @brief Binds Discord-specific session callbacks.
	 */
	void BindDiscordCallbacks();

	/**
	 * @brief Unbinds Discord-specific session callbacks.
	 */
	void UnbindDiscordCallbacks();

private:
	/// Retrieves the Discord local player subsystem.
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	/// Internal helper to leave or destroy the current Discord lobby.
	void LeaveLobbyInternal(FOnMSFSessionComplete& Delegate, const TCHAR* ActionName) const;

	/// Callback triggered when a Discord activity invite is received.
	UFUNCTION()
	void OnDiscordActivityInvite(UDiscordActivityInvite* Invite);

	/// Callback triggered when the user attempts to join a Discord activity.
	UFUNCTION()
	void OnDiscordActivityJoin(FString Secret);

	/// Helper to join a lobby using its secret key.
	void JoinLobbyWithSecret(FString Secret);

	/// Checks and processes any pending Discord invites.
	void CheckAndProcessPendingInvite();

	/// Callback triggered when a member joins the Discord lobby.
	UFUNCTION()
	void OnLobbyMemberAdded(FDiscordUniqueID LobbyId, FDiscordUniqueID UserId);

	/// Callback triggered when a member leaves the Discord lobby.
	UFUNCTION()
	void OnLobbyMemberRemoved(FDiscordUniqueID LobbyId, FDiscordUniqueID UserId);
	
	/// Helper to handle actions upon subsystem login.
	UFUNCTION()
	void HandleSubsystemLogin(const FMSFLoginResult& Result);

	/// Helper to handle actions upon subsystem logout.
	UFUNCTION()
	void HandleSubsystemLogout(const FMSFLogoutResult& Result);

	/// List of received invites pending action.
	UPROPERTY()
	TArray<TObjectPtr<UDiscordActivityInvite>> PendingDiscordInvites;

	/// The secret string for a pending join request.
	FString PendingJoinSecret;

	/// Cached maximum capacity of the active session.
	int32 CachedMaxPlayers = 4;
};
