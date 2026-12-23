// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFDiscordAuthenticationService.h"

#include "DiscordPartnerSDKSettings.h"
#include "MSFLog.h"
#include "MSFTypes.h"

void UMSFDiscordAuthenticationService::Initialize()
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: Initialized"));
}

void UMSFDiscordAuthenticationService::Shutdown()
{
	if (bIsLoggedIn)
	{
		UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
		if (Discord && Discord->Client)
		{
			Discord->Client->EndCalls(FDiscordClientEndCallsCallback::CreateLambda([]()
			{
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: All calls ended on shutdown"));
			}));
			Discord->Client->Disconnect();
		}
	}

	CleanupDelegates();

	Super::Shutdown();

	CodeVerifier = nullptr;
	CachedAccessToken.Empty();
	CachedRefreshToken.Empty();
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: Shutdown"));
}

void UMSFDiscordAuthenticationService::CleanupDelegates()
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && bIsStatusDelegateBound)
	{
		Discord->OnStatusChanged.RemoveDynamic(this, &UMSFDiscordAuthenticationService::OnStatusChanged);
		bIsStatusDelegateBound = false;
	}
}

void UMSFDiscordAuthenticationService::Login(const FMSFLoginOptions& Options)
{
	if (bPendingLogin)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordAuthenticationService: Login already in progress"));
		return;
	}

	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Discord subsystem not available"));
		FMSFLoginResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.LocalUserNum = 0;
		FailResult.ServiceUsed = EMSFServiceType::Discord;
		FailResult.ErrorMessage = TEXT("Discord subsystem not available");
		OnLoginCompleteDelegate.Broadcast(FailResult);
		return;
	}

	if (Options.ExternalAuthType == TEXT("provisional:eos"))
	{
		if (Options.ExternalAuthToken.IsEmpty())
		{
			UE_LOG(LogMSFDiscord, Error,
				TEXT("MSFDiscordAuthenticationService: ExternalAuthToken is required for provisional account login"));
			OnLoginCompleteDelegate.Broadcast(FMSFLoginResult::MakeFail(
				EMSFServiceType::Discord, TEXT("ExternalAuthToken is required for provisional account login"), 0));
			return;
		}

		bPendingLogin = true;

		if (!bIsStatusDelegateBound)
		{
			Discord->OnStatusChanged.AddDynamic(this, &UMSFDiscordAuthenticationService::OnStatusChanged);
			bIsStatusDelegateBound = true;
		}

		UE_LOG(LogMSFDiscord, Log,
			TEXT("MSFDiscordAuthenticationService: Requesting provisional token with EOS identity"));

		const int64 AppId = UDiscordPartnerSDKSettings::Get()->GetApplicationIdInt64();

		Discord->Client->GetProvisionalToken(
			AppId,
			EDiscordAuthenticationExternalAuthType::EpicOnlineServicesAccessToken,
			Options.ExternalAuthToken,
			FDiscordClientTokenExchangeCallback::CreateUObject(
				this, &UMSFDiscordAuthenticationService::OnProvisionalTokenReceived)
		);
		return;
	}

	if (!bIsStatusDelegateBound)
	{
		Discord->OnStatusChanged.AddDynamic(this, &UMSFDiscordAuthenticationService::OnStatusChanged);
		bIsStatusDelegateBound = true;
	}

	bPendingLogin = true;

	if (!CachedRefreshToken.IsEmpty())
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: Logging in with cached refresh token"));
		Discord->Client->RefreshToken(
			UDiscordPartnerSDKSettings::Get()->GetApplicationIdInt64(), CachedRefreshToken,
			FDiscordClientTokenExchangeCallback::CreateUObject(
				this, &UMSFDiscordAuthenticationService::OnRefreshTokenReceived));
		return;
	}

	StartAuthorization();
}

