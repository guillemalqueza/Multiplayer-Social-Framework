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
	virtual void Shutdown() = 0;
	virtual void Login(const FMSFLoginOptions& Options) = 0;
	virtual void Logout() = 0;

	virtual bool IsLoggedIn() const = 0;
	virtual bool IsPendingLogin() const = 0;
	virtual bool IsPendingLogout() const = 0;
	virtual FMSFUserInfo GetCurrentUser() const = 0;

	virtual FOnMSFLoginComplete& GetOnLoginCompleteDelegate() = 0;
	virtual FOnMSFLogoutComplete& GetOnLogoutCompleteDelegate() = 0;
};
