// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFEOSFriendsService.h
 * @brief EOS implementation of the MSF Friends service.
 */

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Services/Base/MSFFriendsServiceBase.h"
#include "MSFEOSFriendsService.generated.h"

/**
 * @class UMSFEOSFriendsService
 * @brief Handles friends list and social interactions using Epic Online Services.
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

	/**
	 * @brief Binds EOS-specific friend callbacks for a local user.
	 * @param LocalUserNum The local user index.
	 */
	void BindEOSCallbacks(int32 LocalUserNum);

	/**
	 * @brief Unbinds EOS-specific friend callbacks for a local user.
	 * @param LocalUserNum The local user index.
	 */
	void UnbindEOSCallbacks(int32 LocalUserNum);

private:
	/// Callback triggered when reading the friends list completes.
	void OnReadFriendsListComplete(int32 LocalUserNum, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr);
	
	/// Callback triggered when a friend's status or relationship changes.
	void OnFriendsChangeReceived(int32 LocalUserNum);

	/// Retrieves the EOS online friends interface.
	IOnlineFriendsPtr GetOnlineFriendsInterface() const;
	
	/// Converts an MSF User ID into an EOS Unique Net ID.
	FUniqueNetIdPtr ParseEOSId(const FMSFUserId& UserId) const;
	
	/// Helper to bind callbacks upon successful login.
	UFUNCTION()
	void BindEOSCallbacks(const FMSFLoginResult& Result);

	/// Helper to unbind callbacks upon successful logout.
	UFUNCTION()
	void UnbindEOSCallbacks(const FMSFLogoutResult& Result);

	/// Handle for the real-time friends change delegate.
	FDelegateHandle FriendsChangeDelegateHandle;
};
