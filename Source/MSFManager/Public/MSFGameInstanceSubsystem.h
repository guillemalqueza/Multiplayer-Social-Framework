// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MSFTypes.h"
#include "MSFGameInstanceSubsystem.generated.h"

class UMSFServiceRegistry;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLoginCompleteDynamic, const FMSFLoginResult&, Result);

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
	
	UFUNCTION(BlueprintCallable, Category = "MSF|Authentication")
	void Login(EMSFServiceType ServiceType);

	UPROPERTY(BlueprintAssignable, Category = "MSF|Authentication")
	FOnMSFLoginCompleteDynamic OnLoginComplete;

protected:
	UPROPERTY()
	TObjectPtr<UMSFServiceRegistry> ServiceRegistry;
	
private:
	void InitializeServices();
	void HandleLoginComplete(const FMSFLoginResult& Result);
};
