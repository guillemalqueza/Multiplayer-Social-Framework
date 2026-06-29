// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MSFServiceBase.h"
#include "Interfaces/MSFAuthenticationInterface.h"
#include "UObject/Object.h"
#include "MSFAuthenticationServiceBase.generated.h"

/**
 * 
 */
UCLASS(Abstract, NotBlueprintable)
class MSFCORE_API UMSFAuthenticationServiceBase : public UMSFServiceBase, public IMSFAuthenticationInterface
{
	GENERATED_BODY()

public:
	//~ Begin IMSFAuthenticationInterface
	virtual void Initialize() override PURE_VIRTUAL(UMSFAuthenticationServiceBase::Initialize, );
	virtual void Shutdown() override;
	
	virtual void Login(const FMSFLoginOptions& Options) override PURE_VIRTUAL(UMSFAuthenticationServiceBase::Login, );
	virtual void Logout() override PURE_VIRTUAL(UMSFAuthenticationServiceBase::Logout, );

	virtual bool IsLoggedIn() const override { return bIsLoggedIn; }
	virtual bool IsPendingLogin() const override { return bPendingLogin; }
	virtual bool IsPendingLogout() const override { return bPendingLogout; }
	virtual FMSFUserInfo GetCurrentUser() const override { return CurrentUser; }

	virtual FOnMSFLoginComplete& GetOnLoginCompleteDelegate() override { return OnLoginCompleteDelegate; }
	virtual FOnMSFLogoutComplete& GetOnLogoutCompleteDelegate() override { return OnLogoutCompleteDelegate; }
	//~ End IMSFAuthenticationInterface

protected:
	UPROPERTY()
	FMSFUserInfo CurrentUser;

	bool bIsLoggedIn = false;
	bool bPendingLogin = false;
	bool bPendingLogout = false;

	FOnMSFLoginComplete OnLoginCompleteDelegate;
	FOnMSFLogoutComplete OnLogoutCompleteDelegate;
};
