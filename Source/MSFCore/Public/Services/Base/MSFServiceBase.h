// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MSFServiceBase.generated.h"

/**
 * 
 */
UCLASS(Abstract)
class MSFCORE_API UMSFServiceBase : public UObject
{
	GENERATED_BODY()

public:
	virtual void Initialize() PURE_VIRTUAL(UMSFServiceBase::Initialize, );
	virtual void Shutdown() PURE_VIRTUAL(UMSFServiceBase::Shutdown, );
};
