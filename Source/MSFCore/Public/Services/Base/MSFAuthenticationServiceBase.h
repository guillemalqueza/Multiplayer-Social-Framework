// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFAuthenticationServiceBase.h
 * @brief Base implementation for authentication services.
 */

#pragma once

#include "CoreMinimal.h"
#include "MSFServiceBase.h"
#include "Interfaces/MSFAuthenticationInterface.h"
#include "UObject/Object.h"
#include "MSFAuthenticationServiceBase.generated.h"

/**
 * @class UMSFAuthenticationServiceBase
 * @brief Abstract base implementation for authentication services.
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

	/// Information about the currently authenticated user.
	UPROPERTY()
	FMSFUserInfo CurrentUser;

	/// True if the user is currently logged in.
	bool bIsLoggedIn = false;

	/// True if a login operation is currently in progress.
	bool bPendingLogin = false;

	/// True if a logout operation is currently in progress.
	bool bPendingLogout = false;

	/// Delegate triggered upon login completion.
	FOnMSFLoginComplete OnLoginCompleteDelegate;

	/// Delegate triggered upon logout completion.
	FOnMSFLogoutComplete OnLogoutCompleteDelegate;
};
