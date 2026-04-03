// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFEOSPresenceService.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "MSFLog.h"
#include "Interfaces/OnlinePresenceInterface.h"

void UMSFEOSPresenceService::Initialize()
{
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Initialized"));
}

void UMSFEOSPresenceService::Shutdown()
{
	IMSFPresenceInterface::Shutdown();
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Shutdown"));
}

IOnlinePresencePtr UMSFEOSPresenceService::GetPresenceInterface() const
{
	if (const IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM))
	{
		return OnlineSub->GetPresenceInterface();
	}
	return nullptr;
}

FUniqueNetIdPtr UMSFEOSPresenceService::GetLocalUserId() const
{
	if (const IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM))
	{
		if (const IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
		{
			return Identity->GetUniquePlayerId(LocalUserIndex);
		}
	}
	return nullptr;
}

void UMSFEOSPresenceService::UpdatePresence(const FMSFPresenceOptions& Options)
{
	const IOnlinePresencePtr PresenceInterface = GetPresenceInterface();
	const FUniqueNetIdPtr UserId = GetLocalUserId();

	if (!PresenceInterface.IsValid() || !UserId.IsValid())
	{
		UE_LOG(LogMSFEOS, Warning,
			TEXT("MSFEOSPresenceService: EOS presence interface or user id is not available."));
		OnUpdatePresenceCompleteDelegate.Broadcast(
			FMSFPresenceResult::MakeFail(EMSFServiceType::EOS,
		TEXT("EOS presence interface not available or user not logged in.")));
		return;
	}

	FOnlineUserPresenceStatus Status;
	Status.State = EOnlinePresenceState::Online;
	Status.StatusStr = Options.StatusText;

	if (!Options.Details.IsEmpty())
	{
		Status.Properties.Add(TEXT("details"), FVariantData(Options.Details));
	}
	if (!Options.JoinSecret.IsEmpty())
	{
		Status.Properties.Add(TEXT("join_secret"), FVariantData(Options.JoinSecret));
	}
	Status.Properties.Add(TEXT("party_size"),
	                      FVariantData(FString::Printf(TEXT("%d/%d"), Options.PartyCurrentSize, Options.PartyMaxSize)));

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Setting presence: \"%s\" (%d/%d)"),
	       *Options.StatusText, Options.PartyCurrentSize, Options.PartyMaxSize);

	TWeakObjectPtr WeakThis(this);
	PresenceInterface->SetPresence(
		*UserId,
		Status,
		IOnlinePresence::FOnPresenceTaskCompleteDelegate::CreateLambda(
			[WeakThis](const FUniqueNetId& /*UserId*/, bool bWasSuccessful)
			{
				if (!WeakThis.IsValid()) return;

				if (bWasSuccessful)
				{
					UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Presence updated successfully"));
					FMSFPresenceResult Result;
					Result.bWasSuccessful = true;
					Result.ServiceUsed = EMSFServiceType::EOS;
					WeakThis->OnUpdatePresenceCompleteDelegate.Broadcast(Result);
				}
				else
				{
					UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSPresenceService: Failed to update presence"));
					WeakThis->OnUpdatePresenceCompleteDelegate.Broadcast(
						FMSFPresenceResult::MakeFail(EMSFServiceType::EOS, TEXT("SetPresence failed.")));
				}
			}
		)
	);
}

void UMSFEOSPresenceService::ClearPresence()
{
	const IOnlinePresencePtr PresenceInterface = GetPresenceInterface();
	const FUniqueNetIdPtr UserId = GetLocalUserId();

	if (!PresenceInterface.IsValid() || !UserId.IsValid())
	{
		UE_LOG(LogMSFEOS, Warning,
		       TEXT("MSFEOSPresenceService: EOS presence interface or user id not available."));
		OnClearPresenceCompleteDelegate.Broadcast(
			FMSFPresenceResult::MakeFail(EMSFServiceType::EOS,
				TEXT("EOS presence interface not available or user not logged in.")));
		return;
	}

	FOnlineUserPresenceStatus Status;
	Status.State = EOnlinePresenceState::Online;
	Status.StatusStr = TEXT("");

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Clearing presence"));

	TWeakObjectPtr WeakThis(this);
	PresenceInterface->SetPresence(
		*UserId,
		Status,
		IOnlinePresence::FOnPresenceTaskCompleteDelegate::CreateLambda(
			[WeakThis](const FUniqueNetId& /*UserId*/, bool bWasSuccessful)
			{
				if (!WeakThis.IsValid()) return;

				if (bWasSuccessful)
				{
					UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Presence cleared successfully"));
					FMSFPresenceResult Result;
					Result.bWasSuccessful = true;
					Result.ServiceUsed = EMSFServiceType::EOS;
					WeakThis->OnClearPresenceCompleteDelegate.Broadcast(Result);
				}
				else
				{
					UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSPresenceService: Failed to clear presence"));
					WeakThis->OnClearPresenceCompleteDelegate.Broadcast(
						FMSFPresenceResult::MakeFail(EMSFServiceType::EOS, TEXT("SetPresence (clear) failed.")));
				}
			}
		)
	);
}
