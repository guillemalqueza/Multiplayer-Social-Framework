// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFDiscordVoiceService.h
 * @brief Discord implementation of the MSF Voice service.
 */

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "Services/Base/MSFVoiceServiceBase.h"
#include "MSFDiscordVoiceService.generated.h"

/**
 * @class UMSFDiscordVoiceService
 * @brief Handles voice communications utilizing the Discord Social SDK lobbies.
 */
UCLASS()
class MSFDISCORD_API UMSFDiscordVoiceService : public UMSFVoiceServiceBase
{
	GENERATED_BODY()
 
public:
	//~ Begin IMSFVoiceInterface
	virtual void Initialize() override;
	virtual void Shutdown() override;
 
	virtual void JoinVoice(const FMSFVoiceOptions& Options) override;
	virtual void LeaveVoice(FName SessionName) override;

	virtual void SetMuted(bool bMuted) override;
	virtual void SetDeafened(bool bDeafened) override;

	virtual void SetInputDevice(const FString& DeviceId) override;
	virtual void SetOutputDevice(const FString& DeviceId) override;
	virtual void GetAvailableInputDevices() override;
	virtual void GetAvailableOutputDevices() override;

	virtual void ApplyAdvancedVoiceSettings(const FMSFAdvancedVoiceSettings& Settings) override;

	virtual void SetInputVolume(float Volume) override;
	virtual void SetOutputVolume(float Volume) override;

	virtual void SetParticipantVolume(const FString& UserId, float Volume) override;
	virtual float GetParticipantVolume(const FString& UserId) const override;
	virtual void SetParticipantMuted(const FString& UserId, bool bMuted) override;
	virtual bool IsParticipantMuted(const FString& UserId) const override;
	//~ End IMSFVoiceInterface
 
private:
	/// Retrieves the Discord local player subsystem.
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	/// Callback triggered when Android microphone permissions are evaluated.
	UFUNCTION()
	void OnAndroidMicrophonePermissionGranted(const TArray<FString>& Permissions, const TArray<bool>& GrantResults);
	
	/// ID of the currently active voice lobby.
	FDiscordUniqueID ActiveLobbyId;
};
