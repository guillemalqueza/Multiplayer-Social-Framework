// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MSFTypes.h"
#include "UObject/Interface.h"
#include "MSFSessionInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFSessionInterface : public UInterface
{
	GENERATED_BODY()
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFSessionComplete, const FMSFSessionResult& /*Result*/);

class MSFCORE_API IMSFSessionInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize() = 0;
	virtual void Shutdown();

	virtual void CreateSession(const FMSFCreateSessionOptions& Options) = 0;
	virtual void StartSession(FName SessionName) = 0;
	virtual void EndSession(FName SessionName) = 0;
	virtual void DestroySession(FName SessionName) = 0;

	virtual FOnMSFSessionComplete& GetOnCreateSessionCompleteDelegate()
	{
		return OnCreateSessionCompleteDelegate;
	}
	
	virtual FOnMSFSessionComplete& GetOnStartSessionCompleteDelegate()
	{
		return OnStartSessionCompleteDelegate;
	}

	virtual FOnMSFSessionComplete& GetOnEndSessionCompleteDelegate()
	{
		return OnEndSessionCompleteDelegate;
	}

	virtual FOnMSFSessionComplete& GetOnDestroySessionCompleteDelegate()
	{
		return OnDestroySessionCompleteDelegate;
	}

protected:
	FOnMSFSessionComplete OnCreateSessionCompleteDelegate;
	FOnMSFSessionComplete OnStartSessionCompleteDelegate;
	FOnMSFSessionComplete OnEndSessionCompleteDelegate;
	FOnMSFSessionComplete OnDestroySessionCompleteDelegate;
};
