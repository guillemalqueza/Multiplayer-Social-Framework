// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFSessionInterface.h
 * @brief Interface for matchmaking and session management services.
 */

#pragma once

#include "CoreMinimal.h"
#include "MSFTypes.h"
#include "UObject/Interface.h"
#include "MSFSessionInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFSessionInterface : public UInterface
{
	GENERATED_BODY()
};

/// Delegate triggered when a session operation finishes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFSessionComplete, const FMSFSessionResult& /*Result*/);
/// Delegate triggered when a session search finishes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFFindSessionsComplete, const FMSFFindSessionsResult& /*Result*/);
/// Delegate triggered when sending a session invite finishes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFSendInviteComplete, const FMSFInviteResult& /*Result*/);
/// Delegate triggered when a session invite is received.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFSessionInviteReceived, const FMSFSessionInvite& /*Invite*/);
/// Delegate triggered when a session join is requested externally.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFJoinSessionRequested, const FMSFJoinSessionOptions& /*Options*/);
/// Delegate triggered when the number of members in a lobby changes.
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFLobbyMembersChanged, int32 /*CurrentSize*/, int32 /*MaxSize*/);
/// Delegate triggered when another player joins or leaves the current session.
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFSessionMemberChanged, const FMSFUserId& /*UserId*/, bool /*bJoined*/);

/**
 * @class IMSFSessionInterface
 * @brief Interface for session and lobby operations.
 */
class MSFCORE_API IMSFSessionInterface
{
	GENERATED_BODY()

public:
	/**
	 * @brief Creates a new session or lobby.
	 * @param Options Configuration for the new session.
	 */
	virtual void CreateSession(const FMSFCreateSessionOptions& Options) = 0;

	/**
	 * @brief Starts an existing session.
	 * @param SessionName The local name of the session to start.
	 */
	virtual void StartSession(FName SessionName) = 0;

	/**
	 * @brief Ends a running session.
	 * @param SessionName The local name of the session to end.
	 */
	virtual void EndSession(FName SessionName) = 0;

	/**
	 * @brief Destroys an existing session.
	 * @param SessionName The local name of the session to destroy.
	 */
	virtual void DestroySession(FName SessionName) = 0;

	/**
	 * @brief Searches for available sessions.
	 * @param Options Configuration for the search.
	 */
	virtual void FindSessions(const FMSFFindSessionsOptions& Options) = 0;

	/**
	 * @brief Joins a specific session.
	 * @param Options Information required to join the session.
	 */
	virtual void JoinSession(const FMSFJoinSessionOptions& Options) = 0;

	/**
	 * @brief Leaves a session.
	 * @param SessionName The local name of the session.
	 */
	virtual void LeaveSession(FName SessionName) = 0;

	/**
	 * @brief Sends a session invite to a friend.
	 * @param SessionName The local name of the session.
	 * @param FriendUserId The ID of the friend to invite.
	 */
	virtual void SendInvite(FName SessionName, const FString& FriendUserId) = 0;

	/**
	 * @brief Accepts a received session invite.
	 * @param Invite The invite data to accept.
	 */
	virtual void AcceptInvite(const FMSFSessionInvite& Invite) = 0;

	/**
	 * @brief Gets the session the local player is in.
	 * @param OutSession Filled with the state of the session. Not modified if there is none.
	 * @return True if the player is in a session. False while it is still being created, joined or destroyed.
	 */
	virtual bool GetCurrentSession(FMSFSessionInfo& OutSession) const = 0;

	/**
	 * @brief Gets the players in the session the local player is in, including the local one.
	 * @return The players, or an empty list if there is no session.
	 */
	virtual TArray<FMSFSessionMember> GetSessionMembers() const = 0;

	/// Gets the delegate triggered upon session creation.
	virtual FOnMSFSessionComplete& GetOnCreateSessionCompleteDelegate() = 0;
	/// Gets the delegate triggered upon starting a session.
	virtual FOnMSFSessionComplete& GetOnStartSessionCompleteDelegate() = 0;
	/// Gets the delegate triggered upon ending a session.
	virtual FOnMSFSessionComplete& GetOnEndSessionCompleteDelegate() = 0;
	/// Gets the delegate triggered upon destroying a session.
	virtual FOnMSFSessionComplete& GetOnDestroySessionCompleteDelegate() = 0;
	/// Gets the delegate triggered upon completing a session search.
	virtual FOnMSFFindSessionsComplete& GetOnFindSessionsCompleteDelegate() = 0;
	/// Gets the delegate triggered upon joining a session.
	virtual FOnMSFSessionComplete& GetOnJoinSessionCompleteDelegate() = 0;
	/// Gets the delegate triggered upon leaving a session.
	virtual FOnMSFSessionComplete& GetOnLeaveSessionCompleteDelegate() = 0;

	/// Gets the delegate triggered upon sending an invite.
	virtual FOnMSFSendInviteComplete& GetOnSendInviteCompleteDelegate() = 0;
	/// Gets the delegate triggered when an invite is received.
	virtual FOnMSFSessionInviteReceived& GetOnSessionInviteReceivedDelegate() = 0;
	/// Gets the delegate triggered when a join is requested externally.
	virtual FOnMSFJoinSessionRequested& GetOnJoinSessionRequestedDelegate() = 0;
	/// Gets the delegate triggered when lobby members change.
	virtual FOnMSFLobbyMembersChanged& GetOnLobbyMembersChangedDelegate() = 0;
	/// Gets the delegate triggered when another player joins or leaves the current session.
	virtual FOnMSFSessionMemberChanged& GetOnSessionMemberChangedDelegate() = 0;
};
