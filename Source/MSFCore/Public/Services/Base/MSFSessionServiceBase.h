// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFSessionServiceBase.h
 * @brief Base implementation for session services.
 */

#pragma once

#include "CoreMinimal.h"
#include "MSFServiceBase.h"
#include "Interfaces/MSFSessionInterface.h"
#include "UObject/Object.h"
#include "MSFSessionServiceBase.generated.h"

/**
 * @class UMSFSessionServiceBase
 * @brief Abstract base implementation for matchmaking and session management services.
 */
UCLASS(Abstract, NotBlueprintable)
class MSFCORE_API UMSFSessionServiceBase : public UMSFServiceBase, public IMSFSessionInterface
{
	GENERATED_BODY()

public:
	//~ Begin IMSFSessionInterface
	virtual void Initialize() override PURE_VIRTUAL(UMSFSessionServiceBase::Initialize, );
	virtual void Shutdown() override;

	virtual void CreateSession(const FMSFCreateSessionOptions& Options) override PURE_VIRTUAL(UMSFSessionServiceBase::CreateSession, );
	virtual void StartSession(FName SessionName) override PURE_VIRTUAL(UMSFSessionServiceBase::StartSession, );
	virtual void EndSession(FName SessionName) override PURE_VIRTUAL(UMSFSessionServiceBase::EndSession, );
	virtual void DestroySession(FName SessionName) override PURE_VIRTUAL(UMSFSessionServiceBase::DestroySession, );
	
	virtual void FindSessions(const FMSFFindSessionsOptions& Options) override PURE_VIRTUAL(UMSFSessionServiceBase::FindSessions, );
	virtual void JoinSession(const FMSFJoinSessionOptions& Options) override PURE_VIRTUAL(UMSFSessionServiceBase::JoinSession, );
	virtual void LeaveSession(FName SessionName) override PURE_VIRTUAL(UMSFSessionServiceBase::LeaveSession, );
	
	virtual void SendInvite(FName SessionName, const FString& FriendUserId) override PURE_VIRTUAL(UMSFSessionServiceBase::SendInvite, );
	virtual void AcceptInvite(const FMSFSessionInvite& Invite) override PURE_VIRTUAL(UMSFSessionServiceBase::AcceptInvite, );

	virtual bool GetCurrentSession(FMSFSessionInfo& OutSession) const override PURE_VIRTUAL(UMSFSessionServiceBase::GetCurrentSession, return false; );
	virtual TArray<FMSFSessionMember> GetSessionMembers() const override PURE_VIRTUAL(UMSFSessionServiceBase::GetSessionMembers, return {}; );

	virtual FOnMSFSessionComplete& GetOnCreateSessionCompleteDelegate() override { return OnCreateSessionCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnStartSessionCompleteDelegate() override { return OnStartSessionCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnEndSessionCompleteDelegate() override { return OnEndSessionCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnDestroySessionCompleteDelegate() override { return OnDestroySessionCompleteDelegate; }
	virtual FOnMSFFindSessionsComplete& GetOnFindSessionsCompleteDelegate() override { return OnFindSessionsCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnJoinSessionCompleteDelegate() override { return OnJoinSessionCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnLeaveSessionCompleteDelegate() override { return OnLeaveSessionCompleteDelegate; }

	virtual FOnMSFSendInviteComplete& GetOnSendInviteCompleteDelegate() override { return OnSendInviteCompleteDelegate; }
	virtual FOnMSFSessionInviteReceived& GetOnSessionInviteReceivedDelegate() override { return OnSessionInviteReceivedDelegate; }
	virtual FOnMSFJoinSessionRequested& GetOnJoinSessionRequestedDelegate() override { return OnJoinSessionRequestedDelegate; }
	virtual FOnMSFLobbyMembersChanged& GetOnLobbyMembersChangedDelegate() override { return OnLobbyMembersChangedDelegate; }
	virtual FOnMSFSessionMemberChanged& GetOnSessionMemberChangedDelegate() override { return OnSessionMemberChangedDelegate; }
	//~ End IMSFSessionInterface

protected:

	/// Delegate triggered upon session creation.
	FOnMSFSessionComplete OnCreateSessionCompleteDelegate;

	/// Delegate triggered upon starting a session.
	FOnMSFSessionComplete OnStartSessionCompleteDelegate;

	/// Delegate triggered upon ending a session.
	FOnMSFSessionComplete OnEndSessionCompleteDelegate;

	/// Delegate triggered upon destroying a session.
	FOnMSFSessionComplete OnDestroySessionCompleteDelegate;

	/// Delegate triggered upon completing a session search.
	FOnMSFFindSessionsComplete OnFindSessionsCompleteDelegate;

	/// Delegate triggered upon joining a session.
	FOnMSFSessionComplete OnJoinSessionCompleteDelegate;

	/// Delegate triggered upon leaving a session.
	FOnMSFSessionComplete OnLeaveSessionCompleteDelegate;

	/// Delegate triggered upon sending an invite.
	FOnMSFSendInviteComplete OnSendInviteCompleteDelegate;

	/// Delegate triggered when an invite is received.
	FOnMSFSessionInviteReceived OnSessionInviteReceivedDelegate;

	/// Delegate triggered when a join is requested externally.
	FOnMSFJoinSessionRequested OnJoinSessionRequestedDelegate;

	/// Delegate triggered when lobby members change.
	FOnMSFLobbyMembersChanged OnLobbyMembersChangedDelegate;

	/// Delegate triggered when another player joins or leaves the current session.
	FOnMSFSessionMemberChanged OnSessionMemberChangedDelegate;
};
