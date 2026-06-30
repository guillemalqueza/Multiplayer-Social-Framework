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
	/// Retrieves the EOS online presence interface.
	IOnlinePresencePtr GetPresenceInterface() const;
	
	/// Retrieves the local user's EOS unique ID.
	FUniqueNetIdPtr GetLocalUserId() const;

	/// Default local user index for EOS operations.
	static constexpr int32 LocalUserIndex = 0;
};