void UMSFDiscordAuthenticationService::StartAuthorization()
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		bPendingLogin = false;
		CleanupDelegates();
		OnLoginCompleteDelegate.Broadcast(FMSFLoginResult::MakeFail(
			EMSFServiceType::Discord, TEXT("Discord subsystem not available"), 0));
		return;
	}

	CodeVerifier = Discord->Client->CreateAuthorizationCodeVerifier();

	UDiscordAuthorizationArgs* AuthArgs = NewObject<UDiscordAuthorizationArgs>();
	AuthArgs->Init();
	AuthArgs->SetClientId(UDiscordPartnerSDKSettings::Get()->GetApplicationIdInt64());
	AuthArgs->SetScopes(UDiscordClient::GetDefaultCommunicationScopes());
	AuthArgs->SetCodeChallenge(CodeVerifier->Challenge());

	Discord->Client->Authorize(
		AuthArgs,
		FDiscordClientAuthorizationCallback::CreateUObject(
			this, &UMSFDiscordAuthenticationService::OnAuthorizeCompleted)
	);
}

void UMSFDiscordAuthenticationService::Logout()
{
	if (bPendingLogout)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordAuthenticationService: Logout already in progress"));
		return;
	}

	if (!bIsLoggedIn)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordAuthenticationService: Cannot logout, user is not logged in"));

		FMSFLogoutResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.LocalUserNum = 0;
		FailResult.ServiceUsed = EMSFServiceType::Discord;
		OnLogoutCompleteDelegate.Broadcast(FailResult);
		return;
	}

	const UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Discord subsystem not available"));

		FMSFLogoutResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.LocalUserNum = 0;
		FailResult.ServiceUsed = EMSFServiceType::Discord;
		OnLogoutCompleteDelegate.Broadcast(FailResult);
		return;
	}

	bIsLoggedIn = false;
	CurrentUser = FMSFUserInfo();
	bPendingLogout = true;
	CachedRefreshToken.Empty();

	Discord->Client->Disconnect();
}

void UMSFDiscordAuthenticationService::OnProvisionalTokenReceived(UDiscordClientResult* Result, FString AccessToken,
	FString RefreshToken, EDiscordAuthorizationTokenType TokenType, int32 ExpiresIn, FString Scope)
{
	if (!Result->Successful())
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Provisional token failed: %s"),
			*Result->Error());
		bPendingLogin = false;
		CleanupDelegates();
		OnLoginCompleteDelegate.Broadcast(FMSFLoginResult::MakeFail(EMSFServiceType::Discord, Result->Error(), 0));
		return;
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: Provisional token received"));

	CachedAccessToken = AccessToken;

	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		bPendingLogin = false;
		CleanupDelegates();
		OnLoginCompleteDelegate.Broadcast(FMSFLoginResult::MakeFail(
			EMSFServiceType::Discord, TEXT("Discord client lost after provisional token received"), 0));
		return;
	}

	Discord->Client->UpdateToken(
		TokenType, AccessToken,
		FDiscordClientUpdateTokenCallback::CreateWeakLambda(this, [this](UDiscordClientResult* UpdateResult)
		{
			UDiscordLocalPlayerSubsystem* DiscordSubsystem = GetDiscordSubsystem();
			if (UpdateResult->Successful() && DiscordSubsystem && DiscordSubsystem->Client)
			{
				DiscordSubsystem->Client->Connect();
			}
			else if (UpdateResult->Successful())
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Discord client lost before Connect"));
				bPendingLogin = false;
				CleanupDelegates();
				OnLoginCompleteDelegate.Broadcast(FMSFLoginResult::MakeFail(
					EMSFServiceType::Discord, TEXT("Discord client lost before Connect"), 0));
			}
			else
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Token update failed: %s"),
					*UpdateResult->Error());
				bPendingLogin = false;
				CleanupDelegates();
				OnLoginCompleteDelegate.Broadcast(FMSFLoginResult::MakeFail(
					EMSFServiceType::Discord, UpdateResult->Error(), 0));
			}
		})
	);
}

