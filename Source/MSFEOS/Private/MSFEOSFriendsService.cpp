// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFEOSFriendsService.h"

#include "MSFGameInstanceSubsystem.h"
#include "MSFLog.h"
#include "MSFTypes.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UMSFEOSFriendsService::Initialize()
{
	if (UMSFGameInstanceSubsystem* Subsystem = Cast<UMSFGameInstanceSubsystem>(GetOuter()))
	{
		Subsystem->OnLoginComplete.AddDynamic(this, &UMSFEOSFriendsService::BindEOSCallbacks);
		Subsystem->OnLogoutComplete.AddDynamic(this, &UMSFEOSFriendsService::UnbindEOSCallbacks);
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSFriendsService: Initialized using Unreal OSS"));
}

void UMSFEOSFriendsService::Shutdown()
{
	UnbindEOSCallbacks(0);
	bFriendsListUpdatePending = false;

	Super::Shutdown();
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSFriendsService: Shutdown"));
}

void UMSFEOSFriendsService::BindEOSCallbacks(int32 LocalUserNum)
{
	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (!FriendsInterface.IsValid()) return;

	UnbindEOSCallbacks(LocalUserNum);

	FriendsChangeDelegateHandle = FriendsInterface->AddOnFriendsChangeDelegate_Handle(
		LocalUserNum,
		FOnFriendsChangeDelegate::CreateUObject(this, &UMSFEOSFriendsService::OnFriendsChangeReceived, LocalUserNum)
	);

	if (const IOnlinePresencePtr PresenceInterface = GetOnlinePresenceInterface())
	{
		PresenceReceivedDelegateHandle = PresenceInterface->AddOnPresenceReceivedDelegate_Handle(
			FOnPresenceReceivedDelegate::CreateUObject(this, &UMSFEOSFriendsService::OnPresenceReceived));
	}

	QueryFriendsList(LocalUserNum, FOnQueryFriendsComplete());
}

void UMSFEOSFriendsService::UnbindEOSCallbacks(int32 LocalUserNum)
{
	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (FriendsInterface.IsValid() && FriendsChangeDelegateHandle.IsValid())
	{
		FriendsInterface->ClearOnFriendsChangeDelegate_Handle(LocalUserNum, FriendsChangeDelegateHandle);
		FriendsChangeDelegateHandle.Reset();
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSFriendsService: Unbound EOS OSS delegates for LocalUser: %d"), LocalUserNum);
	}

	const IOnlinePresencePtr PresenceInterface = GetOnlinePresenceInterface();
	if (PresenceInterface.IsValid() && PresenceReceivedDelegateHandle.IsValid())
	{
		PresenceInterface->ClearOnPresenceReceivedDelegate_Handle(PresenceReceivedDelegateHandle);
		PresenceReceivedDelegateHandle.Reset();
	}
}

void UMSFEOSFriendsService::BindEOSCallbacks(const FMSFLoginResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::EOS)
	{
		BindEOSCallbacks(Result.LocalUserNum);
	}
}

void UMSFEOSFriendsService::UnbindEOSCallbacks(const FMSFLogoutResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::EOS)
	{
		UnbindEOSCallbacks(Result.LocalUserNum);
		NotifyFriendsListUpdated();
	}
}

void UMSFEOSFriendsService::OnFriendsChangeReceived(int32 LocalUserNum)
{
	UE_LOG(LogMSFEOS, Log,
	       TEXT("MSFEOSFriendsService: Real-time friend change notification received from EOS OSS for LocalUser: %d"),
	       LocalUserNum);

	NotifyFriendsListUpdated();
}

void UMSFEOSFriendsService::OnPresenceReceived(const FUniqueNetId& UserId, const TSharedRef<FOnlineUserPresence>& Presence)
{
	UE_LOG(LogMSFEOS, Verbose, TEXT("MSFEOSFriendsService: Presence of %s changed to %s"), *UserId.ToDebugString(),
	       EOnlinePresenceState::ToString(Presence->Status.State));

	NotifyFriendsListUpdated();
}

