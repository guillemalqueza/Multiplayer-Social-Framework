// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Interfaces/MSFAuthenticationInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "MSFEOSAuthenticationService.generated.h"

/**
 *
 */
UCLASS()
class MSFEOS_API UMSFEOSAuthenticationService : public UObject, public IMSFAuthenticationInterface
{
	GENERATED_BODY()

public:
	void Initialize();

	void Shutdown();

	//~ Begin IMSFAuthenticationInterface
	virtual bool IsLoggedIn() const override;
	virtual FMSFUserInfo GetCurrentUser() const override;
	virtual void Login(const FMSFLoginOptions& Options) override;
	virtual void Logout() override;
	virtual FOnMSFLoginComplete& GetOnLoginCompleteDelegate() override { return OnLoginComplete; }
	virtual FOnMSFLogoutComplete& GetOnLogoutCompleteDelegate() override { return OnLogoutComplete; }
	//~ End IMSFAuthenticationInterface

private:
	void OnEOSLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error);
	void OnEOSLogoutComplete(int32 LocalUserNum, bool bWasSuccessful);

	IOnlineIdentityPtr GetEOSIdentity() const;

	FOnMSFLoginComplete OnLoginComplete;
	FOnMSFLogoutComplete OnLogoutComplete;

	FDelegateHandle LoginDelegateHandle;
	FDelegateHandle LogoutDelegateHandle;

	FMSFUserInfo CurrentUser;

	bool bIsLoggedIn = false;

	static constexpr int32 LocalUserIndex = 0;
};
