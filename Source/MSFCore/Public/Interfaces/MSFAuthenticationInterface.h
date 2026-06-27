// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MSFTypes.h"
#include "MSFAuthenticationInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFAuthenticationInterface : public UInterface
{
	GENERATED_BODY()
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFLoginComplete, const FMSFLoginResult& /*Result*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFLogoutComplete, const FMSFLogoutResult& /*Result*/);

class MSFCORE_API IMSFAuthenticationInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize() = 0;
	virtual void Shutdown();

	virtual void Login(const FMSFLoginOptions& Options) = 0;
	virtual void Logout() = 0;

	virtual bool IsLoggedIn() const { return bIsLoggedIn; }
	virtual bool IsPendingLogin() const { return bPendingLogin; }
	virtual bool IsPendingLogout() const { return bPendingLogout; }
	virtual FMSFUserInfo GetCurrentUser() const { return CurrentUser; }
	
	virtual FOnMSFLoginComplete& GetOnLoginCompleteDelegate() = 0;
	virtual FOnMSFLogoutComplete& GetOnLogoutCompleteDelegate() = 0;

protected:
	FMSFUserInfo CurrentUser;
	bool bIsLoggedIn = false;
	bool bPendingLogin = false;
	bool bPendingLogout = false;
};
