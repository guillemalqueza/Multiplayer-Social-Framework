// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFDiscordFriendsService.h"

#include "DiscordLocalPlayerSubsystem.h"
#include "MSFGameInstanceSubsystem.h"
#include "MSFLog.h"
#include "MSFTypes.h"

void UMSFDiscordFriendsService::Initialize()
{
	if (UMSFGameInstanceSubsystem* Subsystem = Cast<UMSFGameInstanceSubsystem>(GetOuter()))
	{
		Subsystem->OnLoginComplete.AddDynamic(this, &UMSFDiscordFriendsService::BindDiscordCallbacks);
		Subsystem->OnLogoutComplete.AddDynamic(this, &UMSFDiscordFriendsService::UnbindDiscordCallbacks);
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: Initialized"));
}

void UMSFDiscordFriendsService::Shutdown()
{
	Super::Shutdown();
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: Shutdown"));
}

void UMSFDiscordFriendsService::QueryFriendsList(int32 LocalUserNum, const FOnQueryFriendsComplete& OnComplete)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		OnComplete.ExecuteIfBound(LocalUserNum, false, TEXT("Discord client not available."));
		return;
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: Querying friends list for LocalUser: %d"), LocalUserNum);

	if (OnFriendsListUpdatedDelegate.IsBound())
	{
		OnFriendsListUpdatedDelegate.Broadcast(EMSFServiceType::Discord);
	}

	OnComplete.ExecuteIfBound(LocalUserNum, true, TEXT(""));
}

TArray<FMSFFriendInfo> UMSFDiscordFriendsService::GetFriendsList(int32 LocalUserNum) const
{
	TArray<FMSFFriendInfo> ResultList;

	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		return ResultList;
	}

	TArray<UDiscordRelationshipHandle*> Relationships = Discord->Client->GetRelationships();

	for (UDiscordRelationshipHandle* RelHandle : Relationships)
	{
		if (!RelHandle) continue;

		UDiscordUserHandle* User = RelHandle->User();
		if (!User) continue;

		FMSFFriendInfo Info;
		Info.UserId = FMSFUserId(EMSFServiceType::Discord, FString::Printf(TEXT("%llu"), User->Id().Value));
		Info.DisplayName = User->DisplayName();
		Info.Username = User->Username();
		Info.AvatarUrl = User->AvatarUrl(EDiscordUserHandleAvatarType::Png, EDiscordUserHandleAvatarType::Png);
		Info.bIsProvisional = User->IsProvisional();

		EDiscordRelationshipType RelationshipType = RelHandle->DiscordRelationshipType();
		if (RelationshipType == EDiscordRelationshipType::None)
		{
			RelationshipType = RelHandle->GameRelationshipType();
		}

		switch (RelationshipType)
		{
		case EDiscordRelationshipType::Friend: Info.Relationship = EMSFFriendRelationship::Friend;
			break;
		case EDiscordRelationshipType::PendingIncoming: Info.Relationship = EMSFFriendRelationship::PendingIncoming;
			break;
		case EDiscordRelationshipType::PendingOutgoing: Info.Relationship = EMSFFriendRelationship::PendingOutgoing;
			break;
		case EDiscordRelationshipType::Blocked: Info.Relationship = EMSFFriendRelationship::Blocked;
			break;
		default: Info.Relationship = EMSFFriendRelationship::None;
			break;
		}

		switch (User->Status())
		{
		case EDiscordStatusType::Online:
		case EDiscordStatusType::Streaming:
			Info.Status = EMSFFriendStatus::Online;
			break;
		case EDiscordStatusType::Idle:
			Info.Status = EMSFFriendStatus::Idle;
			break;
		case EDiscordStatusType::Dnd:
			Info.Status = EMSFFriendStatus::DoNotDisturb;
			break;
		case EDiscordStatusType::Offline:
		case EDiscordStatusType::Invisible:
			Info.Status = EMSFFriendStatus::Offline;
			break;
		default:
			Info.Status = EMSFFriendStatus::Offline;
			break;
		}

		if (User->GameActivity() != nullptr)
		{
			Info.Status = EMSFFriendStatus::PlayingThisGame;
		}

		ResultList.Add(Info);
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: Retrieved %d friends for LocalUser: %d"), ResultList.Num(), LocalUserNum);

	return ResultList;
}

uint64 UMSFDiscordFriendsService::ParseDiscordId(const FMSFUserId& UserId) const
{
	const FString IdStr = UserId.GetPlatformId();
	return FCString::Strtoui64(*IdStr, nullptr, 10);
}

