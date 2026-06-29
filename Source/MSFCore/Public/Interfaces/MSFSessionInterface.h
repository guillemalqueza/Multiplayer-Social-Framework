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
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFJoinSessionRequested, const FMSFJoinSessionOptions& /*Options*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFLobbyMembersChanged, int32 /*CurrentSize*/, int32 /*MaxSize*/);

class MSFCORE_API IMSFSessionInterface
{
	GENERATED_BODY()

public:
	virtual void CreateSession(const FMSFCreateSessionOptions& Options) = 0;
	virtual void StartSession(FName SessionName) = 0;
	virtual void EndSession(FName SessionName) = 0;
	virtual void DestroySession(FName SessionName) = 0;

	virtual void FindSessions(const FMSFFindSessionsOptions& Options) = 0;
	virtual void JoinSession(const FMSFJoinSessionOptions& Options) = 0;
	virtual void LeaveSession(FName SessionName) = 0;

	virtual void SendInvite(FName SessionName, const FString& FriendUserId) = 0;
	virtual void AcceptInvite(const FMSFSessionInvite& Invite) = 0;

	virtual FOnMSFSessionComplete& GetOnCreateSessionCompleteDelegate() = 0;
	virtual FOnMSFSessionComplete& GetOnStartSessionCompleteDelegate() = 0;
	virtual FOnMSFSessionComplete& GetOnEndSessionCompleteDelegate() = 0;
	virtual FOnMSFSessionComplete& GetOnDestroySessionCompleteDelegate() = 0;
	virtual FOnMSFFindSessionsComplete& GetOnFindSessionsCompleteDelegate() = 0;
	virtual FOnMSFSessionComplete& GetOnJoinSessionCompleteDelegate() = 0;
	virtual FOnMSFSessionComplete& GetOnLeaveSessionCompleteDelegate() = 0;

	virtual FOnMSFSendInviteComplete& GetOnSendInviteCompleteDelegate() = 0;
	virtual FOnMSFSessionInviteReceived& GetOnSessionInviteReceivedDelegate() = 0;
	virtual FOnMSFJoinSessionRequested& GetOnJoinSessionRequestedDelegate() = 0;
	virtual FOnMSFLobbyMembersChanged& GetOnLobbyMembersChangedDelegate() = 0;
};
