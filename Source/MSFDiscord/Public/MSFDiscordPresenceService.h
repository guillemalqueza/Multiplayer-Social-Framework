// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFDiscordPresenceService.h
 * @brief Discord implementation of the MSF Presence service.
 */

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "Services/Base/MSFPresenceServiceBase.h"
#include "MSFDiscordPresenceService.generated.h"

/**
 * @class UMSFDiscordPresenceService
 * @brief Handles rich presence updates using the Discord Social SDK.
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordPresenceService : public UMSFPresenceServiceBase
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
	/// Retrieves the Discord local player subsystem.
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;
};
