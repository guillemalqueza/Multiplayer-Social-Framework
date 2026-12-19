// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFVoiceInterface.h
 * @brief Interface for voice chat services.
 */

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

/// Delegate triggered when joining voice finishes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFJoinVoiceComplete, const FMSFVoiceResult& /*Result*/);
/// Delegate triggered when leaving voice finishes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFLeaveVoiceComplete, const FMSFVoiceResult& /*Result*/);
/// Delegate triggered when the voice call status changes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFVoiceCallStatusChanged, EMSFVoiceCallStatus /*Status*/);
/// Delegate triggered when a user joins or leaves the voice channel.
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFVoiceParticipantChanged, const FString& /*UserId*/, bool /*bJoined*/);
/// Delegate triggered when a user starts or stops speaking.
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMSFVoiceSpeakingStatusChanged, const FString& /*UserId*/, bool /*bIsSpeaking*/);
/// Delegate triggered when a user's voice state changes.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFVoiceStateChanged, const FString& /*UserId*/);
/// Delegate triggered when input devices are retrieved.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFInputDevicesRetrieved, const TArray<FMSFAudioDeviceInfo>& /*Devices*/);
/// Delegate triggered when output devices are retrieved.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFOutputDevicesRetrieved, const TArray<FMSFAudioDeviceInfo>& /*Devices*/);

/**
 * @class IMSFVoiceInterface
 * @brief Interface for voice communication.
 */
class MSFCORE_API IMSFVoiceInterface
{
    GENERATED_BODY()

public:
	/**
	 * @brief Joins a voice channel.
	 * @param Options Configuration for joining voice.
	 */
	virtual void JoinVoice(const FMSFVoiceOptions& Options) = 0;

	/**
	 * @brief Leaves the active voice channel.
	 * @param SessionName The name of the session to leave.
	 */
	virtual void LeaveVoice(FName SessionName) = 0;

	/**
	 * @brief Sets the local user's microphone mute state.
	 * @param bMuted True to mute, false to unmute.
	 */
	virtual void SetMuted(bool bMuted) = 0;

	/**
	 * @brief Sets the local user's deafened state.
	 * @param bDeafened True to deafen, false to undeafen.
	 */
	virtual void SetDeafened(bool bDeafened) = 0;

	/**
	 * @brief Selects the active audio input device.
	 * @param DeviceId The ID of the device to use.
	 */
	virtual void SetInputDevice(const FString& DeviceId) = 0;

	/**
	 * @brief Selects the active audio output device.
	 * @param DeviceId The ID of the device to use.
	 */
	virtual void SetOutputDevice(const FString& DeviceId) = 0;

	/**
	 * @brief Requests the list of available input devices.
	 */
	virtual void GetAvailableInputDevices() = 0;

	/**
	 * @brief Requests the list of available output devices.
	 */
	virtual void GetAvailableOutputDevices() = 0;

	/**
	 * @brief Applies advanced audio settings.
	 * @param Settings The settings to apply.
	 */
	virtual void ApplyAdvancedVoiceSettings(const FMSFAdvancedVoiceSettings& Settings) = 0;

	/**
	 * @brief Sets the local input (microphone) volume.
	 * @param Volume Volume multiplier (0.0 to 1.0+).
	 */
	virtual void SetInputVolume(float Volume) = 0;

	/**
	 * @brief Sets the local output (speaker) volume.
	 * @param Volume Volume multiplier (0.0 to 1.0+).
	 */
	virtual void SetOutputVolume(float Volume) = 0;

	/**
	 * @brief Sets the playback volume for a specific participant.
	 * @param UserId The ID of the participant.
	 * @param Volume Volume multiplier (0.0 to 1.0+).
	 */
	virtual void SetParticipantVolume(const FString& UserId, float Volume) = 0;

	/**
	 * @brief Gets the playback volume for a specific participant.
	 * @param UserId The ID of the participant.
	 * @return The current volume multiplier.
	 */
	virtual float GetParticipantVolume(const FString& UserId) const = 0;

	/**
	 * @brief Sets the local mute state for a specific participant.
	 * @param UserId The ID of the participant.
	 * @param bMuted True to mute locally.
	 */
	virtual void SetParticipantMuted(const FString& UserId, bool bMuted) = 0;

	/**
	 * @brief Checks if a specific participant is locally muted.
	 * @param UserId The ID of the participant.
	 * @return True if muted locally.
	 */
	virtual bool IsParticipantMuted(const FString& UserId) const = 0;

	/**
	 * @brief Returns the display name of a voice participant.
	 * @param UserId The ID of the participant, as given by the participant events.
	 * @return The name, or the ID itself if the service cannot resolve it.
	 */
	virtual FString GetParticipantDisplayName(const FString& UserId) const { return UserId; }

	/// Checks if the local microphone is muted.
	virtual bool IsMuted() const = 0;
	/// Checks if the local user is deafened.
	virtual bool IsDeafened() const = 0;
	/// Checks if the user is currently in a voice channel.
	virtual bool IsInVoice() const = 0;

	/// Gets the delegate triggered upon joining voice.
	virtual FOnMSFJoinVoiceComplete& GetOnJoinVoiceCompleteDelegate() = 0;
	/// Gets the delegate triggered upon leaving voice.
	virtual FOnMSFLeaveVoiceComplete& GetOnLeaveVoiceCompleteDelegate() = 0;

	/// Gets the delegate triggered on voice call status changes.
	virtual FOnMSFVoiceCallStatusChanged& GetOnVoiceCallStatusChangedDelegate() = 0;
	/// Gets the delegate triggered on participant join/leave.
	virtual FOnMSFVoiceParticipantChanged& GetOnVoiceParticipantChangedDelegate() = 0;
	/// Gets the delegate triggered on participant speaking status changes.
	virtual FOnMSFVoiceSpeakingStatusChanged& GetOnVoiceSpeakingStatusChangedDelegate() = 0;
	/// Gets the delegate triggered on participant state changes.
	virtual FOnMSFVoiceStateChanged& GetOnVoiceStateChangedDelegate() = 0;

	/// Gets the delegate triggered when input devices are retrieved.
	virtual FOnMSFInputDevicesRetrieved& GetOnInputDevicesRetrievedDelegate() = 0;
	/// Gets the delegate triggered when output devices are retrieved.
	virtual FOnMSFOutputDevicesRetrieved& GetOnOutputDevicesRetrievedDelegate() = 0;
};
