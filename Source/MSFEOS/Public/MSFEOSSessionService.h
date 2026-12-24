// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFEOSSessionService.h
 * @brief EOS implementation of the MSF Session service.
 */

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Services/Base/MSFSessionServiceBase.h"
#include "MSFEOSSessionService.generated.h"

/**
 * @class UMSFEOSSessionService
 * @brief Handles multiplayer sessions, matchmaking, and lobbies using Epic Online Services.
 */
UCLASS()
class MSFEOS_API UMSFEOSSessionService : public UMSFSessionServiceBase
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

	/// Finds the EOS session service created by the same owner as another MSF service.
	static UMSFEOSSessionService* FindFromSibling(const UObject* SiblingService);

	/**
	 * @brief Leaves the current session, if any, and then calls OnDone.
	 *
	 * EOS does not leave the lobby when the user logs out: the lobby stays without owner and the local session blocks
	 * the next one. OnDone is always called, even if leaving fails.
	 */
	void LeaveBeforeLogout(TFunction<void()> OnDone);

private:
	/// Retrieves the EOS online session interface.
	IOnlineSessionPtr GetSessionInterface() const;

	/// Generic helper to process session operation completion and clear delegates.
	void OnSessionOperationComplete(FName SessionName, bool bWasSuccessful, FDelegateHandle& Handle, TFunction<void(const IOnlineSessionPtr&, FDelegateHandle&)> ClearFn, FOnMSFSessionComplete& Delegate, const TCHAR* ActionName);

	/// Callback for session creation completion.
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	/// Callback for session start completion.
	void OnStartSessionComplete(FName SessionName, bool bWasSuccessful);
	/// Callback for session end completion.
	void OnEndSessionComplete(FName SessionName, bool bWasSuccessful);

	/// Logs the outcome of a session operation and builds its result (with the session ID when it still exists).
	FMSFSessionResult MakeSessionResult(FName SessionName, bool bWasSuccessful, const TCHAR* ActionName) const;

	/// Builds the OSS settings from the MSF options and starts the creation.
	void CreateSessionInternal(const FMSFCreateSessionOptions& Options);

	/// Starts the OSS join for an already resolved search result or invite.
	void JoinSessionInternal(FName SessionName, const FOnlineSessionSearchResult& SearchResult);

	/**
	 * @brief Destroys a session and calls OnDone when the destruction of that same session completes.
	 *
	 * Every call registers its own OSS delegate, so overlapping destroy, leave, recreate and rejoin
	 * requests never overwrite each other. It also succeeds when EOS no longer knows the lobby, because the local
	 * session is gone anyway.
	 * @return False if the destruction could not start (OnDone is not called).
	 */
	bool DestroySessionWithCallback(FName SessionName, TFunction<void(bool)> OnDone);

	/// True if the session no longer exists locally, even if EOS reported an error when leaving its lobby.
	bool IsLocalSessionGone(FName SessionName) const;

	/// Callback for every destroyed session. Reports as left the ones closed by EOS and not requested by MSF.
	void OnAnySessionDestroyed(FName SessionName, bool bWasSuccessful);

	/// Callback triggered when a player joins the lobby.
	void OnParticipantJoined(FName SessionName, const FUniqueNetId& UserId);

	/// Callback triggered when a player leaves the lobby.
	void OnParticipantLeft(FName SessionName, const FUniqueNetId& UserId, EOnSessionParticipantLeftReason Reason);

	/// Gets the session the local player is in, or null while it is being created, joined or destroyed.
	const FNamedOnlineSession* GetActiveSession() const;

	/// Gets the name of a player in the session, or its platform id if the name is not known.
	FString GetMemberDisplayName(const FNamedOnlineSession& Session, const FUniqueNetId& UserId) const;

	/// Broadcasts the member and member count changes of a lobby.
	void NotifyMemberChanged(FName SessionName, const FUniqueNetId& UserId, bool bJoined);

	/// Clears an OSS destroy delegate registered by DestroySessionWithCallback.
	void ReleaseDestroyHandle(FDelegateHandle Handle);
	/// Callback for session search completion.
	void OnFindSessionsComplete(bool bWasSuccessful);
	/// Callback for session join completion.
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

	/**
	 * @brief Stores an invite and returns its handle.
	 *
	 * If the lobby was also in the last search, OnlineSubsystemEOS writes its owner only in the search result and leaves
	 * the invite without owner, so it is copied from there.
	 */
	int32 AddPendingInvite(const FOnlineSessionSearchResult& InviteResult);

	/// Callback triggered when an invite is received.
	void OnInviteReceived(const FUniqueNetId& UserId, const FUniqueNetId& FromId, const FString& AppId, const FOnlineSessionSearchResult& InviteResult);

	/// Callback triggered when a session invite is accepted via the EOS overlay.
	void OnSessionUserInviteAccepted(const bool bWasSuccessful, const int32 ControllerId, FUniqueNetIdPtr UserId, const FOnlineSessionSearchResult& InviteResult);

	/// Handle for the create session delegate.
	FDelegateHandle CreateSessionDelegateHandle;
	/// Handle for the start session delegate.
	FDelegateHandle StartSessionDelegateHandle;
	/// Handle for the end session delegate.
	FDelegateHandle EndSessionDelegateHandle;
	/// OSS destroy delegates still waiting for their session (see DestroySessionWithCallback).
	TArray<FDelegateHandle> PendingDestroyHandles;
	/// Local name of the last session created or joined.
	FName CurrentSessionName;
	/// Sessions whose destruction was requested by MSF and has not finished.
	TSet<FName> SessionsBeingDestroyed;
	/// Handle for the delegate that detects sessions closed by EOS.
	FDelegateHandle AnySessionDestroyedHandle;
	/// Handle for the participant joined delegate.
	FDelegateHandle ParticipantJoinedHandle;
	/// Handle for the participant left delegate.
	FDelegateHandle ParticipantLeftHandle;
	/// Handle for the find sessions delegate.
	FDelegateHandle FindSessionsDelegateHandle;
	/// Handle for the join session delegate.
	FDelegateHandle JoinSessionDelegateHandle;

	/// Handle for the invite received delegate.
	FDelegateHandle InviteReceivedHandle;
	
	/// Received invites pending action, keyed by invite handle. An invite is removed once it is used.
	TMap<int32, FOnlineSessionSearchResult> PendingInvites;

	/// Next handle to assign to a received invite (handles stay stable when invites are removed).
	int32 NextInviteHandle = 0;
		
	/// Handle for the overlay invite accepted delegate.
	FDelegateHandle SessionUserInviteAcceptedDelegateHandle;

	/// Reference to the active session search object.
	TSharedPtr<FOnlineSessionSearch> SessionSearch;

	/// Default local user index for EOS operations.
	static constexpr int32 LocalUserIndex = 0;
};
