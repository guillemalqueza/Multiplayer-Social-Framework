// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MSFServiceBase.h"
#include "Interfaces/MSFPresenceInterface.h"
#include "UObject/Object.h"
#include "MSFPresenceServiceBase.generated.h"

/**
 * 
 */
UCLASS(Abstract, NotBlueprintable)
class MSFCORE_API UMSFPresenceServiceBase : public UMSFServiceBase, public IMSFPresenceInterface
{
	GENERATED_BODY()

public:
	//~ Begin IMSFPresenceInterface
	virtual void Initialize() override PURE_VIRTUAL(UMSFPresenceServiceBase::Initialize, );
	virtual void Shutdown() override;
	
	virtual void UpdatePresence(const FMSFPresenceOptions& Options) override PURE_VIRTUAL(UMSFPresenceServiceBase::UpdatePresence, );
	virtual void ClearPresence() override PURE_VIRTUAL(UMSFPresenceServiceBase::ClearPresence, );

	virtual FOnMSFUpdatePresenceComplete& GetOnUpdatePresenceCompleteDelegate() override { return OnUpdatePresenceCompleteDelegate; }
	virtual FOnMSFClearPresenceComplete& GetOnClearPresenceCompleteDelegate() override { return OnClearPresenceCompleteDelegate; }
	//~ End IMSFPresenceInterface

protected:
	FOnMSFUpdatePresenceComplete OnUpdatePresenceCompleteDelegate;
	FOnMSFClearPresenceComplete OnClearPresenceCompleteDelegate;
};
