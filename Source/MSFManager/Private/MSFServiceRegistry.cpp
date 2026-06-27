// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFServiceRegistry.h"

#include "Interfaces/MSFAuthenticationInterface.h"
#include "Interfaces/MSFPresenceInterface.h"
#include "Interfaces/MSFSessionInterface.h"
#include "Interfaces/MSFVoiceInterface.h"
#include "MSFLog.h"
#include "Interfaces/MSFChatInterface.h"
#include "Interfaces/MSFFriendsInterface.h"

bool UMSFServiceRegistry::ValidateInterface(EMSFServiceCategory Category, UObject* ServiceInstance)
{
	if (!ServiceInstance) return false;

	switch (Category)
	{
	case EMSFServiceCategory::Authentication:
		return ServiceInstance->Implements<UMSFAuthenticationInterface>();
	case EMSFServiceCategory::Session:
		return ServiceInstance->Implements<UMSFSessionInterface>();
	case EMSFServiceCategory::Presence:
		return ServiceInstance->Implements<UMSFPresenceInterface>();
	case EMSFServiceCategory::Voice:
		return ServiceInstance->Implements<UMSFVoiceInterface>();
	case EMSFServiceCategory::Friends:
		return ServiceInstance->Implements<UMSFFriendsInterface>();
	case EMSFServiceCategory::Chat:
		return ServiceInstance->Implements<UMSFChatInterface>();
	default:
		return false;
	}
}

void UMSFServiceRegistry::RegisterService(EMSFServiceType ServiceType, EMSFServiceCategory Category,
                                          UObject* ServiceInstance)
{
	if (!ValidateInterface(Category, ServiceInstance))
	{
		UE_LOG(LogMSF, Error, TEXT("MSFServiceRegistry: Failed to register service (type=%d, category=%d)"),
		       static_cast<int32>(ServiceType), static_cast<int32>(Category));
		return;
	}

	const FMSFServiceKey Key(ServiceType, Category);
	Services.Add(Key, ServiceInstance);

	UE_LOG(LogMSF, Log,
	       TEXT("MSFServiceRegistry: Registered service (type=%d, category=%d)"),
	       static_cast<int32>(ServiceType), static_cast<int32>(Category));
}

UObject* UMSFServiceRegistry::GetService(EMSFServiceType ServiceType, EMSFServiceCategory Category) const
{
	const FMSFServiceKey Key(ServiceType, Category);
	if (const TObjectPtr<UObject>* Found = Services.Find(Key))
	{
		return Found->Get();
	}
	return nullptr;
}

bool UMSFServiceRegistry::HasAnyService() const
{
	return Services.Num() > 0;
}

void UMSFServiceRegistry::Shutdown()
{
	UE_LOG(LogMSF, Log, TEXT("MSFServiceRegistry: Shutting down all services"));

	for (auto& Pair : Services)
	{
		switch (Pair.Key.Category)
		{
		case EMSFServiceCategory::Authentication:
			if (IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(Pair.Value))
			{
				Service->Shutdown();
			}
			break;
		case EMSFServiceCategory::Session:
			if (IMSFSessionInterface* Service = Cast<IMSFSessionInterface>(Pair.Value))
			{
				Service->Shutdown();
			}
			break;
		case EMSFServiceCategory::Presence:
			if (IMSFPresenceInterface* Service = Cast<IMSFPresenceInterface>(Pair.Value))
			{
				Service->Shutdown();
			}
			break;
		case EMSFServiceCategory::Voice:
			if (IMSFVoiceInterface* Service = Cast<IMSFVoiceInterface>(Pair.Value))
			{
				Service->Shutdown();
			}
			break;
		case EMSFServiceCategory::Friends:
			if (IMSFFriendsInterface* Service = Cast<IMSFFriendsInterface>(Pair.Value))
			{
				Service->Shutdown();
			}
			break;
		case EMSFServiceCategory::Chat:
			if (IMSFChatInterface* Service = Cast<IMSFChatInterface>(Pair.Value))
			{
				Service->Shutdown();
			}
			break;
		}
	}

	Services.Empty();
}