void UMSFEOSFriendsService::NotifyFriendsListUpdated()
{
	if (bFriendsListUpdatePending)
	{
		return;
	}

	bFriendsListUpdatePending = true;
	RunOnNextTick([WeakThis = TWeakObjectPtr<UMSFEOSFriendsService>(this)]()
	{
		if (WeakThis.IsValid() && WeakThis->bFriendsListUpdatePending)
		{
			WeakThis->bFriendsListUpdatePending = false;
			WeakThis->OnFriendsListUpdatedDelegate.Broadcast(EMSFServiceType::EOS);
		}
	});
}

void UMSFEOSFriendsService::RunOnNextTick(TFunction<void()> Action) const
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(MoveTemp(Action));
	}
	else
	{
		Action();
	}
}

void UMSFEOSFriendsService::QueryFriendsList(int32 LocalUserNum, const FOnQueryFriendsComplete& OnComplete)
{
	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (!FriendsInterface.IsValid())
	{
		OnComplete.ExecuteIfBound(LocalUserNum, false, TEXT("EOS Friends Interface not available."));
		return;
	}

	FString ListName = TEXT("Default");

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSFriendsService: Querying friends list asynchronously for LocalUser: %d"),
	       LocalUserNum);

	FriendsInterface->ReadFriendsList(
		LocalUserNum,
		ListName,
		FOnReadFriendsListComplete::CreateLambda(
			[WeakThis = TWeakObjectPtr<UMSFEOSFriendsService>(this), OnComplete](int32 InLocalUserNum, bool bWasSuccessful, const FString& InListName,
							   const FString& ErrorStr)
			{
				if (!WeakThis.IsValid())
				{
					return;
				}

				if (bWasSuccessful)
				{
					UE_LOG(LogMSFEOS, Log,
					       TEXT("MSFEOSFriendsService: Async QueryFriendsList completed successfully for LocalUser: %d"),
					       InLocalUserNum);
					WeakThis->NotifyFriendsListUpdated();
				}
				else
				{
					UE_LOG(LogMSFEOS, Error,
					       TEXT("MSFEOSFriendsService: Async QueryFriendsList failed for LocalUser: %d. Error: %s"),
					       InLocalUserNum, *ErrorStr);
				}

				WeakThis->RunOnNextTick([OnComplete, InLocalUserNum, bWasSuccessful, ErrorStr]()
				{
					OnComplete.ExecuteIfBound(InLocalUserNum, bWasSuccessful, ErrorStr);
				});
			})
	);
}

TArray<FMSFFriendInfo> UMSFEOSFriendsService::GetFriendsList(int32 LocalUserNum) const
{
	TArray<FMSFFriendInfo> ResultList;

	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (!FriendsInterface.IsValid()) return ResultList;

	TArray<TSharedRef<FOnlineFriend>> OSSFriends;
	FriendsInterface->GetFriendsList(LocalUserNum, TEXT("Default"), OSSFriends);

	for (const TSharedRef<FOnlineFriend>& FriendRef : OSSFriends)
	{
		FMSFFriendInfo Info;

		Info.UserId = FMSFUserId(EMSFServiceType::EOS, FriendRef->GetUserId()->ToString());
		Info.DisplayName = FriendRef->GetDisplayName();
		Info.Username = FriendRef->GetRealName();

		switch (FriendRef->GetPresence().Status.State)
		{
		case EOnlinePresenceState::Online:
			Info.Status = EMSFFriendStatus::Online;
			break;
		case EOnlinePresenceState::Away:
		case EOnlinePresenceState::ExtendedAway:
			Info.Status = EMSFFriendStatus::Idle;
			break;
		case EOnlinePresenceState::DoNotDisturb:
			Info.Status = EMSFFriendStatus::DoNotDisturb;
			break;
		case EOnlinePresenceState::Offline:
		default:
			Info.Status = EMSFFriendStatus::Offline;
			break;
		}

		if (Info.Status != EMSFFriendStatus::Offline && FriendRef->GetPresence().bIsPlayingThisGame)
		{
			Info.Status = EMSFFriendStatus::PlayingThisGame;
		}

		switch (FriendRef->GetInviteStatus())
		{
		case EInviteStatus::Accepted:
			Info.Relationship = EMSFFriendRelationship::Friend;
			break;
		case EInviteStatus::PendingInbound:
			Info.Relationship = EMSFFriendRelationship::PendingIncoming;
			break;
		case EInviteStatus::PendingOutbound:
			Info.Relationship = EMSFFriendRelationship::PendingOutgoing;
			break;
		case EInviteStatus::Blocked:
			Info.Relationship = EMSFFriendRelationship::Blocked;
			break;
		default:
			Info.Relationship = EMSFFriendRelationship::None;
			break;
		}

		ResultList.Add(Info);
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSFriendsService: Retrieved %d friends for LocalUser: %d"), ResultList.Num(),
		LocalUserNum);

	return ResultList;
}

