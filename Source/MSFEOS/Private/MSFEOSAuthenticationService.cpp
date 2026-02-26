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
