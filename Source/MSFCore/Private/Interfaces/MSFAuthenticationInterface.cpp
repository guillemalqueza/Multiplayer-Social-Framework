// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "Interfaces/MSFAuthenticationInterface.h"

void IMSFAuthenticationInterface::Shutdown()
{
	bIsLoggedIn = false;
	bPendingLogin = false;
	bPendingLogout = false;
	CurrentUser = FMSFUserInfo();
}
