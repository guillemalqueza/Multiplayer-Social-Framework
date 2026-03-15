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
	void RegisterService(EMSFServiceType ServiceType, EMSFServiceCategory Category, UObject* ServiceInstance);

	UObject* GetService(EMSFServiceType ServiceType, EMSFServiceCategory Category) const;

	bool HasAnyService() const;
	
	void Shutdown();

private:
	static bool ValidateInterface(EMSFServiceCategory Category, UObject* ServiceInstance);

	UPROPERTY()
	TMap<FMSFServiceKey, TObjectPtr<UObject>> Services;
};
