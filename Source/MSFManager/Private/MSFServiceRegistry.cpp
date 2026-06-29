// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFServiceRegistry.h"
#include "Services/Base/MSFServiceBase.h"
#include "MSFLog.h"

TMap<uint32, TSubclassOf<UObject>> UMSFServiceRegistry::ServiceClassesMenu;

uint32 UMSFServiceRegistry::GenerateServiceKey(EMSFServiceType Type, EMSFServiceCategory Category)
{
	return (static_cast<uint32>(Type) << 16) | static_cast<uint32>(Category);
}

void UMSFServiceRegistry::RegisterServiceClass(EMSFServiceType Type, EMSFServiceCategory Category, TSubclassOf<UObject> ServiceClass)
{
	if (!ServiceClass)
	{
		UE_LOG(LogMSF, Error, TEXT("MSFServiceRegistry: Attempted to register a null class for Type %d, Category %d"),
		       static_cast<int32>(Type), static_cast<int32>(Category));
		return;
	}

	uint32 Key = GenerateServiceKey(Type, Category);
	ServiceClassesMenu.Add(Key, ServiceClass);

	UE_LOG(LogMSF, Log, TEXT("MSFServiceRegistry: Static Class Registered [%s] for Type %d, Category %d"),
	       *ServiceClass->GetName(), static_cast<int32>(Type), static_cast<int32>(Category));
}

TSubclassOf<UObject> UMSFServiceRegistry::GetServiceClass(EMSFServiceType Type, EMSFServiceCategory Category)
{
	uint32 Key = GenerateServiceKey(Type, Category);

	if (const TSubclassOf<UObject>* FoundClass = ServiceClassesMenu.Find(Key))
	{
		return *FoundClass;
	}

	return nullptr;
}

void UMSFServiceRegistry::RegisterService(EMSFServiceType Type, EMSFServiceCategory Category, UObject* ServiceInstance)
{
	if (!ServiceInstance)
	{
		UE_LOG(LogMSF, Error,
		       TEXT("MSFServiceRegistry: Attempted to register a null live instance for Type %d, Category %d"),
		       static_cast<int32>(Type), static_cast<int32>(Category));
		return;
	}

	uint32 Key = GenerateServiceKey(Type, Category);
	LiveInstances.Add(Key, ServiceInstance);

	UE_LOG(LogMSF, Log, TEXT("MSFServiceRegistry: Live Instance Registered [%s] for Type %d, Category %d"),
	       *ServiceInstance->GetName(), static_cast<int32>(Type), static_cast<int32>(Category));
}

UObject* UMSFServiceRegistry::GetService(EMSFServiceType Type, EMSFServiceCategory Category) const
{
	uint32 Key = GenerateServiceKey(Type, Category);

	if (const TObjectPtr<UObject>* FoundInstance = LiveInstances.Find(Key))
	{
		return *FoundInstance;
	}
	return nullptr;
}

void UMSFServiceRegistry::Shutdown()
{
	UE_LOG(LogMSF, Log, TEXT("MSFServiceRegistry: Shutting down all services"));

	for (const auto& Pair : LiveInstances)
	{
		if (UObject* Instance = Pair.Value)
		{
			if (UMSFServiceBase* BaseService = Cast<UMSFServiceBase>(Instance))
			{
				BaseService->Shutdown();
			}
			else
			{
				UE_LOG(LogMSF, Warning,
				       TEXT("MSFServiceRegistry: Found an object [%s] that does not inherit from UMSFServiceBase"),
				       *Instance->GetName());
			}
		}
	}

	LiveInstances.Empty();

	UE_LOG(LogMSF, Log, TEXT("MSFServiceRegistry: All services have been successfully shut down and cleared."));
}
