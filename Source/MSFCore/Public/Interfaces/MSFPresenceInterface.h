// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFPresenceInterface.h
 * @brief Interface for rich presence services.
 */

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

/// Delegate triggered when a presence update finishes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFUpdatePresenceComplete, const FMSFPresenceResult& /*Result*/);
/// Delegate triggered when clearing presence finishes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFClearPresenceComplete, const FMSFPresenceResult& /*Result*/);

/**
 * @class IMSFPresenceInterface
 * @brief Interface for managing rich presence.
 */
class MSFCORE_API IMSFPresenceInterface
{
	GENERATED_BODY()

public:
	/**
	 * @brief Updates the user's rich presence information.
	 * @param Options The presence data to set.
	 */
	virtual void UpdatePresence(const FMSFPresenceOptions& Options) = 0;

	/**
	 * @brief Clears the user's rich presence information.
	 */
	virtual void ClearPresence() = 0;

	/// Gets the delegate triggered upon presence update completion.
	virtual FOnMSFUpdatePresenceComplete& GetOnUpdatePresenceCompleteDelegate() = 0;
	/// Gets the delegate triggered upon clearing presence completion.
	virtual FOnMSFClearPresenceComplete& GetOnClearPresenceCompleteDelegate() = 0;
};
