// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "Services/Base/MSFChatServiceBase.h"

void UMSFChatServiceBase::Shutdown()
{
	OnMessageReceivedDelegate.Clear();
	OnMessageUpdatedDelegate.Clear();
	OnMessageDeletedDelegate.Clear();
	OnHistoryReceivedDelegate.Clear();
}
