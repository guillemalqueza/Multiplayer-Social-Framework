// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFEOSAuthenticationService.h
 * @brief EOS implementation of the MSF Authentication service.
 */

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Services/Base/MSFAuthenticationServiceBase.h"
#include "MSFEOSAuthenticationService.generated.h"

/**
 * @class UMSFEOSAuthenticationService
 * @brief Handles user authentication using Epic Online Services.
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
	/// Callback triggered when the EOS login process completes.
	void OnEOSLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error);
	
	/// Callback triggered when the EOS logout process completes.
	void OnEOSLogoutComplete(int32 LocalUserNum, bool bWasSuccessful);

	/// Retrieves the EOS online identity interface.
	IOnlineIdentityPtr GetEOSIdentity() const;

	/// Handle for the EOS login delegate.
	FDelegateHandle LoginDelegateHandle;
	
	/// Handle for the EOS logout delegate.
	FDelegateHandle LogoutDelegateHandle;

	/// Default local user index for EOS operations.
	static constexpr int32 LocalUserIndex = 0;
};
