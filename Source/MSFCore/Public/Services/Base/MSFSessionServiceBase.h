// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MSFServiceBase.h"
#include "Interfaces/MSFSessionInterface.h"
#include "UObject/Object.h"
#include "MSFSessionServiceBase.generated.h"

/**
 * 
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
	//~ End IMSFSessionInterface

protected:
	FOnMSFSessionComplete OnCreateSessionCompleteDelegate;
	FOnMSFSessionComplete OnStartSessionCompleteDelegate;
	FOnMSFSessionComplete OnEndSessionCompleteDelegate;
	FOnMSFSessionComplete OnDestroySessionCompleteDelegate;
	FOnMSFFindSessionsComplete OnFindSessionsCompleteDelegate;
	FOnMSFSessionComplete OnJoinSessionCompleteDelegate;
	FOnMSFSessionComplete OnLeaveSessionCompleteDelegate;

	FOnMSFSendInviteComplete OnSendInviteCompleteDelegate;
	FOnMSFSessionInviteReceived OnSessionInviteReceivedDelegate;
	FOnMSFJoinSessionRequested OnJoinSessionRequestedDelegate;
	FOnMSFLobbyMembersChanged OnLobbyMembersChangedDelegate;
};
