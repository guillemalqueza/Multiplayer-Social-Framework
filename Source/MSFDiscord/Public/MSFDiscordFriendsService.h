// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiscordUnreal.h"
#include "MSFTypes.h"
#include "Services/Base/MSFFriendsServiceBase.h"
#include "MSFDiscordFriendsService.generated.h"

class UDiscordLocalPlayerSubsystem;

/**
 * 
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
	
	void BindDiscordCallbacks();
	void UnbindDiscordCallbacks();

private:
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;
	
	uint64 ParseDiscordId(const FMSFUserId& UserId) const;

	UFUNCTION()
	void OnRelationshipCreatedCallback(FDiscordUniqueID UserId, bool bIsDiscordRelationship);

	UFUNCTION()
	void OnRelationshipDeletedCallback(FDiscordUniqueID UserId, bool bIsDiscordRelationship);

	UFUNCTION()
	void OnUserUpdatedCallback(FDiscordUniqueID UserId);

	UFUNCTION()
	void BindDiscordCallbacks(const FMSFLoginResult& Result);

	UFUNCTION()
	void UnbindDiscordCallbacks(const FMSFLogoutResult& Result);
};
