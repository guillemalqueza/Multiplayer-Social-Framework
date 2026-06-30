// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFDiscordFriendsService.h
 * @brief Discord implementation of the MSF Friends service.
 */

#pragma once

#include "CoreMinimal.h"
#include "DiscordUnreal.h"
#include "MSFTypes.h"
#include "Services/Base/MSFFriendsServiceBase.h"
#include "MSFDiscordFriendsService.generated.h"

class UDiscordLocalPlayerSubsystem;

/**
 * @class UMSFDiscordFriendsService
 * @brief Handles friends list and social interactions using the Discord Social SDK.
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordFriendsService : public UMSFFriendsServiceBase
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
	 * @brief Binds Discord-specific relationship callbacks.
	 */
	void BindDiscordCallbacks();

	/**
	 * @brief Unbinds Discord-specific relationship callbacks.
	 */
	void UnbindDiscordCallbacks();

private:
	/// Retrieves the Discord local player subsystem.
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;
	
	/// Converts an MSF User ID into a Discord snowflake ID.
	uint64 ParseDiscordId(const FMSFUserId& UserId) const;

	/// Callback triggered when a Discord relationship is created.
	UFUNCTION()
	void OnRelationshipCreatedCallback(FDiscordUniqueID UserId, bool bIsDiscordRelationship);

	/// Callback triggered when a Discord relationship is deleted.
	UFUNCTION()
	void OnRelationshipDeletedCallback(FDiscordUniqueID UserId, bool bIsDiscordRelationship);

	/// Callback triggered when a Discord user is updated.
	UFUNCTION()
	void OnUserUpdatedCallback(FDiscordUniqueID UserId);

	/// Helper to bind callbacks upon successful login.
	UFUNCTION()
	void BindDiscordCallbacks(const FMSFLoginResult& Result);

	/// Helper to unbind callbacks upon successful logout.
	UFUNCTION()
	void UnbindDiscordCallbacks(const FMSFLogoutResult& Result);
};
