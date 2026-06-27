// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "UObject/Object.h"
#include "Interfaces/MSFSessionInterface.h"
#include "MSFEOSSessionService.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSessionUserInviteAcceptedInternal, const FMSFJoinSessionOptions&);

/**
 * 
 */
UCLASS()
class MSFEOS_API UMSFEOSSessionService : public UObject, public IMSFSessionInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;

	//~ Begin IMSFSessionInterface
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
 
	FOnSessionUserInviteAcceptedInternal OnSessionUserInviteAcceptedInternal;
private:
	IOnlineSessionPtr GetSessionInterface() const;

	void OnSessionOperationComplete(FName SessionName, bool bWasSuccessful, FDelegateHandle& Handle,
		TFunction<void(const IOnlineSessionPtr&, FDelegateHandle&)> ClearFn, FOnMSFSessionComplete& Delegate,
		const TCHAR* ActionName);

	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnStartSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnEndSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);
	void OnFindSessionsComplete(bool bWasSuccessful);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

	void OnInviteReceived(const FUniqueNetId& UserId, const FUniqueNetId& FromId, const FString& AppId,
		const FOnlineSessionSearchResult& InviteResult);

	void OnSessionUserInviteAccepted(const bool bWasSuccessful, const int32 ControllerId, FUniqueNetIdPtr UserId, const FOnlineSessionSearchResult& InviteResult);

	FDelegateHandle CreateSessionDelegateHandle;
	FDelegateHandle StartSessionDelegateHandle;
	FDelegateHandle EndSessionDelegateHandle;
	FDelegateHandle DestroySessionDelegateHandle;
	FDelegateHandle FindSessionsDelegateHandle;
	FDelegateHandle JoinSessionDelegateHandle;

	FDelegateHandle InviteReceivedHandle;
	TArray<FOnlineSessionSearchResult> PendingInvites;
		
	FDelegateHandle SessionUserInviteAcceptedDelegateHandle;

	TSharedPtr<FOnlineSessionSearch> SessionSearch;

	FName PendingJoinSessionName;

	static constexpr int32 LocalUserIndex = 0;
};
