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
	virtual void StartSession(FName SessionName) override;
	virtual void EndSession(FName SessionName) override;
	virtual void DestroySession(FName SessionName) override;
	virtual void FindSessions(const FMSFFindSessionsOptions& Options) override;
	virtual void JoinSession(const FMSFJoinSessionOptions& Options) override;
	virtual void LeaveSession(FName SessionName) override;

	virtual void SendInvite(FName SessionName, const FString& FriendUserId) override;
	virtual void AcceptInvite(const FMSFSessionInvite& Invite) override;

	virtual bool GetCurrentSession(FMSFSessionInfo& OutSession) const override;
	virtual TArray<FMSFSessionMember> GetSessionMembers() const override;
	//~ End IMSFSessionInterface

	/**
	 * @brief Binds Discord-specific session callbacks.
	 */
	void BindDiscordCallbacks();

	/**
	 * @brief Unbinds Discord-specific session callbacks.
	 */
	void UnbindDiscordCallbacks();

	/**
	 * @brief Returns the Discord lobby this service created or joined.
	 * @return The lobby ID, or 0 if the player is not in a lobby.
	 */
	uint64 GetActiveLobbyId() const { return ActiveLobbyId; }

	/**
	 * @brief Finds the Discord session service created by the same MSF subsystem as another service.
	 * Lets the voice, chat and presence services use the lobby of the session service.
	 * @param SiblingService Any MSF service.
	 * @return The session service, or nullptr if there is none.
	 */
	static UMSFDiscordSessionService* FindFromSibling(const UObject* SiblingService);

	/**
	 * @brief Returns the active Discord lobby of the session service next to SiblingService.
	 * @return The lobby ID, or 0 if there is no session service or no lobby.
	 */
	static uint64 GetActiveLobbyIdFromSibling(const UObject* SiblingService);

private:
	/// Retrieves the Discord local player subsystem.
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	/// Gets the lobby the local player is in, or null if there is none or the player is not logged in.
	UDiscordLobbyHandle* GetActiveLobby() const;

	/// Stores the lobby just created or joined as the active one.
	void SetActiveLobby(uint64 LobbyId, FName SessionName, const FString& Secret, bool bCreatedByLocalPlayer);

	/// Internal helper to leave or destroy the current Discord lobby.
	void LeaveLobbyInternal(bool bIsDestroy);

	/// Callback triggered when a Discord activity invite is received.
	UFUNCTION()
	void OnDiscordActivityInvite(UDiscordActivityInvite* Invite);

	/// Callback triggered when the user attempts to join a Discord activity.
	UFUNCTION()
	void OnDiscordActivityJoin(FString Secret);

	/// Requests a join to the lobby identified by its secret key, notifying the framework.
	void JoinLobbyWithSecret(const FString& Secret);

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

	/// Join secret of the join in progress, so a second request for the same lobby is ignored.
	FString InFlightJoinSecret;

	/// Cached maximum capacity of the active session.
	int32 CachedMaxPlayers = 4;

	/// Discord lobby created or joined by this service (0 if none). Shared with voice, chat and presence.
	uint64 ActiveLobbyId = 0;

	/// Fixed data of the active lobby. Valid only while ActiveLobbyId is set.
	FMSFSessionInfo ActiveSession;
};
