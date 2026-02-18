// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MSFGameInstanceSubsystem.generated.h"

class UMSFServiceRegistry;
/**
 * 
 */
UCLASS()
class MSFMANAGER_API UMSFGameInstanceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	//~ Begin UGameInstanceSubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End UGameInstanceSubsystem interface
	
protected:
	UPROPERTY()
	TObjectPtr<UMSFServiceRegistry> ServiceRegistry;
	
private:
	void InitializeServices();
};