void UMSFDiscordAuthenticationService::OnAuthorizeCompleted(UDiscordClientResult* Result, FString Code,
                                                            FString RedirectUri)
{
	if (!Result->Successful())
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Authorization failed: %s"), *Result->Error());
		bPendingLogin = false;
		CleanupDelegates();

		FMSFLoginResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.LocalUserNum = 0;
		FailResult.ServiceUsed = EMSFServiceType::Discord;
		FailResult.ErrorMessage = Result->Error();
		OnLoginCompleteDelegate.Broadcast(FailResult);
		return;
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: Authorization successful, exchanging token"));

	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client || !CodeVerifier)
	{
		bPendingLogin = false;
		CleanupDelegates();
		OnLoginCompleteDelegate.Broadcast(FMSFLoginResult::MakeFail(
			EMSFServiceType::Discord, TEXT("Discord client lost after authorization"), 0));
		return;
	}

	Discord->Client->GetToken(
		UDiscordPartnerSDKSettings::Get()->GetApplicationIdInt64(), Code, CodeVerifier->Verifier(), RedirectUri,
		FDiscordClientTokenExchangeCallback::CreateUObject(this, &UMSFDiscordAuthenticationService::OnTokenExchange)
	);
}

void UMSFDiscordAuthenticationService::OnTokenExchange(UDiscordClientResult* Result, FString AccessToken,
                                                       FString RefreshToken, EDiscordAuthorizationTokenType TokenType,
                                                       int32 ExpiresIn, FString Scope)
{
	if (!Result->Successful())
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Token exchange failed: %s"), *Result->Error());
		bPendingLogin = false;
		CleanupDelegates();

		FMSFLoginResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.LocalUserNum = 0;
		FailResult.ServiceUsed = EMSFServiceType::Discord;
		FailResult.ErrorMessage = Result->Error();
		OnLoginCompleteDelegate.Broadcast(FailResult);
		return;
	}

	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: Token obtained, updating client"));

	CachedAccessToken = AccessToken;
	if (!RefreshToken.IsEmpty())
	{
		CachedRefreshToken = RefreshToken;
	}

	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		bPendingLogin = false;
		CleanupDelegates();
		OnLoginCompleteDelegate.Broadcast(FMSFLoginResult::MakeFail(
			EMSFServiceType::Discord, TEXT("Discord client lost after token exchange"), 0));
		return;
	}

	Discord->Client->UpdateToken(
		TokenType, AccessToken,
		FDiscordClientUpdateTokenCallback::CreateWeakLambda(this, [this](UDiscordClientResult* UpdateResult)
		{
			UDiscordLocalPlayerSubsystem* DiscordSubsystem = GetDiscordSubsystem();
			if (UpdateResult->Successful() && DiscordSubsystem && DiscordSubsystem->Client)
			{
				DiscordSubsystem->Client->Connect();
			}
			else if (UpdateResult->Successful())
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Discord client lost before Connect"));
				bPendingLogin = false;
				CleanupDelegates();
				OnLoginCompleteDelegate.Broadcast(FMSFLoginResult::MakeFail(
					EMSFServiceType::Discord, TEXT("Discord client lost before Connect"), 0));
			}
			else
			{
				UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Token update failed: %s"),
				       *UpdateResult->Error());
				bPendingLogin = false;
				CleanupDelegates();

				FMSFLoginResult FailResult;
				FailResult.bWasSuccessful = false;
				FailResult.LocalUserNum = 0;
				FailResult.ServiceUsed = EMSFServiceType::Discord;
				FailResult.ErrorMessage = UpdateResult->Error();
				OnLoginCompleteDelegate.Broadcast(FailResult);
			}
		})
	);
}

