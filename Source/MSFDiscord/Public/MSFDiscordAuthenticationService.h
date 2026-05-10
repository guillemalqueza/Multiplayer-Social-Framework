// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "UObject/Object.h"
#include "Interfaces/MSFAuthenticationInterface.h"
#include "MSFDiscordAuthenticationService.generated.h"

/**
 * 
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordAuthenticationService : public UObject, public IMSFAuthenticationInterface
{
	GENERATED_BODY()

public:
	//~ Begin IMSFAuthenticationInterface
	virtual void Initialize() override;
	virtual void Shutdown() override;
	virtual void Login(const FMSFLoginOptions& Options) override;
	virtual void Logout() override;
	virtual FOnMSFLoginComplete& GetOnLoginCompleteDelegate() override { return OnLoginComplete; }
	virtual FOnMSFLogoutComplete& GetOnLogoutCompleteDelegate() override { return OnLogoutComplete; }
	//~ End IMSFAuthenticationInterface

private:
	UFUNCTION()
	void OnStatusChanged(EDiscordClientStatus Status, EDiscordClientError Error, int32 ErrorDetail);

	void OnAuthorizeCompleted(UDiscordClientResult* Result, FString Code, FString RedirectUri);
	void OnTokenExchange(UDiscordClientResult* Result, FString AccessToken, FString RefreshToken,
	                     EDiscordAuthorizationTokenType TokenType, int32 ExpiresIn, FString Scope);
	void OnProvisionalTokenReceived(UDiscordClientResult* Result, FString AccessToken, FString RefreshToken,
									EDiscordAuthorizationTokenType TokenType, int32 ExpiresIn, FString Scope);

	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;
	void CleanupDelegates();

	FOnMSFLoginComplete OnLoginComplete;
	FOnMSFLogoutComplete OnLogoutComplete;

	bool bIsStatusDelegateBound = false;

	FString CachedAccessToken;

	UPROPERTY()
	TObjectPtr<UDiscordAuthorizationCodeVerifier> CodeVerifier;
};
