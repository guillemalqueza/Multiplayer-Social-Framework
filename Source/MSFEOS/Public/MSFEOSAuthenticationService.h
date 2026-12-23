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
	
	/// Starts the EOS logout, once the current session has been left.
	void StartEOSLogout();

	/// Callback triggered when the EOS logout process completes.
	void OnEOSLogoutComplete(int32 LocalUserNum, bool bWasSuccessful);

	/**
	 * @brief Reports a lost EOS session as a logout.
	 *
	 * EOS can log the user out without a Logout call: the service is then no longer logged in
	 * and the framework is told through OnLogoutComplete.
	 */
	void OnEOSLoginStatusChanged(int32 LocalUserNum, ELoginStatus::Type OldStatus, ELoginStatus::Type NewStatus,
	                             const FUniqueNetId& NewId);

	/// Starts listening to EOS login status changes for the local user, once.
	void BindLoginStatusChanged(const IOnlineIdentityPtr& IdentityInterface);

	/// Stops listening to EOS login status changes.
	void UnbindLoginStatusChanged();

	/// Retrieves the EOS online identity interface.
	IOnlineIdentityPtr GetEOSIdentity() const;

	/// Handle for the EOS login delegate.
	FDelegateHandle LoginDelegateHandle;
	
	/// Handle for the EOS logout delegate.
	FDelegateHandle LogoutDelegateHandle;

	/// Handle for the EOS login status changed delegate, bound while the user is logged in.
	FDelegateHandle LoginStatusChangedHandle;

	/// Default local user index for EOS operations.
	static constexpr int32 LocalUserIndex = 0;
};