void UMSFDiscordFriendsService::SendFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		bool bIsGameFriendOnly, const FOnFriendActionComplete& OnComplete)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		OnComplete.ExecuteIfBound(false, TEXT("Discord client not available."));
		return;
	}

	FDiscordUniqueID DiscordId;
	DiscordId.Value = ParseDiscordId(TargetUserId);

	auto Callback = FDiscordClientUpdateRelationshipCallback::CreateLambda([OnComplete](UDiscordClientResult* Result)
	{
		bool bSuccess = Result && Result->Successful();
		FString ErrorMsg = Result ? Result->Error() : TEXT("Unknown Error");
		OnComplete.ExecuteIfBound(bSuccess, ErrorMsg);

		if (bSuccess)
		{
			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: Friend request sent successfully"));
		}
		else
		{
			UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordFriendsService: Failed to send friend request: %s"),
			       *ErrorMsg);
		}
	});

	if (bIsGameFriendOnly)
	{
		Discord->Client->SendGameFriendRequestById(DiscordId, Callback);
	}
	else
	{
		Discord->Client->SendDiscordFriendRequestById(DiscordId, Callback);
	}
}

void UMSFDiscordFriendsService::AcceptFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		OnComplete.ExecuteIfBound(false, TEXT("Discord client not available."));
		return;
	}

	uint64 TargetId = ParseDiscordId(TargetUserId);
	FDiscordUniqueID DiscordId;
	DiscordId.Value = TargetId;

	auto Callback = FDiscordClientUpdateRelationshipCallback::CreateLambda([OnComplete](UDiscordClientResult* Result)
	{
		bool bSuccess = Result && Result->Successful();
		FString ErrorMsg = Result ? Result->Error() : TEXT("Unknown Error");
		OnComplete.ExecuteIfBound(bSuccess, ErrorMsg);

		if (bSuccess)
		{
			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: Friend request accepted successfully"));
		}
		else
		{
			UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordFriendsService: Failed to accept friend request: %s"),
			       *ErrorMsg);
		}
	});

	TArray<UDiscordRelationshipHandle*> Relationships = Discord->Client->GetRelationships();
	bool bIsDiscordRequest = false;
	bool bIsGameRequest = false;

	for (UDiscordRelationshipHandle* RelHandle : Relationships)
	{
		if (RelHandle && RelHandle->Id().Value == TargetId)
		{
			if (RelHandle->DiscordRelationshipType() == EDiscordRelationshipType::PendingIncoming)
			{
				bIsDiscordRequest = true;
			}
			if (RelHandle->GameRelationshipType() == EDiscordRelationshipType::PendingIncoming)
			{
				bIsGameRequest = true;
			}
			break;
		}
	}

	if (bIsDiscordRequest)
	{
		Discord->Client->AcceptDiscordFriendRequest(DiscordId, Callback);
	}
	else if (bIsGameRequest)
	{
		Discord->Client->AcceptGameFriendRequest(DiscordId, Callback);
	}
	else
	{
		OnComplete.ExecuteIfBound(false, TEXT("No incoming friend request found for this user."));
	}
}

void UMSFDiscordFriendsService::RejectFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		OnComplete.ExecuteIfBound(false, TEXT("Discord client not available."));
		return;
	}

	uint64 TargetId = ParseDiscordId(TargetUserId);
	FDiscordUniqueID DiscordId;
	DiscordId.Value = TargetId;

	auto Callback = FDiscordClientUpdateRelationshipCallback::CreateLambda([OnComplete](UDiscordClientResult* Result)
	{
		bool bSuccess = Result && Result->Successful();
		FString ErrorMsg = Result ? Result->Error() : TEXT("Unknown Error");
		OnComplete.ExecuteIfBound(bSuccess, ErrorMsg);
		
		if (bSuccess)
		{
			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: Friend request rejected successfully"));
		}
		else
		{
			UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordFriendsService: Failed to reject friend request: %s"), *ErrorMsg);
		}
	});

	TArray<UDiscordRelationshipHandle*> Relationships = Discord->Client->GetRelationships();
	bool bIsDiscordRequest = false;
	bool bIsGameRequest = false;

	for (UDiscordRelationshipHandle* RelHandle : Relationships)
	{
		if (RelHandle && RelHandle->Id().Value == TargetId)
		{
			if (RelHandle->DiscordRelationshipType() == EDiscordRelationshipType::PendingIncoming)
			{
				bIsDiscordRequest = true;
			}
			if (RelHandle->GameRelationshipType() == EDiscordRelationshipType::PendingIncoming)
			{
				bIsGameRequest = true;
			}
			break;
		}
	}

	if (bIsDiscordRequest)
	{
		Discord->Client->RejectDiscordFriendRequest(DiscordId, Callback);
	}
	else if (bIsGameRequest)
	{
		Discord->Client->RejectGameFriendRequest(DiscordId, Callback);
	}
	else
	{
		OnComplete.ExecuteIfBound(false, TEXT("No incoming friend request found for this user."));
	}
}

