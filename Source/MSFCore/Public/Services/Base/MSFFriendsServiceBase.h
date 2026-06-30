// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFFriendsServiceBase.h
 * @brief Base implementation for friends services.
 */

#pragma once

#include "CoreMinimal.h"
#include "MSFServiceBase.h"
#include "Interfaces/MSFFriendsInterface.h"
#include "UObject/Object.h"
#include "MSFFriendsServiceBase.generated.h"

/**
 * @class UMSFFriendsServiceBase
 * @brief Abstract base implementation for social and friends management services.
 */
UCLASS(Abstract, NotBlueprintable)
class MSFCORE_API UMSFFriendsServiceBase : public UMSFServiceBase, public IMSFFriendsInterface
{
	GENERATED_BODY()

public:
	//~ Begin IMSFFriendsInterface
	virtual void Initialize() override PURE_VIRTUAL(UMSFFriendsServiceBase::Initialize, );
	virtual void Shutdown() override;
	
	virtual void QueryFriendsList(int32 LocalUserNum, const FOnQueryFriendsComplete& OnComplete) override PURE_VIRTUAL(UMSFFriendsServiceBase::QueryFriendsList, );

	virtual TArray<FMSFFriendInfo> GetFriendsList(int32 LocalUserNum) const override PURE_VIRTUAL(UMSFFriendsServiceBase::GetFriendsList, return TArray<FMSFFriendInfo>(); );
	
	virtual void SendFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, bool bIsGameFriendOnly, const FOnFriendActionComplete& OnComplete) override PURE_VIRTUAL(UMSFFriendsServiceBase::SendFriendRequest, );
	virtual void AcceptFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override PURE_VIRTUAL(UMSFFriendsServiceBase::AcceptFriendRequest, );
	virtual void RejectFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override PURE_VIRTUAL(UMSFFriendsServiceBase::RejectFriendRequest, );
	virtual void RemoveFriend(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override PURE_VIRTUAL(UMSFFriendsServiceBase::RemoveFriend, );
	virtual void BlockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override PURE_VIRTUAL(UMSFFriendsServiceBase::BlockUser, );
	virtual void UnblockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) override PURE_VIRTUAL(UMSFFriendsServiceBase::UnblockUser, );

	virtual FOnMSFFriendsListUpdated& GetOnFriendsListUpdatedDelegate() override { return OnFriendsListUpdatedDelegate; }
	//~ End IMSFFriendsInterface

protected:

	/// Delegate triggered when the friends list is updated.
	FOnMSFFriendsListUpdated OnFriendsListUpdatedDelegate;
};
