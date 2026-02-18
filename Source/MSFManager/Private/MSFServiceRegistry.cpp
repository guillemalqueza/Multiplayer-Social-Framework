// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFServiceRegistry.h"

#include "MSFLog.h"

bool UMSFServiceRegistry::HasAnyService() const
{
	return false;
}

void UMSFServiceRegistry::Shutdown()
{
	UE_LOG(LogMSF, Log, TEXT("MSFServiceRegistry: Shutting down services"));
}
