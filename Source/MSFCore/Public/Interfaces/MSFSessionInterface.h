// Copyright Guillem Alqueza Mayench. All Rights Reserved.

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

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFSessionComplete, const FMSFSessionResult& /*Result*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFFindSessionsComplete, const FMSFFindSessionsResult& /*Result*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFSendInviteComplete, const FMSFInviteResult& /*Result*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFSessionInviteReceived, const FMSFSessionInvite& /*Invite*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFLobbyMembersChanged, int32 /*CurrentSize*/, int32 /*MaxSize*/);

class MSFCORE_API IMSFSessionInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize() = 0;
	virtual void Shutdown();

	virtual void CreateSession(const FMSFCreateSessionOptions& Options) = 0;
	virtual void StartSession(FName SessionName);
	virtual void EndSession(FName SessionName);
	virtual void DestroySession(FName SessionName) = 0;

	virtual void FindSessions(const FMSFFindSessionsOptions& Options);
	virtual void JoinSession(const FMSFJoinSessionOptions& Options) = 0;
	virtual void LeaveSession(FName SessionName) = 0;
	
	virtual void SendInvite(FName SessionName, const FString& FriendUserId) = 0;
	virtual void AcceptInvite(const FMSFSessionInvite& Invite) = 0;

	virtual FOnMSFSessionComplete& GetOnCreateSessionCompleteDelegate() { return OnCreateSessionCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnStartSessionCompleteDelegate() { return OnStartSessionCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnEndSessionCompleteDelegate() { return OnEndSessionCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnDestroySessionCompleteDelegate() { return OnDestroySessionCompleteDelegate; }
	virtual FOnMSFFindSessionsComplete& GetOnFindSessionsCompleteDelegate() { return OnFindSessionsCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnJoinSessionCompleteDelegate() { return OnJoinSessionCompleteDelegate; }
	virtual FOnMSFSessionComplete& GetOnLeaveSessionCompleteDelegate() { return OnLeaveSessionCompleteDelegate; }

    virtual FOnMSFSendInviteComplete& GetOnSendInviteCompleteDelegate() { return OnSendInviteCompleteDelegate; }
    virtual FOnMSFSessionInviteReceived& GetOnSessionInviteReceivedDelegate() { return OnSessionInviteReceivedDelegate; }

	virtual FOnMSFLobbyMembersChanged& GetOnLobbyMembersChangedDelegate() { return OnLobbyMembersChangedDelegate; }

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
	
	FOnMSFLobbyMembersChanged OnLobbyMembersChangedDelegate;
};
