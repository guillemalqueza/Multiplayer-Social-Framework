// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFServiceRegistry.h"

#include "Interfaces/MSFAuthenticationInterface.h"
#include "MSFLog.h"

void UMSFServiceRegistry::RegisterAuthenticationService(EMSFServiceType ServiceType, UObject* ServiceInstance)
{
	if (ServiceInstance && ServiceInstance->Implements<UMSFAuthenticationInterface>())
	{
		AuthenticationServices.Add(ServiceType, ServiceInstance);
		UE_LOG(LogMSF, Log, TEXT("MSFServiceRegistry: Registered authentication service: %d"), static_cast<int32>(ServiceType));
	}
	else
	{
		UE_LOG(LogMSF, Error, TEXT("MSFServiceRegistry: Failed to register service."));
	}
}

bool UMSFServiceRegistry::HasAnyService() const
{
	return AuthenticationServices.Num() > 0;
}

void UMSFServiceRegistry::Shutdown()
{
	UE_LOG(LogMSF, Log, TEXT("MSFServiceRegistry: Shutting down services"));
	AuthenticationServices.Empty();
}