FUniqueNetIdPtr UMSFEOSFriendsService::ParseEOSId(const FMSFUserId& UserId) const
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld(), TEXT("EOS"));
	if (Subsystem && Subsystem->GetIdentityInterface())
	{
		return Subsystem->GetIdentityInterface()->CreateUniquePlayerId(UserId.GetPlatformId());
	}

	return nullptr;
}

void UMSFEOSFriendsService::SendFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		bool bIsGameFriendOnly, const FOnFriendActionComplete& OnComplete)
{
	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (!FriendsInterface.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("EOS Friends Interface not available."));
		return;
	}

	FUniqueNetIdPtr TargetNetId = ParseEOSId(TargetUserId);
	if (!TargetNetId.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("Invalid EOS User ID."));
		return;
	}

	const TSharedRef<bool> bAnswered = MakeShared<bool>(false);
	const bool bStarted = FriendsInterface->SendInvite(LocalUserNum, *TargetNetId, TEXT("Default"),
		FOnSendInviteComplete::CreateLambda(
			[OnComplete, bAnswered](int32 InLocalUserNum, bool bWasSuccessful, const FUniqueNetId& FriendId,
			             const FString& InListName, const FString& ErrorStr)
			{
				*bAnswered = true;
				OnComplete.ExecuteIfBound(bWasSuccessful, ErrorStr);
			})
	);

	if (!bStarted && !*bAnswered)
	{
		OnComplete.ExecuteIfBound(false, TEXT("Failed to start SendInvite task."));
	}
}

void UMSFEOSFriendsService::AcceptFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (!FriendsInterface.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("EOS Friends Interface not available."));
		return;
	}

	FUniqueNetIdPtr TargetNetId = ParseEOSId(TargetUserId);
	if (!TargetNetId.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("Invalid EOS User ID."));
		return;
	}

	const TSharedRef<bool> bAnswered = MakeShared<bool>(false);
	const bool bStarted = FriendsInterface->AcceptInvite(LocalUserNum, *TargetNetId, TEXT("Default"),
		FOnAcceptInviteComplete::CreateLambda(
			[OnComplete, bAnswered](int32 InLocalUserNum, bool bWasSuccessful, const FUniqueNetId& FriendId,
			             const FString& InListName, const FString& ErrorStr)
			{
				*bAnswered = true;
				OnComplete.ExecuteIfBound(bWasSuccessful, ErrorStr);
			})
	);

	if (!bStarted && !*bAnswered)
	{
		OnComplete.ExecuteIfBound(false, TEXT("Failed to start AcceptInvite task."));
	}
}

