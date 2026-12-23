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
struct FVoiceChatResult;

/**
 * @class UMSFEOSVoiceService
 * @brief Handles voice communications utilizing the EOS VoiceChat interface.
 *
 * The voice channel belongs to the EOS lobby: OnlineSubsystemEOS joins it when a lobby with voice enabled is created
 * or joined, and leaves it with the lobby. JoinVoice attaches to that channel and starts reporting its participants;
 * calling it again while in voice announces them again, so widgets recreated by a map travel can rebuild their list.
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
	virtual FString GetParticipantDisplayName(const FString& UserId) const override;
	//~ End IMSFVoiceInterface

private:
	/// Retrieves the generic VoiceChat user interface instance.
	IVoiceChatUser* GetVoiceChatUser() const;
	
	/// Internal execution function to join voice after passing permission checks.
	void ExecuteJoinVoice(const FMSFVoiceOptions& Options);

	/// Binds the VoiceChat events. Safe to call several times.
	void BindVoiceEvents(IVoiceChatUser& VoiceUser);

	/// Sends the current mute, deafen and left-voice state to the VoiceChat user.
	void ApplyAudioState(IVoiceChatUser& VoiceUser) const;

	/// Announces every player that is currently in the active channel.
	void AnnounceCurrentParticipants(const IVoiceChatUser& VoiceUser);

	/**
	 * @brief Enables receiving the audio of a remote participant again. Participants muted by the user stay muted.
	 *
	 * When a player joins, EOS disables their audio while it checks the block lists, and the engine leaves it disabled
	 * even if the player is not blocked.
	 */
	void RestoreParticipantAudio(IVoiceChatUser& VoiceUser, const FString& PlayerName) const;

	/// Triggered when the microphone of a participant becomes active in a channel of the given local player.
	void HandleParticipantAudioEnabled(const FString& LocalPlayerName, const FString& ChannelName, const FString& PlayerName);

	/// Leaves the in-voice state, reporting the participants as gone and the call as disconnected.
	void ResetVoiceState();

	/// Extracts the Product User Id, which is the VoiceChat player name, from any EOS user id format.
	static FString ToVoicePlayerName(const FString& UserId);

	/// Triggered when a player joins a voice channel.
	void HandlePlayerAdded(const FString& ChannelName, const FString& PlayerName);

	/// Triggered when a player leaves a voice channel.
	void HandlePlayerRemoved(const FString& ChannelName, const FString& PlayerName);

	/// Triggered when a player starts or stops talking.
	void HandlePlayerTalkingUpdated(const FString& ChannelName, const FString& PlayerName, bool bIsTalking);

	/// Triggered when a voice channel is closed, for example when leaving the lobby.
	void HandleChannelExited(const FString& ChannelName, const FVoiceChatResult& Reason);

	/// Triggered when the VoiceChat user is logged out.
	void HandleVoiceLoggedOut(const FString& PlayerName);

	/// Name of the lobby voice channel in use. Empty when not in voice.
	FString ActiveChannelName;

	/// Players announced through OnVoiceParticipantChanged, by Product User Id.
	TSet<FString> AnnouncedParticipants;

	/// Handle of the EOS audio status event, which is shared by every VoiceChat user.
	FDelegateHandle AudioStatusChangedHandle;

	/// True after LeaveVoice, until voice is joined again. Keeps the lobby channel silent.
	bool bHasLeftVoice = false;

	/// True while the VoiceChat events are bound to the current VoiceChat user.
	bool bVoiceEventsBound = false;

	/// Callback triggered when Android microphone permissions are evaluated.
	UFUNCTION()
	void OnAndroidMicrophonePermissionGranted(const TArray<FString>& Permissions, const TArray<bool>& GrantResults);
};
