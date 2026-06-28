// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "Services/Base/MSFPresenceServiceBase.h"
#include "MSFDiscordPresenceService.generated.h"

/**
 * 
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordPresenceService : public UMSFPresenceServiceBase
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;

	//~ Begin IMSFPresenceInterface
	virtual void UpdatePresence(const FMSFPresenceOptions& Options) override;
	virtual void ClearPresence() override;
	//~ End IMSFPresenceInterface

private:
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;
};
