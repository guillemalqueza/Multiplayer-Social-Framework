// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFVoiceServiceBase.h
 * @brief Base implementation for voice services.
 */

#pragma once

#include "CoreMinimal.h"
#include "MSFServiceBase.h"
#include "Interfaces/MSFVoiceInterface.h"
#include "UObject/Object.h"
#include "MSFVoiceServiceBase.generated.h"

/**
 * @class UMSFVoiceServiceBase
 * @brief Abstract base implementation for voice chat services.
 */
UCLASS(Abstract, NotBlueprintable)
class MSFCORE_API UMSFVoiceServiceBase : public UMSFServiceBase, public IMSFVoiceInterface
{
	GENERATED_BODY()

public:
	//~ Begin IMSFVoiceInterface
	virtual void Initialize() override PURE_VIRTUAL(UMSFVoiceServiceBase::Initialize, );
	virtual void Shutdown() override;
	
	virtual void JoinVoice(const FMSFVoiceOptions& Options) override PURE_VIRTUAL(UMSFVoiceServiceBase::JoinVoice, );
	virtual void LeaveVoice(FName SessionName) override PURE_VIRTUAL(UMSFVoiceServiceBase::LeaveVoice, );
	virtual void SetMuted(bool bMuted) override PURE_VIRTUAL(UMSFVoiceServiceBase::SetMuted, );
	virtual void SetDeafened(bool bDeafened) override PURE_VIRTUAL(UMSFVoiceServiceBase::SetDeafened, );
	virtual void SetInputDevice(const FString& DeviceId) override PURE_VIRTUAL(UMSFVoiceServiceBase::SetInputDevice, );
	virtual void SetOutputDevice(const FString& DeviceId) override PURE_VIRTUAL(UMSFVoiceServiceBase::SetOutputDevice, );
	virtual void GetAvailableInputDevices() override PURE_VIRTUAL(UMSFVoiceServiceBase::GetAvailableInputDevices, );
	virtual void GetAvailableOutputDevices() override PURE_VIRTUAL(UMSFVoiceServiceBase::GetAvailableOutputDevices, );
	virtual void ApplyAdvancedVoiceSettings(const FMSFAdvancedVoiceSettings& Settings) override PURE_VIRTUAL(UMSFVoiceServiceBase::ApplyAdvancedVoiceSettings, );
	virtual void SetInputVolume(float Volume) override PURE_VIRTUAL(UMSFVoiceServiceBase::SetInputVolume, );
	virtual void SetOutputVolume(float Volume) override PURE_VIRTUAL(UMSFVoiceServiceBase::SetOutputVolume, );
	virtual void SetParticipantVolume(const FString& UserId, float Volume) override PURE_VIRTUAL(UMSFVoiceServiceBase::SetParticipantVolume, );
	
	virtual float GetParticipantVolume(const FString& UserId) const override PURE_VIRTUAL(UMSFVoiceServiceBase::GetParticipantVolume, return 0.0f; );
	virtual void SetParticipantMuted(const FString& UserId, bool bMuted) override PURE_VIRTUAL(UMSFVoiceServiceBase::SetParticipantMuted, );
	virtual bool IsParticipantMuted(const FString& UserId) const override PURE_VIRTUAL(UMSFVoiceServiceBase::IsParticipantMuted, return false; );

	virtual bool IsMuted() const override { return bIsMuted; }
	virtual bool IsDeafened() const override { return bIsDeafened; }
	virtual bool IsInVoice() const override { return bIsInVoice; }
	
	virtual FOnMSFJoinVoiceComplete& GetOnJoinVoiceCompleteDelegate() override { return OnJoinVoiceCompleteDelegate; }
	virtual FOnMSFLeaveVoiceComplete& GetOnLeaveVoiceCompleteDelegate() override { return OnLeaveVoiceCompleteDelegate; }
    
	virtual FOnMSFVoiceCallStatusChanged& GetOnVoiceCallStatusChangedDelegate() override { return OnVoiceCallStatusChangedDelegate; }
	virtual FOnMSFVoiceParticipantChanged& GetOnVoiceParticipantChangedDelegate() override { return OnVoiceParticipantChangedDelegate; }
	virtual FOnMSFVoiceSpeakingStatusChanged& GetOnVoiceSpeakingStatusChangedDelegate() override { return OnVoiceSpeakingStatusChangedDelegate; }
	virtual FOnMSFVoiceStateChanged& GetOnVoiceStateChangedDelegate() override { return OnVoiceStateChangedDelegate; }

	virtual FOnMSFInputDevicesRetrieved& GetOnInputDevicesRetrievedDelegate() override { return OnInputDevicesRetrievedDelegate; }
	virtual FOnMSFOutputDevicesRetrieved& GetOnOutputDevicesRetrievedDelegate() override { return OnOutputDevicesRetrievedDelegate; }

	//~ End IMSFVoiceInterface

protected:

	/// True if the user is currently in a voice channel.
	bool bIsInVoice = false;

	/// True if the local microphone is muted.
	bool bIsMuted = false;

	/// True if the local user is deafened.
	bool bIsDeafened = false;

	/// Holds voice options pending to be applied.
	FMSFVoiceOptions PendingVoiceOptions;

	/// Delegate triggered upon joining voice.
	FOnMSFJoinVoiceComplete OnJoinVoiceCompleteDelegate;

	/// Delegate triggered upon leaving voice.
	FOnMSFLeaveVoiceComplete OnLeaveVoiceCompleteDelegate;

	/// Delegate triggered on voice call status changes.
	FOnMSFVoiceCallStatusChanged OnVoiceCallStatusChangedDelegate;

	/// Delegate triggered on participant join/leave.
	FOnMSFVoiceParticipantChanged OnVoiceParticipantChangedDelegate;

	/// Delegate triggered on participant speaking status changes.
	FOnMSFVoiceSpeakingStatusChanged OnVoiceSpeakingStatusChangedDelegate;

	/// Delegate triggered on participant state changes.
	FOnMSFVoiceStateChanged OnVoiceStateChangedDelegate;

	/// Delegate triggered when input devices are retrieved.
	FOnMSFInputDevicesRetrieved OnInputDevicesRetrievedDelegate;

	/// Delegate triggered when output devices are retrieved.
	FOnMSFOutputDevicesRetrieved OnOutputDevicesRetrievedDelegate;
};
