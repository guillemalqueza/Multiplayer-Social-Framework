// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MSFTypes.h"
#include "MSFServiceRegistry.generated.h"

/**
 * 
 */
UCLASS()
class MSFMANAGER_API UMSFServiceRegistry : public UObject
{
	GENERATED_BODY()
	
public:
	static void RegisterServiceClass(EMSFServiceType Type, EMSFServiceCategory Category, TSubclassOf<UObject> ServiceClass);
	static TSubclassOf<UObject> GetServiceClass(EMSFServiceType Type, EMSFServiceCategory Category);
	static uint32 GenerateServiceKey(EMSFServiceType Type, EMSFServiceCategory Category);

	void RegisterService(EMSFServiceType Type, EMSFServiceCategory Category, UObject* ServiceInstance);
	UObject* GetService(EMSFServiceType Type, EMSFServiceCategory Category) const;
	void Shutdown();

private:
	static TMap<uint32, TSubclassOf<UObject>> ServiceClassesMenu;

	UPROPERTY()
	TMap<uint32, TObjectPtr<UObject>> LiveInstances;
};
