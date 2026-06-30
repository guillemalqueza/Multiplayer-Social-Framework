// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFSettings.h
 * @brief Configuration settings for the MSF plugin.
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MSFSettings.generated.h"

/**
 * @class UMSFSettings
 * @brief Project settings for the Multiplayer Social Framework.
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

	/// Toggles the Epic Online Services integration.
	UPROPERTY(Config, EditAnywhere, Category = "Services", meta=(DisplayName="Enable EOS"))
	bool bEnableEOS;

	/// Toggles the Discord Social SDK integration.
	UPROPERTY(Config, EditAnywhere, Category = "Services", meta=(DisplayName="Enable Discord"))
	bool bEnableDiscord;

	/**
	 * @brief Gets the default MSF settings object.
	 * @return Pointer to the default UMSFSettings instance.
	 */
	static const UMSFSettings* Get()
	{
		return GetDefault<UMSFSettings>();
	}
};