void UMSFEOSFriendsService::RejectFriendRequest(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (!FriendsInterface.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("EOS Friends Interface not available."));
		return;
	}

	FUniqueNetIdPtr TargetNetId = ParseEOSId(TargetUserId);
	if (!TargetNetId.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("Invalid EOS User ID."));
		return;
	}

	if (!FriendsInterface->RejectInvite(LocalUserNum, *TargetNetId, TEXT("Default")))
	{
		OnComplete.ExecuteIfBound(false, TEXT("Failed to start RejectInvite task."));
		return;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSFriendsService: Friend request rejection sent for %s"), *TargetNetId->ToString());
	RunOnNextTick([OnComplete]()
	{
		OnComplete.ExecuteIfBound(true, FString());
	});
}

void UMSFEOSFriendsService::RemoveFriend(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (!FriendsInterface.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("EOS Friends Interface not available."));
		return;
	}

	FUniqueNetIdPtr TargetNetId = ParseEOSId(TargetUserId);
	if (!TargetNetId.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("Invalid EOS User ID."));
		return;
	}

	TSharedPtr<FDelegateHandle> DelegateHandle = MakeShared<FDelegateHandle>();
	*DelegateHandle = FriendsInterface->AddOnDeleteFriendCompleteDelegate_Handle(LocalUserNum,
		FOnDeleteFriendCompleteDelegate::CreateLambda(
			[WeakThis = TWeakObjectPtr<UMSFEOSFriendsService>(this), OnComplete, TargetNetId, FriendsInterface, DelegateHandle, LocalUserNum]
		(int32 InLocalUserNum, bool bWasSuccessful, const FUniqueNetId& FriendId, const FString& InListName,
		 const FString& ErrorStr)
			{
				if (FriendId == *TargetNetId)
				{
					if (bWasSuccessful)
					{
						UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSFriendsService: Friend %s removed successfully"),
							*FriendId.ToString());
					}
					else
					{
						UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSFriendsService: Failed to remove friend: %s"), *ErrorStr);
					}

					if (WeakThis.IsValid())
					{
						WeakThis->RunOnNextTick([OnComplete, bWasSuccessful, ErrorStr, FriendsInterface, LocalUserNum, Handle = *DelegateHandle]() mutable
						{
							FriendsInterface->ClearOnDeleteFriendCompleteDelegate_Handle(LocalUserNum, Handle);
							OnComplete.ExecuteIfBound(bWasSuccessful, ErrorStr);
						});
					}
				}
			})
	);

	if (!FriendsInterface->DeleteFriend(LocalUserNum, *TargetNetId, TEXT("Default")))
	{
		FriendsInterface->ClearOnDeleteFriendCompleteDelegate_Handle(LocalUserNum, *DelegateHandle);
		OnComplete.ExecuteIfBound(false, TEXT("Failed to start DeleteFriend task."));
	}
}

void UMSFEOSFriendsService::BlockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (!FriendsInterface.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("EOS Friends Interface not available."));
		return;
	}

	FUniqueNetIdPtr TargetNetId = ParseEOSId(TargetUserId);
	if (!TargetNetId.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("Invalid EOS User ID."));
		return;
	}

	TSharedPtr<FDelegateHandle> DelegateHandle = MakeShared<FDelegateHandle>();
	*DelegateHandle = FriendsInterface->AddOnBlockedPlayerCompleteDelegate_Handle(LocalUserNum,
		FOnBlockedPlayerCompleteDelegate::CreateLambda(
			[WeakThis = TWeakObjectPtr<UMSFEOSFriendsService>(this), OnComplete, TargetNetId, FriendsInterface, DelegateHandle, LocalUserNum]
		(int32 InLocalUserNum, bool bWasSuccessful, const FUniqueNetId& UniqueId, const FString& InListName,
		 const FString& ErrorStr)
			{
				if (UniqueId == *TargetNetId)
				{
					if (bWasSuccessful)
					{
						UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSFriendsService: User %s blocked successfully"),
							*UniqueId.ToString());
					}
					else
					{
						UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSFriendsService: Failed to block user: %s"), *ErrorStr);
					}

					if (WeakThis.IsValid())
					{
						WeakThis->RunOnNextTick([OnComplete, bWasSuccessful, ErrorStr, FriendsInterface, LocalUserNum, Handle = *DelegateHandle]() mutable
						{
							FriendsInterface->ClearOnBlockedPlayerCompleteDelegate_Handle(LocalUserNum, Handle);
							OnComplete.ExecuteIfBound(bWasSuccessful, ErrorStr);
						});
					}
				}
			})
	);

	if (!FriendsInterface->BlockPlayer(LocalUserNum, *TargetNetId))
	{
		FriendsInterface->ClearOnBlockedPlayerCompleteDelegate_Handle(LocalUserNum, *DelegateHandle);
		OnComplete.ExecuteIfBound(false, TEXT("Failed to start BlockPlayer task."));
	}
}

