#pragma once

#include "CoreMinimal.h"
#include "Interfaces/MSFVoiceInterface.h"
#include "VoiceChat.h"
#include "MSFEOSVoiceService.generated.h"

UCLASS()
class UMSFEOSVoiceService : public UObject, public IMSFVoiceInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;

	virtual void JoinVoice(const FMSFVoiceOptions& Options) override;
	virtual void LeaveVoice(FName SessionName) override;
	virtual void SetMuted(bool bNewMuted) override;
	virtual void SetDeafened(bool bNewDeafened) override;
	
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

private:
	IVoiceChatUser* GetVoiceChatUser() const;
	
	void ExecuteJoinVoice(const FMSFVoiceOptions& Options);

	UFUNCTION()
	void OnAndroidMicrophonePermissionGranted(const TArray<FString>& Permissions, const TArray<bool>& GrantResults);
};
