// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFEOSSessionService.h
 * @brief EOS implementation of the MSF Session service.
 */

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineSessionInterface.h"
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
	//~ End IMSFSessionInterface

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
	/// Callback for session destruction completion.
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);
	/// Callback for session search completion.
	void OnFindSessionsComplete(bool bWasSuccessful);
	/// Callback for session join completion.
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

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
	/// Handle for the destroy session delegate.
	FDelegateHandle DestroySessionDelegateHandle;
	/// Handle for the find sessions delegate.
	FDelegateHandle FindSessionsDelegateHandle;
	/// Handle for the join session delegate.
	FDelegateHandle JoinSessionDelegateHandle;

	/// Handle for the invite received delegate.
	FDelegateHandle InviteReceivedHandle;
	
	/// List of received invites pending action.
	TArray<FOnlineSessionSearchResult> PendingInvites;
		
	/// Handle for the overlay invite accepted delegate.
	FDelegateHandle SessionUserInviteAcceptedDelegateHandle;

	/// Reference to the active session search object.
	TSharedPtr<FOnlineSessionSearch> SessionSearch;

	/// Name of the session currently being joined.
	FName PendingJoinSessionName;

	/// Default local user index for EOS operations.
	static constexpr int32 LocalUserIndex = 0;
};
