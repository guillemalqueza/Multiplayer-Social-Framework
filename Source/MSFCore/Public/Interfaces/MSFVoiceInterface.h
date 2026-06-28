// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MSFTypes.h"
#include "MSFVoiceInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFVoiceInterface : public UInterface
{
    GENERATED_BODY()
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFJoinVoiceComplete, const FMSFVoiceResult& /*Result*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFLeaveVoiceComplete, const FMSFVoiceResult& /*Result*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFVoiceCallStatusChanged, EMSFVoiceCallStatus /*Status*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFVoiceParticipantChanged, const FString& /*UserId*/, bool /*bJoined*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFVoiceSpeakingStatusChanged, const FString& /*UserId*/, bool /*bIsSpeaking*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFVoiceStateChanged, const FString& /*UserId*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFInputDevicesRetrieved, const TArray<FMSFAudioDeviceInfo>& /*Devices*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFOutputDevicesRetrieved, const TArray<FMSFAudioDeviceInfo>& /*Devices*/);

class MSFCORE_API IMSFVoiceInterface
{
    GENERATED_BODY()

public:
	virtual void Initialize() = 0;
	virtual void Shutdown() = 0;

	virtual void JoinVoice(const FMSFVoiceOptions& Options) = 0;
	virtual void LeaveVoice(FName SessionName) = 0;

	virtual void SetMuted(bool bMuted) = 0;
	virtual void SetDeafened(bool bDeafened) = 0;

	virtual void SetInputDevice(const FString& DeviceId) = 0;
	virtual void SetOutputDevice(const FString& DeviceId) = 0;

	virtual void GetAvailableInputDevices() = 0;
	virtual void GetAvailableOutputDevices() = 0;

	virtual void ApplyAdvancedVoiceSettings(const FMSFAdvancedVoiceSettings& Settings) = 0;

	virtual void SetInputVolume(float Volume) = 0;
	virtual void SetOutputVolume(float Volume) = 0;

	virtual void SetParticipantVolume(const FString& UserId, float Volume) = 0;
	virtual float GetParticipantVolume(const FString& UserId) const = 0;
	virtual void SetParticipantMuted(const FString& UserId, bool bMuted) = 0;
	virtual bool IsParticipantMuted(const FString& UserId) const = 0;

	virtual bool IsMuted() const = 0;
	virtual bool IsDeafened() const = 0;
	virtual bool IsInVoice() const = 0;

	virtual FOnMSFJoinVoiceComplete& GetOnJoinVoiceCompleteDelegate() = 0;
	virtual FOnMSFLeaveVoiceComplete& GetOnLeaveVoiceCompleteDelegate() = 0;

	virtual FOnMSFVoiceCallStatusChanged& GetOnVoiceCallStatusChangedDelegate() = 0;
	virtual FOnMSFVoiceParticipantChanged& GetOnVoiceParticipantChangedDelegate() = 0;
	virtual FOnMSFVoiceSpeakingStatusChanged& GetOnVoiceSpeakingStatusChangedDelegate() = 0;
	virtual FOnMSFVoiceStateChanged& GetOnVoiceStateChangedDelegate() = 0;

	virtual FOnMSFInputDevicesRetrieved& GetOnInputDevicesRetrievedDelegate() = 0;
	virtual FOnMSFOutputDevicesRetrieved& GetOnOutputDevicesRetrievedDelegate() = 0;
};
