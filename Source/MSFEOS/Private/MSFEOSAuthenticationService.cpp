// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFEOSAuthenticationService.h"
#include "OnlineSubsystem.h"
#include "MSFEOSSessionService.h"
#include "MSFLog.h"
#include "OnlineSubsystemUtils.h"

void UMSFEOSAuthenticationService::Initialize()
{
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: Initialized"));
}

void UMSFEOSAuthenticationService::Shutdown()
{
	if (const IOnlineIdentityPtr IdentityInterface = GetEOSIdentity())
	{
		IdentityInterface->ClearOnLoginCompleteDelegate_Handle(LocalUserIndex, LoginDelegateHandle);
		IdentityInterface->ClearOnLogoutCompleteDelegate_Handle(LocalUserIndex, LogoutDelegateHandle);
	}
	UnbindLoginStatusChanged();
	bPendingLogin = false;
	bPendingLogout = false;

	Super::Shutdown();
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: Shutdown"));
}

IOnlineIdentityPtr UMSFEOSAuthenticationService::GetEOSIdentity() const
{
	if (const IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM))
	{
		return OnlineSub->GetIdentityInterface();
	}
	return nullptr;
}

void UMSFEOSAuthenticationService::Login(const FMSFLoginOptions& Options)
{
	if (bPendingLogin)
	{
		UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSAuthenticationService: Login already in progress"));
		return;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: Starting login"));

	IOnlineIdentityPtr IdentityInterface = GetEOSIdentity();
	if (!IdentityInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSAuthenticationService: Identity interface not available"));
		FMSFLoginResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.LocalUserNum = LocalUserIndex;
		FailResult.ServiceUsed = EMSFServiceType::EOS;
		FailResult.ErrorMessage = TEXT("EOS identity interface not available");
		OnLoginCompleteDelegate.Broadcast(FailResult);
		return;
	}

	if (IdentityInterface->GetLoginStatus(LocalUserIndex) == ELoginStatus::LoggedIn)
	{
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: User was already logged in to EOS."));
		
		FUniqueNetIdPtr UserId = IdentityInterface->GetUniquePlayerId(LocalUserIndex);
		if (UserId.IsValid())
		{
			CurrentUser.UserId = FMSFUserId(EMSFServiceType::EOS, UserId->ToString());
			CurrentUser.DisplayName = IdentityInterface->GetPlayerNickname(LocalUserIndex);
		}
		
		bIsLoggedIn = true;
		BindLoginStatusChanged(IdentityInterface);
		FMSFLoginResult SuccessResult;
		SuccessResult.bWasSuccessful = true;
		SuccessResult.LocalUserNum = LocalUserIndex;
		SuccessResult.ServiceUsed = EMSFServiceType::EOS;
		SuccessResult.UserInfo = CurrentUser;
		OnLoginCompleteDelegate.Broadcast(SuccessResult);
		return;
	}

	LoginDelegateHandle = IdentityInterface->AddOnLoginCompleteDelegate_Handle(
		LocalUserIndex, 
		FOnLoginCompleteDelegate::CreateUObject(this, &UMSFEOSAuthenticationService::OnEOSLoginComplete)
	);

	FOnlineAccountCredentials Credentials;
	Credentials.Type = Options.ExternalAuthType.IsEmpty() ? TEXT("accountportal") : Options.ExternalAuthType;
	Credentials.Token = Options.ExternalAuthToken;
	Credentials.Id = Options.ExternalAuthId;

	bPendingLogin = true;
	IdentityInterface->Login(LocalUserIndex, Credentials);
}

void UMSFEOSAuthenticationService::OnEOSLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error)
{
	const IOnlineIdentityPtr IdentityInterface = GetEOSIdentity();
	if (IdentityInterface.IsValid())
	{
		IdentityInterface->ClearOnLoginCompleteDelegate_Handle(LocalUserNum, LoginDelegateHandle);
	}

	bIsLoggedIn = bWasSuccessful;
	bPendingLogin = false;

	FMSFLoginResult Result;
	Result.bWasSuccessful = bWasSuccessful;
	Result.LocalUserNum = LocalUserNum;
	Result.ServiceUsed = EMSFServiceType::EOS;

	if (bWasSuccessful && IdentityInterface.IsValid())
	{
		CurrentUser.UserId = FMSFUserId(EMSFServiceType::EOS, UserId.ToString());
		CurrentUser.DisplayName = IdentityInterface->GetPlayerNickname(LocalUserNum);
		Result.UserInfo = CurrentUser;
		BindLoginStatusChanged(IdentityInterface);
		if (TSharedPtr<FUserOnlineAccount> UserAccount = IdentityInterface->GetUserAccount(UserId))
		{
			Result.AuthToken = UserAccount->GetAccessToken();
		}
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: Login successful. User: %s"),
		       *CurrentUser.DisplayName);
	}
	else
	{
		Result.ErrorMessage = Error;
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSAuthenticationService: Login failed: %s"), *Error);
	}

	OnLoginCompleteDelegate.Broadcast(Result);
}