void UMSFDiscordFriendsService::RemoveFriend(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		OnComplete.ExecuteIfBound(false, TEXT("Discord client not available."));
		return;
	}

	FDiscordUniqueID DiscordId;
	DiscordId.Value = ParseDiscordId(TargetUserId);

	Discord->Client->RemoveDiscordAndGameFriend(
		DiscordId,
		FDiscordClientUpdateRelationshipCallback::CreateLambda([OnComplete](UDiscordClientResult* Result)
		{
			bool bSuccess = Result && Result->Successful();
			FString ErrorMsg = Result ? Result->Error() : TEXT("Unknown Error");
			OnComplete.ExecuteIfBound(bSuccess, ErrorMsg);
			
			if (bSuccess)
			{
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: Friend removed successfully"));
			}
			else
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordFriendsService: Failed to remove friend: %s"), *ErrorMsg);
			}
		})
	);
}

void UMSFDiscordFriendsService::BlockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		OnComplete.ExecuteIfBound(false, TEXT("Discord client not available."));
		return;
	}

	FDiscordUniqueID DiscordId;
	DiscordId.Value = ParseDiscordId(TargetUserId);

	Discord->Client->BlockUser(
		DiscordId,
		FDiscordClientUpdateRelationshipCallback::CreateLambda([OnComplete](UDiscordClientResult* Result)
		{
			bool bSuccess = Result && Result->Successful();
			FString ErrorMsg = Result ? Result->Error() : TEXT("Unknown Error");
			OnComplete.ExecuteIfBound(bSuccess, ErrorMsg);
			
			if (bSuccess)
			{
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: User blocked successfully"));
			}
			else
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordFriendsService: Failed to block user: %s"), *ErrorMsg);
			}
		})
	);
}

void UMSFDiscordFriendsService::UnblockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		OnComplete.ExecuteIfBound(false, TEXT("Discord client not available."));
		return;
	}

	FDiscordUniqueID DiscordId;
	DiscordId.Value = ParseDiscordId(TargetUserId);

	Discord->Client->UnblockUser(
		DiscordId,
		FDiscordClientUpdateRelationshipCallback::CreateLambda([OnComplete](UDiscordClientResult* Result)
		{
			bool bSuccess = Result && Result->Successful();
			FString ErrorMsg = Result ? Result->Error() : TEXT("Unknown Error");
			OnComplete.ExecuteIfBound(bSuccess, ErrorMsg);
			
			if (bSuccess)
			{
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordFriendsService: User unblocked successfully"));
			}
			else
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordFriendsService: Failed to unblock user: %s"), *ErrorMsg);
			}
		})
	);
}

void UMSFDiscordFriendsService::BindDiscordCallbacks()
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord) return;

	UnbindDiscordCallbacks();

	Discord->OnRelationshipCreated.AddDynamic(this, &UMSFDiscordFriendsService::OnRelationshipCreatedCallback);
	Discord->OnRelationshipDeleted.AddDynamic(this, &UMSFDiscordFriendsService::OnRelationshipDeletedCallback);
	Discord->OnUserUpdated.AddDynamic(this, &UMSFDiscordFriendsService::OnUserUpdatedCallback);
}

void UMSFDiscordFriendsService::UnbindDiscordCallbacks()
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord) return;

	Discord->OnRelationshipCreated.RemoveDynamic(this, &UMSFDiscordFriendsService::OnRelationshipCreatedCallback);
	Discord->OnRelationshipDeleted.RemoveDynamic(this, &UMSFDiscordFriendsService::OnRelationshipDeletedCallback);
	Discord->OnUserUpdated.RemoveDynamic(this, &UMSFDiscordFriendsService::OnUserUpdatedCallback);
}

void UMSFDiscordFriendsService::BindDiscordCallbacks(const FMSFLoginResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::Discord)
	{
		BindDiscordCallbacks();
	}
}

void UMSFDiscordFriendsService::UnbindDiscordCallbacks(const FMSFLogoutResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::Discord)
	{
		UnbindDiscordCallbacks();
	}
}

UDiscordLocalPlayerSubsystem* UMSFDiscordFriendsService::GetDiscordSubsystem() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (const ULocalPlayer* LP = GameInstance->GetFirstGamePlayer())
			{
				return LP->GetSubsystem<UDiscordLocalPlayerSubsystem>();
			}
		}
	}
	return nullptr;
}

void UMSFDiscordFriendsService::OnRelationshipCreatedCallback(FDiscordUniqueID UserId, bool bIsDiscordRelationship)
{
	if (OnFriendsListUpdatedDelegate.IsBound())
	{
		OnFriendsListUpdatedDelegate.Broadcast(EMSFServiceType::Discord);
	}
}

void UMSFDiscordFriendsService::OnRelationshipDeletedCallback(FDiscordUniqueID UserId, bool bIsDiscordRelationship)
{
	if (OnFriendsListUpdatedDelegate.IsBound())
	{
		OnFriendsListUpdatedDelegate.Broadcast(EMSFServiceType::Discord);
	}
}

void UMSFDiscordFriendsService::OnUserUpdatedCallback(FDiscordUniqueID UserId)
{
	if (OnFriendsListUpdatedDelegate.IsBound())
	{
		OnFriendsListUpdatedDelegate.Broadcast(EMSFServiceType::Discord);
	}
}
