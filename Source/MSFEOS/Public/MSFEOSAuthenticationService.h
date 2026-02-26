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

	virtual bool IsLoggedIn() const override;
	virtual FMSFUserInfo GetCurrentUser() const override;

	virtual void Login(const FMSFLoginOptions& Options) override;
	virtual FOnMSFLoginComplete& GetOnLoginCompleteDelegate() override { return OnLoginComplete; }

private:
	void OnEOSLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error);

	FOnMSFLoginComplete OnLoginComplete;
	FDelegateHandle LoginDelegateHandle;

	IOnlineIdentityPtr GetEOSIdentity() const;

	FMSFUserInfo CurrentUser;

	bool bIsLoggedIn = false;

	static constexpr int32 LocalUserIndex = 0;
};
