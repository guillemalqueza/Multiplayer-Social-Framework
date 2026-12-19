// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFDiscordAuthenticationService.h
 * @brief Discord implementation of the MSF Authentication service.
 */

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "Services/Base/MSFAuthenticationServiceBase.h"
#include "MSFDiscordAuthenticationService.generated.h"

/**
 * @class UMSFDiscordAuthenticationService
 * @brief Handles user authentication using the Discord Social SDK.
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordAuthenticationService : public UMSFAuthenticationServiceBase
{
	GENERATED_BODY()

public:
	//~ Begin IMSFAuthenticationInterface
	virtual void Initialize() override;
	virtual void Shutdown() override;

	virtual void Login(const FMSFLoginOptions& Options) override;
	virtual void Logout() override;
	//~ End IMSFAuthenticationInterface

private:
	/// Callback triggered when the Discord client status changes.
	UFUNCTION()
	void OnStatusChanged(EDiscordClientStatus Status, EDiscordClientError Error, int32 ErrorDetail);

	/// Callback triggered when Discord authorization completes.
	void OnAuthorizeCompleted(UDiscordClientResult* Result, FString Code, FString RedirectUri);

	/// Callback triggered when token exchange completes.
	void OnTokenExchange(UDiscordClientResult* Result, FString AccessToken, FString RefreshToken, EDiscordAuthorizationTokenType TokenType, int32 ExpiresIn, FString Scope);

	/// Callback triggered when a cached refresh token has been exchanged for a new access token.
	void OnRefreshTokenReceived(UDiscordClientResult* Result, FString AccessToken, FString RefreshToken, EDiscordAuthorizationTokenType TokenType, int32 ExpiresIn, FString Scope);

	/// Starts the interactive OAuth2 authorization.
	void StartAuthorization();

	/// Callback triggered when a provisional token is received.
	void OnProvisionalTokenReceived(UDiscordClientResult* Result, FString AccessToken, FString RefreshToken, EDiscordAuthorizationTokenType TokenType, int32 ExpiresIn, FString Scope);

	/// Retrieves the Discord local player subsystem.
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	/// Unbinds active delegates.
	void CleanupDelegates();

	/// True if the status changed delegate is currently bound.
	bool bIsStatusDelegateBound = false;

	/// Cached authorization token.
	FString CachedAccessToken;

	/// Refresh token of the last OAuth2 login, used to log in again without user interaction.
	FString CachedRefreshToken;

	/// Discord authorization code verifier instance.
	UPROPERTY()
	TObjectPtr<UDiscordAuthorizationCodeVerifier> CodeVerifier;
};
