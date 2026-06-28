// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Services/Base/MSFVoiceServiceBase.h"
#include "MSFEOSVoiceService.generated.h"

class IVoiceChatUser;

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
	IVoiceChatUser* GetVoiceChatUser() const;
	
	void ExecuteJoinVoice(const FMSFVoiceOptions& Options);

	UFUNCTION()
	void OnAndroidMicrophonePermissionGranted(const TArray<FString>& Permissions, const TArray<bool>& GrantResults);
};
