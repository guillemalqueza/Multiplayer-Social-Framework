// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFServiceBase.h
 * @brief Base class for all MSF services.
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MSFServiceBase.generated.h"

/**
 * @class UMSFServiceBase
 * @brief Abstract base class for Multiplayer Social Framework services.
 */
UCLASS(Abstract)
class MSFCORE_API UMSFServiceBase : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * @brief Initializes the service.
	 */
	virtual void Initialize() PURE_VIRTUAL(UMSFServiceBase::Initialize, );

	/**
	 * @brief Shuts down the service and cleans up resources.
	 */
	virtual void Shutdown() PURE_VIRTUAL(UMSFServiceBase::Shutdown, );
};
