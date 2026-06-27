// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MSFFriendsInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFFriendsInterface : public UInterface
{
    GENERATED_BODY()
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFFriendsListUpdated, EMSFServiceType);
DECLARE_DYNAMIC_DELEGATE_ThreeParams(FOnQueryFriendsComplete, int32, LocalUserNum, bool, bWasSuccessful, const FString&, ErrorMessage);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FOnFriendActionComplete, bool, bWasSuccessful, const FString&, ErrorMessage);

class MSFCORE_API IMSFFriendsInterface
{
    GENERATED_BODY()

public:
    virtual void Initialize() = 0;
    virtual void Shutdown() = 0;

    virtual void QueryFriendsList(int32 LocalUserNum, const FOnQueryFriendsComplete& OnComplete) = 0;
    virtual TArray<FMSFFriendInfo> GetFriendsList(int32 LocalUserNum) const = 0;
    
    virtual void SendFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, bool bIsGameFriendOnly, const FOnFriendActionComplete& OnComplete) = 0;

    virtual void AcceptFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;
    virtual void RejectFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;

    virtual void RemoveFriend(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;

    virtual void BlockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;
    virtual void UnblockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId, const FOnFriendActionComplete& OnComplete) = 0;

    virtual FOnMSFFriendsListUpdated& GetOnFriendsListUpdatedDelegate() { return OnFriendsListUpdatedDelegate; }

protected:
    FOnMSFFriendsListUpdated OnFriendsListUpdatedDelegate;
};
