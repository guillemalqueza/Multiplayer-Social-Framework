// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFAuthenticationInterface.h
 * @brief Interface for authentication services.
 */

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

/// Delegate triggered when a login attempt finishes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFLoginComplete, const FMSFLoginResult& /*Result*/);
/// Delegate triggered when a logout attempt finishes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFLogoutComplete, const FMSFLogoutResult& /*Result*/);

/**
 * @class IMSFAuthenticationInterface
 * @brief Interface for authentication operations.
 */
class MSFCORE_API IMSFAuthenticationInterface
{
	GENERATED_BODY()

public:
	/**
	 * @brief Initiates the login process.
	 * @param Options Login configuration options.
	 */
	virtual void Login(const FMSFLoginOptions& Options) = 0;

	/**
	 * @brief Initiates the logout process.
	 */
	virtual void Logout() = 0;

	/**
	 * @brief Checks if the user is currently logged in.
	 * @return True if logged in, false otherwise.
	 */
	virtual bool IsLoggedIn() const = 0;

	/**
	 * @brief Checks if a login operation is currently in progress.
	 * @return True if a login is pending.
	 */
	virtual bool IsPendingLogin() const = 0;

	/**
	 * @brief Checks if a logout operation is currently in progress.
	 * @return True if a logout is pending.
	 */
	virtual bool IsPendingLogout() const = 0;

	/**
	 * @brief Retrieves information about the currently authenticated user.
	 * @return The user information struct.
	 */
	virtual FMSFUserInfo GetCurrentUser() const = 0;

	/**
	 * @brief Gets the delegate triggered upon login completion.
	 * @return Reference to the login complete delegate.
	 */
	virtual FOnMSFLoginComplete& GetOnLoginCompleteDelegate() = 0;

	/**
	 * @brief Gets the delegate triggered upon logout completion.
	 * @return Reference to the logout complete delegate.
	 */
	virtual FOnMSFLogoutComplete& GetOnLogoutCompleteDelegate() = 0;
};
