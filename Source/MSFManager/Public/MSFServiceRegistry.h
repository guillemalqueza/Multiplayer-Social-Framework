// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MSFTypes.h"
#include "MSFServiceRegistry.generated.h"

class IMSFAuthenticationInterface;

/**
 * 
 */
UCLASS()
class MSFMANAGER_API UMSFServiceRegistry : public UObject
{
	GENERATED_BODY()
	
public:
	void RegisterAuthenticationService(EMSFServiceType ServiceType, UObject* ServiceInstance);

	UObject* GetService(EMSFServiceType ServiceType) const;

	bool HasAnyService() const;
	
	void Shutdown();

private:
	UPROPERTY()
	TMap<EMSFServiceType, TObjectPtr<UObject>> AuthenticationServices;
};
