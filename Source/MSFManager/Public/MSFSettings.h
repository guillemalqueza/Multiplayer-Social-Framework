// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MSFSettings.generated.h"

/**
 * 
 */
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Multiplayer Social Framework"))
class MSFMANAGER_API UMSFSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UMSFSettings();

	//~ Begin UDeveloperSettings interface
	virtual FName GetCategoryName() const override;
#if WITH_EDITOR
	virtual FText GetSectionText() const override;
	virtual FText GetSectionDescription() const override;
#endif
	//~ End UDeveloperSettings interface

	UPROPERTY(Config, EditAnywhere, Category = "Services", meta=(DisplayName="Enable EOS"))
	bool bEnableEOS;

	UPROPERTY(Config, EditAnywhere, Category = "Services", meta=(DisplayName="Enable Discord"))
	bool bEnableDiscord;

	static const UMSFSettings* Get()
	{
		return GetDefault<UMSFSettings>();
	}
};