void UMSFEOSFriendsService::UnblockUser(int32 LocalUserNum, const FMSFUserId& TargetUserId,
		const FOnFriendActionComplete& OnComplete)
{
	IOnlineFriendsPtr FriendsInterface = GetOnlineFriendsInterface();
	if (!FriendsInterface.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("EOS Friends Interface not available."));
		return;
	}

	FUniqueNetIdPtr TargetNetId = ParseEOSId(TargetUserId);
	if (!TargetNetId.IsValid())
	{
		OnComplete.ExecuteIfBound(false, TEXT("Invalid EOS User ID."));
		return;
	}

	TSharedPtr<FDelegateHandle> DelegateHandle = MakeShared<FDelegateHandle>();
	*DelegateHandle = FriendsInterface->AddOnUnblockedPlayerCompleteDelegate_Handle(LocalUserNum,
		FOnUnblockedPlayerCompleteDelegate::CreateLambda(
			[WeakThis = TWeakObjectPtr<UMSFEOSFriendsService>(this), OnComplete, TargetNetId, FriendsInterface, DelegateHandle, LocalUserNum]
		(int32 InLocalUserNum, bool bWasSuccessful, const FUniqueNetId& UniqueId, const FString& InListName,
		 const FString& ErrorStr)
			{
				if (UniqueId == *TargetNetId)
				{
					if (bWasSuccessful)
					{
						UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSFriendsService: User %s unblocked successfully"),
							*UniqueId.ToString());
					}
					else
					{
						UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSFriendsService: Failed to unblock user: %s"), *ErrorStr);
					}

					if (WeakThis.IsValid())
					{
						WeakThis->RunOnNextTick([OnComplete, bWasSuccessful, ErrorStr, FriendsInterface, LocalUserNum, Handle = *DelegateHandle]() mutable
						{
							FriendsInterface->ClearOnUnblockedPlayerCompleteDelegate_Handle(LocalUserNum, Handle);
							OnComplete.ExecuteIfBound(bWasSuccessful, ErrorStr);
						});
					}
				}
			})
	);

	if (!FriendsInterface->UnblockPlayer(LocalUserNum, *TargetNetId))
	{
		FriendsInterface->ClearOnUnblockedPlayerCompleteDelegate_Handle(LocalUserNum, *DelegateHandle);
		OnComplete.ExecuteIfBound(false, TEXT("Failed to start UnblockPlayer task."));
	}
}

IOnlineFriendsPtr UMSFEOSFriendsService::GetOnlineFriendsInterface() const
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld(), TEXT("EOS"));
	if (Subsystem)
	{
		return Subsystem->GetFriendsInterface();
	}
	return nullptr;
}

IOnlinePresencePtr UMSFEOSFriendsService::GetOnlinePresenceInterface() const
{
	const IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld(), TEXT("EOS"));
	return Subsystem ? Subsystem->GetPresenceInterface() : nullptr;
}
