// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MSFSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMSFLoginComplete, bool, bWasSuccessful, const FString&, ErrorMessage);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLogoutComplete, bool, bWasSuccessful);

/**
 * 
 */
UCLASS()
class MSF_API UMSFSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UMSFSubsystem();

	//~ Begin USubsystem Interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End USubsystem Interface

	UFUNCTION(BlueprintCallable)
	void Login();

	UFUNCTION(BlueprintCallable, Exec)
	void Logout();

	UPROPERTY(BlueprintAssignable)
	FOnMSFLoginComplete OnLoginComplete;

	UPROPERTY(BlueprintAssignable)
	FOnMSFLogoutComplete OnLogoutComplete;

protected:
	FDelegateHandle LoginDelegateHandle;
	FDelegateHandle LogoutDelegateHandle;

	void HandleLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error);
	void HandleLogoutComplete(int32 LocalUserNum, bool bWasSuccessful);
};
