// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "Services/Base/MSFFriendsServiceBase.h"

void UMSFFriendsServiceBase::Shutdown()
{
	OnFriendsListUpdatedDelegate.Clear();
}
