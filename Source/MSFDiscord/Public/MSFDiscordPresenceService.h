// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "UObject/Object.h"
#include "Interfaces/MSFPresenceInterface.h"
#include "MSFDiscordPresenceService.generated.h"

/**
 * 
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordPresenceService : public UObject, public IMSFPresenceInterface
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
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	FOnMSFUpdatePresenceComplete OnUpdatePresenceCompleteDelegate;
	FOnMSFClearPresenceComplete OnClearPresenceCompleteDelegate;
};
