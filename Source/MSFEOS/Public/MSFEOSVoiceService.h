// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFEOSVoiceService.h
 * @brief EOS implementation of the MSF Voice service.
 */

#pragma once

#include "CoreMinimal.h"
#include "Services/Base/MSFVoiceServiceBase.h"
#include "MSFEOSVoiceService.generated.h"

class IVoiceChatUser;

/**
 * @class UMSFEOSVoiceService
 * @brief Handles voice communications utilizing the EOS VoiceChat interface.
 */
UCLASS()
class MSFEOS_API UMSFEOSVoiceService : public UMSFVoiceServiceBase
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
	/// Retrieves the generic VoiceChat user interface instance.
	IVoiceChatUser* GetVoiceChatUser() const;
	
	/// Internal execution function to join voice after passing permission checks.
	void ExecuteJoinVoice(const FMSFVoiceOptions& Options);

	/// Callback triggered when Android microphone permissions are evaluated.
	UFUNCTION()
	void OnAndroidMicrophonePermissionGranted(const TArray<FString>& Permissions, const TArray<bool>& GrantResults);
};
