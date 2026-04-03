// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OnlineSubsystem.h"
#include "UObject/Object.h"
#include "Interfaces/MSFPresenceInterface.h"
#include "MSFEOSPresenceService.generated.h"

/**
 * 
 */
UCLASS()
class MSFEOS_API UMSFEOSPresenceService : public UObject, public IMSFPresenceInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;

	//~ Begin IMSFPresenceInterface
	virtual void UpdatePresence(const FMSFPresenceOptions& Options) override;
	virtual void ClearPresence() override;

	virtual FOnMSFUpdatePresenceComplete& GetOnUpdatePresenceCompleteDelegate() override
	{
		return OnUpdatePresenceCompleteDelegate;
	}

	virtual FOnMSFClearPresenceComplete& GetOnClearPresenceCompleteDelegate() override
	{
		return OnClearPresenceCompleteDelegate;
	}
	//~ End IMSFPresenceInterface

private:
	IOnlinePresencePtr GetPresenceInterface() const;
	FUniqueNetIdPtr GetLocalUserId() const;

	FOnMSFUpdatePresenceComplete OnUpdatePresenceCompleteDelegate;
	FOnMSFClearPresenceComplete OnClearPresenceCompleteDelegate;

	static constexpr int32 LocalUserIndex = 0;
};
