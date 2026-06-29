// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Services/Base/MSFFriendsServiceBase.h"
#include "MSFEOSFriendsService.generated.h"

/**
 * 
 */
UCLASS()
class MSFEOS_API UMSFEOSFriendsService : public UMSFFriendsServiceBase
{
	GENERATED_BODY()

public:
	//~ Begin IMSFFriendsInterface
	virtual void Initialize() override;
	virtual void Shutdown() override;
	
	virtual void QueryFriendsList(int32 LocalUserNum, const FOnQueryFriendsComplete& OnComplete) override;
	virtual TArray<FMSFFriendInfo> GetFriendsList(int32 LocalUserNum) const override;

	virtual void SendFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, bool bIsGameFriendOnly, const FOnFriendActionComplete& OnComplete) override;
	virtual void AcceptFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override;
	virtual void RejectFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override;
	virtual void RemoveFriend(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override;
	virtual void BlockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override;
	virtual void UnblockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override;
	//~ End IMSFFriendsInterface

	void BindEOSCallbacks(int32 LocalUserNum);
	void UnbindEOSCallbacks(int32 LocalUserNum);

private:
	void OnReadFriendsListComplete(int32 LocalUserNum, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr);
	void OnFriendsChangeReceived(int32 LocalUserNum);

	IOnlineFriendsPtr GetOnlineFriendsInterface() const;
	
	FUniqueNetIdPtr ParseEOSId(const FMSFUserId& UserId) const;
	
	UFUNCTION()
	void BindEOSCallbacks(const FMSFLoginResult& Result);

	UFUNCTION()
	void UnbindEOSCallbacks(const FMSFLogoutResult& Result);

	FDelegateHandle FriendsChangeDelegateHandle;
};
