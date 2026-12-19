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

	/// Party id used while the player is not in a lobby, generated once.
	FString SoloPartyId;

	/// Builds the activity from Options and sends it to Discord.
	/// @param bBroadcastResult False for internal re-sends, which must not fire OnUpdatePresenceComplete.
	void SendPresence(const FMSFPresenceOptions& Options, bool bBroadcastResult);

	/// Starts listening to Discord client status changes, once.
	void BindStatusChanged(UDiscordLocalPlayerSubsystem* Discord);

	/**
	 * @brief Re-sends the last presence after the client reconnects.
	 *
	 * Discord drops the activity when the connection is lost, so without this the join secret is gone
	 * and SendActivityInvite fails with "Activity Missing" until the game updates the presence again.
	 */
	UFUNCTION()
	void OnDiscordStatusChanged(EDiscordClientStatus Status, EDiscordClientError Error, int32 ErrorDetail);

	/// Last presence set with UpdatePresence, re-sent after a reconnection.
	FMSFPresenceOptions LastPresenceOptions;

	/// True while LastPresenceOptions holds a presence that ClearPresence has not removed.
	bool bHasPresence = false;

	/// True after the client left the Ready state, so the next Ready is a reconnection.
	bool bReconnecting = false;

	/// Discord subsystem whose status changes this service listens to.
	TWeakObjectPtr<UDiscordLocalPlayerSubsystem> BoundDiscord;
};
