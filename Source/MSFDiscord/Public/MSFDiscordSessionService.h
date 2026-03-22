// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "UObject/Object.h"
#include "Interfaces/MSFSessionInterface.h"
#include "MSFDiscordSessionService.generated.h"

UCLASS()
class MSFDISCORD_API UMSFDiscordSessionService : public UObject, public IMSFSessionInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;

	//~ Begin IMSFSessionInterface
	virtual void CreateSession(const FMSFCreateSessionOptions& Options) override;
	virtual void DestroySession(FName SessionName) override;
	virtual void JoinSession(const FMSFJoinSessionOptions& Options) override;
	virtual void LeaveSession(FName SessionName) override;
	//~ End IMSFSessionInterface


private:
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	void LeaveLobbyInternal(FOnMSFSessionComplete& Delegate, const TCHAR* ActionName) const;
};
