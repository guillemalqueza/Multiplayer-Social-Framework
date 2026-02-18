// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MSFServiceRegistry.generated.h"

/**
 * 
 */
UCLASS()
class MSFMANAGER_API UMSFServiceRegistry : public UObject
{
	GENERATED_BODY()
	
public:
	bool HasAnyService() const;
	
	void Shutdown();
};
