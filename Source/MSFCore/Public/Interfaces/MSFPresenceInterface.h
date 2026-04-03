// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MSFTypes.h"
#include "MSFPresenceInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFPresenceInterface : public UInterface
{
	GENERATED_BODY()
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFUpdatePresenceComplete, const FMSFPresenceResult& /*Result*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFClearPresenceComplete, const FMSFPresenceResult& /*Result*/);

class MSFCORE_API IMSFPresenceInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize() = 0;
	virtual void Shutdown();

	virtual void UpdatePresence(const FMSFPresenceOptions& Options) = 0;

	virtual void ClearPresence() = 0;

	virtual FOnMSFUpdatePresenceComplete& GetOnUpdatePresenceCompleteDelegate()
	{
		return OnUpdatePresenceCompleteDelegate;
	}

	virtual FOnMSFClearPresenceComplete& GetOnClearPresenceCompleteDelegate()
	{
		return OnClearPresenceCompleteDelegate;
	}

protected:
	FOnMSFUpdatePresenceComplete OnUpdatePresenceCompleteDelegate;
	FOnMSFClearPresenceComplete OnClearPresenceCompleteDelegate;
};
