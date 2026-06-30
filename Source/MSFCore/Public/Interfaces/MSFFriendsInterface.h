// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFFriendsInterface.h
 * @brief Interface for friends and social relationship services.
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MSFTypes.h"
#include "MSFFriendsInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFFriendsInterface : public UInterface
{
    GENERATED_BODY()
};

/// Delegate triggered when the friends list is updated.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFFriendsListUpdated, EMSFServiceType);
/// Delegate triggered upon completing a friends list query.
DECLARE_DYNAMIC_DELEGATE_ThreeParams(FOnQueryFriendsComplete, int32, LocalUserNum, bool, bWasSuccessful, const FString&, ErrorMessage);
/// Delegate triggered upon completing a specific friend action.
DECLARE_DYNAMIC_DELEGATE_TwoParams(FOnFriendActionComplete, bool, bWasSuccessful, const FString&, ErrorMessage);

/**
 * @class IMSFFriendsInterface
 * @brief Interface for social and friends management.
 */
class MSFCORE_API IMSFFriendsInterface
{
    GENERATED_BODY()

public:
	/**
	 * @brief Asynchronously queries the friends list from the backend.
	 * @param LocalUserNum The local user index making the request.
	 * @param OnComplete Callback executed when the query finishes.
	 */
	virtual void QueryFriendsList(int32 LocalUserNum, const FOnQueryFriendsComplete& OnComplete) = 0;

	/**
	 * @brief Retrieves the cached friends list.
	 * @param LocalUserNum The local user index.
	 * @return An array of friend information.
	 */
	virtual TArray<FMSFFriendInfo> GetFriendsList(int32 LocalUserNum) const = 0;

	/**
	 * @brief Sends a friend request to another user.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The ID of the user to send the request to.
	 * @param bIsGameFriendOnly If true, limits the relationship to the current game.
	 * @param OnComplete Callback executed when the request finishes.
	 */
	virtual void SendFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, bool bIsGameFriendOnly, const FOnFriendActionComplete& OnComplete) = 0;

	/**
	 * @brief Accepts an incoming friend request.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The ID of the user who sent the request.
	 * @param OnComplete Callback executed when the action finishes.
	 */
	virtual void AcceptFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;

	/**
	 * @brief Rejects an incoming friend request.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The ID of the user who sent the request.
	 * @param OnComplete Callback executed when the action finishes.
	 */
	virtual void RejectFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;

	/**
	 * @brief Removes a user from the friends list.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The ID of the user to remove.
	 * @param OnComplete Callback executed when the action finishes.
	 */
	virtual void RemoveFriend(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;

	/**
	 * @brief Blocks a user.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The ID of the user to block.
	 * @param OnComplete Callback executed when the action finishes.
	 */
	virtual void BlockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;

	/**
	 * @brief Unblocks a previously blocked user.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The ID of the user to unblock.
	 * @param OnComplete Callback executed when the action finishes.
	 */
	virtual void UnblockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;

	/// Gets the delegate triggered when the friends list is updated.
	virtual FOnMSFFriendsListUpdated& GetOnFriendsListUpdatedDelegate() = 0;
};
