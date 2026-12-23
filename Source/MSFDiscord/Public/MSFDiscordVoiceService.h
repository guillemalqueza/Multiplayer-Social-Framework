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
	virtual FString GetParticipantDisplayName(const FString& UserId) const override;
	//~ End IMSFVoiceInterface
 
private:
	/// Retrieves the Discord local player subsystem.
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	/// Callback triggered when Android microphone permissions are evaluated.
	UFUNCTION()
	void OnAndroidMicrophonePermissionGranted(const TArray<FString>& Permissions, const TArray<bool>& GrantResults);
	
	/// Clears the in-voice, mute, deafen and lobby state after the call ends or drops.
	void ResetVoiceState();

	/**
	 * @brief Broadcasts a joined event for every call participant not announced yet.
	 *
	 * The SDK participant callback only reports users who join after the local user, so the users already
	 * in the call when it connects are announced here.
	 */
	void AnnounceCurrentParticipants();

	/// Broadcasts a participant change once per user and state, so callback and sync never duplicate entries.
	void HandleParticipantChanged(uint64 UserId, bool bJoined);

	/// Users already reported as joined in the current call.
	TSet<uint64> AnnouncedParticipants;

	/// ID of the currently active voice lobby.
	FDiscordUniqueID ActiveLobbyId;

	/// True once the current call has reported an active status.
	bool bCallWasActive = false;
};
