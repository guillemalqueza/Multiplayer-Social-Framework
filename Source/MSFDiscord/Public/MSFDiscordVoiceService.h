// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "UObject/Object.h"
#include "Interfaces/MSFVoiceInterface.h"
#include "MSFDiscordVoiceService.generated.h"

/**
 * 
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordVoiceService : public UObject, public IMSFVoiceInterface
{
	GENERATED_BODY()
 
public:
	virtual void Initialize() override;
	virtual void Shutdown() override;
 
	//~ Begin IMSFVoiceInterface
	virtual void JoinVoice(const FMSFVoiceOptions& Options) override;
	virtual void LeaveVoice(FName SessionName) override;
	virtual void SetMuted(bool bMuted) override;
	virtual void SetDeafened(bool bDeafened) override;
	//~ End IMSFVoiceInterface
 
private:
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	FDiscordUniqueID ActiveLobbyId;
};
