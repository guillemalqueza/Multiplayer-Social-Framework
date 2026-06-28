// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "Services/Base/MSFPresenceServiceBase.h"

void UMSFPresenceServiceBase::Shutdown()
{
	OnUpdatePresenceCompleteDelegate.Clear();
	OnClearPresenceCompleteDelegate.Clear();
}
