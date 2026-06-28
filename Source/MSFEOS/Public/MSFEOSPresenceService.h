// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OnlineSubsystem.h"
#include "Services/Base/MSFPresenceServiceBase.h"
#include "MSFEOSPresenceService.generated.h"

/**
 * 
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
	IOnlinePresencePtr GetPresenceInterface() const;
	FUniqueNetIdPtr GetLocalUserId() const;

	static constexpr int32 LocalUserIndex = 0;
};