void UMSFEOSAuthenticationService::Logout()
{
	if (bPendingLogout)
	{
		UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSAuthenticationService: Logout already in progress"));
		return;
	}

	if (!bIsLoggedIn)
	{
		UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSAuthenticationService: Cannot logout, user is not logged in"));

		FMSFLogoutResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.LocalUserNum = LocalUserIndex;
		FailResult.ServiceUsed = EMSFServiceType::EOS;
		OnLogoutCompleteDelegate.Broadcast(FailResult);
		return;
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: Starting logout..."));

	bPendingLogout = true;

	UMSFEOSSessionService* SessionService = UMSFEOSSessionService::FindFromSibling(this);
	if (!SessionService)
	{
		StartEOSLogout();
		return;
	}

	SessionService->LeaveBeforeLogout([WeakThis = TWeakObjectPtr<UMSFEOSAuthenticationService>(this)]()
	{
		if (UMSFEOSAuthenticationService* This = WeakThis.Get())
		{
			This->StartEOSLogout();
		}
	});
}

void UMSFEOSAuthenticationService::StartEOSLogout()
{
	const IOnlineIdentityPtr IdentityInterface = GetEOSIdentity();
	if (!IdentityInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSAuthenticationService: Identity interface not available"));
		OnEOSLogoutComplete(LocalUserIndex, false);
		return;
	}

	LogoutDelegateHandle = IdentityInterface->AddOnLogoutCompleteDelegate_Handle(
		LocalUserIndex,
		FOnLogoutCompleteDelegate::CreateUObject(this, &UMSFEOSAuthenticationService::OnEOSLogoutComplete)
	);

	IdentityInterface->Logout(LocalUserIndex);
}

void UMSFEOSAuthenticationService::OnEOSLogoutComplete(int32 LocalUserNum, bool bWasSuccessful)
{
	IOnlineIdentityPtr IdentityInterface = GetEOSIdentity();
	if (IdentityInterface.IsValid())
	{
		IdentityInterface->ClearOnLogoutCompleteDelegate_Handle(LocalUserNum, LogoutDelegateHandle);
	}

	bPendingLogout = false;

	if (bWasSuccessful)
	{
		bIsLoggedIn = false;
		CurrentUser = FMSFUserInfo();
		UnbindLoginStatusChanged();
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: Logout %s"),
		bWasSuccessful ? TEXT("successful") : TEXT("failed"));

	FMSFLogoutResult LogoutResult;
	LogoutResult.bWasSuccessful = bWasSuccessful;
	LogoutResult.LocalUserNum = LocalUserNum;
	LogoutResult.ServiceUsed = EMSFServiceType::EOS;

	OnLogoutCompleteDelegate.Broadcast(LogoutResult);
}

void UMSFEOSAuthenticationService::BindLoginStatusChanged(const IOnlineIdentityPtr& IdentityInterface)
{
	if (!IdentityInterface.IsValid() || LoginStatusChangedHandle.IsValid())
	{
		return;
	}

	LoginStatusChangedHandle = IdentityInterface->AddOnLoginStatusChangedDelegate_Handle(
		LocalUserIndex,
		FOnLoginStatusChangedDelegate::CreateUObject(this, &UMSFEOSAuthenticationService::OnEOSLoginStatusChanged));
}

void UMSFEOSAuthenticationService::UnbindLoginStatusChanged()
{
	if (!LoginStatusChangedHandle.IsValid())
	{
		return;
	}

	if (const IOnlineIdentityPtr IdentityInterface = GetEOSIdentity())
	{
		IdentityInterface->ClearOnLoginStatusChangedDelegate_Handle(LocalUserIndex, LoginStatusChangedHandle);
	}
	LoginStatusChangedHandle.Reset();
}

void UMSFEOSAuthenticationService::OnEOSLoginStatusChanged(int32 LocalUserNum, ELoginStatus::Type OldStatus,
                                                           ELoginStatus::Type NewStatus, const FUniqueNetId& NewId)
{
	if (NewStatus != ELoginStatus::NotLoggedIn || !bIsLoggedIn || bPendingLogout)
	{
		return;
	}

	UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSAuthenticationService: EOS session lost, user is no longer logged in"));

	bIsLoggedIn = false;
	CurrentUser = FMSFUserInfo();
	UnbindLoginStatusChanged();

	FMSFLogoutResult LogoutResult;
	LogoutResult.bWasSuccessful = true;
	LogoutResult.LocalUserNum = LocalUserNum;
	LogoutResult.ServiceUsed = EMSFServiceType::EOS;
	OnLogoutCompleteDelegate.Broadcast(LogoutResult);
}
