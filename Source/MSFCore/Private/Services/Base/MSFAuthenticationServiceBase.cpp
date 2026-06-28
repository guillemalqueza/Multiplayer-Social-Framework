// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "Services/Base/MSFAuthenticationServiceBase.h"

void UMSFAuthenticationServiceBase::Shutdown()
{
	OnLoginCompleteDelegate.Clear();
	OnLogoutCompleteDelegate.Clear();

	bIsLoggedIn = false;
	bPendingLogin = false;
	bPendingLogout = false;
	CurrentUser = FMSFUserInfo();
}