void UMSFDiscordAuthenticationService::OnRefreshTokenReceived(UDiscordClientResult* Result, FString AccessToken,
	FString RefreshToken, EDiscordAuthorizationTokenType TokenType, int32 ExpiresIn, FString Scope)
{
	if (!Result || !Result->Successful())
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordAuthenticationService: Refresh token rejected (%s), authorizing again"),
		       Result ? *Result->Error() : TEXT("Unknown error"));
		CachedRefreshToken.Empty();
		StartAuthorization();
		return;
	}

	OnTokenExchange(Result, AccessToken, RefreshToken, TokenType, ExpiresIn, Scope);
}

void UMSFDiscordAuthenticationService::OnStatusChanged(EDiscordClientStatus Status, EDiscordClientError Error,
                                                       int32 ErrorDetail)
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: Status changed -> %s"),
	       *UEnum::GetValueAsString(Status));

	if (Status == EDiscordClientStatus::Ready && bPendingLogin)
	{
		bPendingLogin = false;
		bIsLoggedIn = true;

		UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
		UDiscordUserHandle* UserHandle = (Discord && Discord->Client) ? Discord->Client->GetCurrentUser() : nullptr;
		if (UserHandle)
		{
			CurrentUser.UserId = FMSFUserId(EMSFServiceType::Discord,
			                                FString::Printf(TEXT("%llu"), UserHandle->Id().Value));
			CurrentUser.DisplayName = UserHandle->DisplayName();
		}

		FMSFLoginResult LoginResult;
		LoginResult.bWasSuccessful = true;
		LoginResult.LocalUserNum = 0;
		LoginResult.ServiceUsed = EMSFServiceType::Discord;
		LoginResult.UserInfo = CurrentUser;
		LoginResult.AuthToken = CachedAccessToken;

		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: Login successful. User: %s"),
		       *CurrentUser.DisplayName);
		OnLoginCompleteDelegate.Broadcast(LoginResult);
	}
	else if (Status == EDiscordClientStatus::Disconnected && bPendingLogout)
	{
		bPendingLogout = false;
		CleanupDelegates();
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordAuthenticationService: Logout successful"));

		FMSFLogoutResult LogoutResult;
		LogoutResult.bWasSuccessful = true;
		LogoutResult.LocalUserNum = 0;
		LogoutResult.ServiceUsed = EMSFServiceType::Discord;

		OnLogoutCompleteDelegate.Broadcast(LogoutResult);
	}
	else if (Status == EDiscordClientStatus::Disconnected && bIsLoggedIn && !bPendingLogout)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordAuthenticationService: Connection lost (%s, detail %d)"),
		       *UEnum::GetValueAsString(Error), ErrorDetail);
		bIsLoggedIn = false;
		CurrentUser = FMSFUserInfo();
		CleanupDelegates();

		FMSFLogoutResult LogoutResult;
		LogoutResult.bWasSuccessful = true;
		LogoutResult.LocalUserNum = 0;
		LogoutResult.ServiceUsed = EMSFServiceType::Discord;
		OnLogoutCompleteDelegate.Broadcast(LogoutResult);
	}
	else if (Error != EDiscordClientError::None && bPendingLogin)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordAuthenticationService: Connection error: %s (Detail: %d)"),
		       *UEnum::GetValueAsString(Error), ErrorDetail);
		bPendingLogin = false;
		CleanupDelegates();

		FMSFLoginResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.LocalUserNum = 0;
		FailResult.ServiceUsed = EMSFServiceType::Discord;
		FailResult.ErrorMessage =
			FString::Printf(TEXT("%s (Detail: %d)"), *UEnum::GetValueAsString(Error), ErrorDetail);
		OnLoginCompleteDelegate.Broadcast(FailResult);
	}
}

UDiscordLocalPlayerSubsystem* UMSFDiscordAuthenticationService::GetDiscordSubsystem() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (const ULocalPlayer* LP = GameInstance->GetFirstGamePlayer())
			{
				return LP->GetSubsystem<UDiscordLocalPlayerSubsystem>();
			}
		}
	}
	return nullptr;
}
