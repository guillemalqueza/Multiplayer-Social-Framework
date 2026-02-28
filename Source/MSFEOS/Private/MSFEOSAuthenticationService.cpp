// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFEOSAuthenticationService.h"
#include "OnlineSubsystem.h"
#include "MSFLog.h"
#include "OnlineSubsystemUtils.h"

void UMSFEOSAuthenticationService::Initialize()
{
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: Initialized"));
}

void UMSFEOSAuthenticationService::Shutdown()
{
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: Shutdown"));
	bIsLoggedIn = false;
	CurrentUser = FMSFUserInfo();
}

IOnlineIdentityPtr UMSFEOSAuthenticationService::GetEOSIdentity() const
{
	if (const IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM))
	{
		return OnlineSub->GetIdentityInterface();
	}
	return nullptr;
}

bool UMSFEOSAuthenticationService::IsLoggedIn() const
{
	return bIsLoggedIn;
}

FMSFUserInfo UMSFEOSAuthenticationService::GetCurrentUser() const
{
	return CurrentUser;
}

void UMSFEOSAuthenticationService::Login(const FMSFLoginOptions& Options)
{
	IOnlineIdentityPtr IdentityInterface = GetEOSIdentity();
	if (!IdentityInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSAuthenticationService: Identity interface not available"));
		FMSFLoginResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.ServiceUsed = EMSFServiceType::EOS;
		FailResult.ErrorMessage = TEXT("EOS identity interface not available");
		OnLoginComplete.Broadcast(FailResult);
		return;
	}

	LoginDelegateHandle = IdentityInterface->AddOnLoginCompleteDelegate_Handle(
		LocalUserIndex, 
		FOnLoginCompleteDelegate::CreateUObject(this, &UMSFEOSAuthenticationService::OnEOSLoginComplete)
	);

	FOnlineAccountCredentials Credentials;
	Credentials.Type = Options.ExternalAuthType.IsEmpty() ? TEXT("accountportal") : Options.ExternalAuthType;
	Credentials.Token = Options.ExternalAuthToken;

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
	FMSFLoginResult Result;
	Result.bWasSuccessful = bWasSuccessful;
	Result.ServiceUsed = EMSFServiceType::EOS;

	if (bWasSuccessful && IdentityInterface.IsValid())
	{
		CurrentUser.UserId = FMSFUserId(EMSFServiceType::EOS, UserId.ToString());
		CurrentUser.DisplayName = IdentityInterface->GetPlayerNickname(LocalUserNum);
		Result.UserInfo = CurrentUser;
	}
	else
	{
		Result.ErrorMessage = Error;
	}

	OnLoginComplete.Broadcast(Result);
}

void UMSFEOSAuthenticationService::Logout()
{
	IOnlineIdentityPtr IdentityInterface = GetEOSIdentity();
	if (!IdentityInterface.IsValid())
	{
		UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSAuthenticationService: Identity interface not available"));
		OnLogoutComplete.Broadcast(false);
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

	if (bWasSuccessful)
	{
		bIsLoggedIn = false;
		CurrentUser = FMSFUserInfo();
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSAuthenticationService: Logout %s"),
	       bWasSuccessful ? TEXT("successful") : TEXT("failed"));
	OnLogoutComplete.Broadcast(bWasSuccessful);
}
