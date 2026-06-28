// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Services/Base/MSFAuthenticationServiceBase.h"
#include "MSFEOSAuthenticationService.generated.h"

/**
 *
 */
UCLASS()
class MSFEOS_API UMSFEOSAuthenticationService : public UMSFAuthenticationServiceBase
{
	GENERATED_BODY()

public:
	//~ Begin IMSFAuthenticationInterface
	virtual void Initialize() override;
	virtual void Shutdown() override;

	virtual void Login(const FMSFLoginOptions& Options) override;
	virtual void Logout() override;
	//~ End IMSFAuthenticationInterface

private:
	void OnEOSLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error);
	void OnEOSLogoutComplete(int32 LocalUserNum, bool bWasSuccessful);

	IOnlineIdentityPtr GetEOSIdentity() const;

	FDelegateHandle LoginDelegateHandle;
	FDelegateHandle LogoutDelegateHandle;

	static constexpr int32 LocalUserIndex = 0;
};
