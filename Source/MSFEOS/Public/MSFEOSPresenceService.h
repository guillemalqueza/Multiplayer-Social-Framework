// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFEOSPresenceService.h
 * @brief EOS implementation of the MSF Presence service.
 */

#pragma once

#include "CoreMinimal.h"
#include "OnlineSubsystem.h"
#include "Services/Base/MSFPresenceServiceBase.h"
#include "MSFEOSPresenceService.generated.h"

/**
 * @class UMSFEOSPresenceService
 * @brief Handles rich presence updates using Epic Online Services.
 */
UCLASS()
class MSFEOS_API UMSFEOSPresenceService : public UMSFPresenceServiceBase
{
	GENERATED_BODY()

public:
	//~ Begin IMSFPresenceInterface
	virtual void Initialize() override;
	virtual void Shutdown() override;

	virtual void UpdatePresence(const FMSFPresenceOptions& Options) override;
	virtual void ClearPresence() override;
	//~ End IMSFPresenceInterface

private:
	/// Retrieves the Epic Account ID of the local user. Empty if not logged in or logged in without an Epic account.
	FString GetLocalEpicAccountId() const;

	/**
	 * @brief Replaces the whole presence of the local user and answers through the update or clear delegate.
	 *
	 * It uses the EOS SDK because OnlineSubsystemEOS only adds or overwrites presence data, it never removes it.
	 * @param StatusText Text shown to other users.
	 * @param Data Key-value data to publish. Data published before and missing here is removed.
	 * @param bIsClear True to answer through the clear delegate.
	 */
	void SendPresence(const FString& StatusText, const TMap<FString, FString>& Data, bool bIsClear);

	/// Broadcasts the result of a request. An empty error means success.
	void FinishRequest(bool bIsClear, const FString& ErrorMessage);

	/// Forgets the published data, because EOS resets the presence on logout.
	UFUNCTION()
	void HandleLogout(const FMSFLogoutResult& Result);

	/// Keys of the presence data currently published.
	TSet<FString> PublishedDataKeys;

	/// Default local user index for EOS operations.
	static constexpr int32 LocalUserIndex = 0;
};
