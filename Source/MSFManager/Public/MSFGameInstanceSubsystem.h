// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFGameInstanceSubsystem.h
 * @brief Subsystem acting as the primary entry point for MSF features.
 */

#pragma once

#include "CoreMinimal.h"
#include "Net/Core/Connection/NetEnums.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MSFTypes.h"
#include "Interfaces/MSFFriendsInterface.h"
#include "MSFGameInstanceSubsystem.generated.h"

class IMSFSessionInterface;
class UMSFServiceRegistry;
class UNetDriver;

/// Triggered when a login operation completes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLoginCompleteDynamic, const FMSFLoginResult&, Result);
/// Triggered when a logout operation completes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLogoutCompleteDynamic, const FMSFLogoutResult&, Result);

/// Triggered when a standard session operation completes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFSessionCompleteDynamic, const FMSFSessionResult&, Result);
/// Triggered when a session search completes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFFindSessionsCompleteDynamic, const FMSFFindSessionsResult&, Result);

/// Triggered when an invite sending operation completes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFSendInviteCompleteDynamic, const FMSFInviteResult&, Result);
/// Triggered when a session invite is received.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFSessionInviteReceivedDynamic, const FMSFSessionInvite&, Invite);
/// Triggered when another player joins or leaves the current session.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnMSFSessionMemberChangedDynamic, EMSFServiceType, ServiceType, const FMSFUserId&, UserId, bool, bJoined);
/// Triggered when the number of players in the current session changes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnMSFSessionMemberCountChangedDynamic, EMSFServiceType, ServiceType, int32, CurrentSize, int32, MaxSize);

/// Triggered when a presence update or clear operation completes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFPresenceCompleteDynamic, const FMSFPresenceResult&, Result);

/// Triggered when joining a voice channel completes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFJoinVoiceCompleteDynamic, const FMSFVoiceResult&, Result);
/// Triggered when leaving a voice channel completes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLeaveVoiceCompleteDynamic, const FMSFVoiceResult&, Result);
/// Triggered when the status of a voice call changes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFVoiceCallStatusChangedDynamic, EMSFVoiceCallStatus, Status);
/// Triggered when a participant joins or leaves a voice channel.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMSFVoiceParticipantChangedDynamic, const FString&, UserId, bool, bJoined);
/// Triggered when a participant starts or stops speaking.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMSFVoiceSpeakingStatusChangedDynamic, const FString&, UserId, bool, bIsSpeaking);
/// Triggered when a participant's voice state (mute/deafen) changes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFVoiceStateChangedDynamic, const FString&, UserId);
/// Triggered when the list of available input audio devices is retrieved.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInputDevicesRetrievedDynamic, const TArray<FMSFAudioDeviceInfo>&, Devices);
/// Triggered when the list of available output audio devices is retrieved.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOutputDevicesRetrievedDynamic, const TArray<FMSFAudioDeviceInfo>&, Devices);

/// Triggered when the friends list is updated.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFFriendsListUpdatedDynamic, EMSFServiceType, ServiceType);
/// Triggered when a specific friend action completes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFFriendActionCompleteDynamic, const FMSFFriendActionResult&, Result);

/// Triggered when a chat message is received.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageReceivedDynamic, const FMSFChatMessage&, Message);
/// Triggered when a chat message is updated.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageUpdatedDynamic, const FMSFChatMessage&, Message);
/// Triggered when a chat message is deleted.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageDeletedDynamic, const FString&, MessageId);
/// Triggered when chat history is successfully retrieved.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMSFChatHistoryReceivedDynamic, const FString&, ChannelOrLobbyId,
	const TArray<FMSFChatMessage>&, Messages);

/**
 * @class UMSFGameInstanceSubsystem
 * @brief Subsystem providing Blueprint access to all MSF features.
 */
UCLASS()
class MSFMANAGER_API UMSFGameInstanceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	//~ Begin UGameInstanceSubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End UGameInstanceSubsystem interface
	
	/**
	 * @brief Initiates a login attempt with a specific service.
	 * @param ServiceType The backend service to use.
	 * @param Options Login credentials and configuration.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Authentication")
	void Login(EMSFServiceType ServiceType, FMSFLoginOptions Options);

	/**
	 * @brief Logs out the local user from a specific service.
	 * @param ServiceType The backend service to use.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Authentication")
	void Logout(EMSFServiceType ServiceType);
	
	/**
	 * @brief Checks if the local user is currently logged in.
	 * @param ServiceType The backend service to check.
	 * @return True if logged in.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Authentication")
	bool IsLoggedIn(EMSFServiceType ServiceType);

	/**
	 * @brief Gets the user logged in to a specific service.
	 * @param ServiceType The backend service to check.
	 * @return The local user, or an empty one if not logged in.
	 */
	UFUNCTION(BlueprintPure, Category = "MSF|Authentication")
	FMSFUserInfo GetCurrentUser(EMSFServiceType ServiceType) const;

	/// Event triggered when login completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Authentication")
	FOnMSFLoginCompleteDynamic OnLoginComplete;

	/// Event triggered when logout completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Authentication")
	FOnMSFLogoutCompleteDynamic OnLogoutComplete;


	/**
	 * @brief Creates a new game session or lobby.
	 * @param ServiceType The backend service to use.
	 * @param Options Configuration for the new session.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void CreateSession(EMSFServiceType ServiceType, FMSFCreateSessionOptions Options);

	/**
	 * @brief Starts an existing session.
	 * @param ServiceType The backend service to use.
	 * @param SessionName The local session name.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void StartSession(EMSFServiceType ServiceType, FName SessionName);

	/**
	 * @brief Ends a running session.
	 * @param ServiceType The backend service to use.
	 * @param SessionName The local session name.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void EndSession(EMSFServiceType ServiceType, FName SessionName);

	/**
	 * @brief Destroys an existing session.
	 * @param ServiceType The backend service to use.
	 * @param SessionName The local session name.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void DestroySession(EMSFServiceType ServiceType, FName SessionName);

	/**
	 * @brief Searches for available sessions.
	 * @param ServiceType The backend service to use.
	 * @param Options Configuration for the search.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void FindSessions(EMSFServiceType ServiceType, FMSFFindSessionsOptions Options);

	/**
	 * @brief Joins a specific session.
	 * @param ServiceType The backend service to use.
	 * @param Options Joining configuration.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void JoinSession(EMSFServiceType ServiceType, FMSFJoinSessionOptions Options);

	/**
	 * @brief Leaves a session.
	 * @param ServiceType The backend service to use.
	 * @param SessionName The local session name.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void LeaveSession(EMSFServiceType ServiceType, FName SessionName);
	
	/**
	 * @brief Sends a session invite to a friend.
	 * @param ServiceType The backend service to use.
	 * @param SessionName The local session name.
	 * @param FriendUserId The ID of the friend.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void SendInvite(EMSFServiceType ServiceType, FName SessionName, FString FriendUserId);

	/**
	 * @brief Accepts a received session invite.
	 * @param ServiceType The backend service to use.
	 * @param Invite The invite data to accept.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void AcceptInvite(EMSFServiceType ServiceType, const FMSFSessionInvite& Invite);

	/**
	 * @brief Checks if the local player is in a session.
	 * @details Useful to restore the UI after travelling, when the widgets are created again.
	 * @param ServiceType The backend service to check.
	 * @return True if in a session. False while it is still being created, joined or destroyed.
	 */
	UFUNCTION(BlueprintPure, Category = "MSF|Session")
	bool IsInSession(EMSFServiceType ServiceType) const;

	/**
	 * @brief Gets the session the local player is in.
	 * @param ServiceType The backend service to check.
	 * @param OutSession The state of the session, or an empty one if there is none.
	 * @return True if in a session.
	 */
	UFUNCTION(BlueprintPure, Category = "MSF|Session")
	bool GetCurrentSession(EMSFServiceType ServiceType, FMSFSessionInfo& OutSession) const;

	/**
	 * @brief Gets the players in the current session, including the local one.
	 * @details Call it when a widget is created and every time OnSessionMemberChanged is triggered.
	 * @param ServiceType The backend service to check.
	 * @return The players, or an empty list if there is no session.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "MSF|Session")
	TArray<FMSFSessionMember> GetSessionMembers(EMSFServiceType ServiceType) const;

	/// Event triggered when session creation completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnCreateSessionComplete;

	/// Event triggered when starting a session completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnStartSessionComplete;

	/// Event triggered when ending a session completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnEndSessionComplete;

	/// Event triggered when destroying a session completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnDestroySessionComplete;

	/// Event triggered when a session search completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFFindSessionsCompleteDynamic OnFindSessionsComplete;

	/// Event triggered when joining a session completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnJoinSessionComplete;

	/**
	 * @brief Event triggered when leaving a session completes.
	 * @details Also triggered when the session is left automatically, because the connection with the host was lost
	 * or because the backend closed the session.
	 */
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnLeaveSessionComplete;
	
	/// Event triggered when sending an invite completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSendInviteCompleteDynamic OnSendInviteComplete;
		
	/// Event triggered when a session invite is received.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionInviteReceivedDynamic OnSessionInviteReceived;

	/// Event triggered when another player joins or leaves the current session.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionMemberChangedDynamic OnSessionMemberChanged;

	/// Event triggered when the number of players in the current session changes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionMemberCountChangedDynamic OnSessionMemberCountChanged;

	/**
	 * @brief Performs a ClientTravel to join a resolved session.
	 * @details Leaving or destroying that session later disconnects from the game server and
	 * returns to the map this player was on before travelling.
	 * @param Result The successful session result containing a connect string.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void TravelToSession(const FMSFSessionResult& Result);
	
	/**
	 * @brief Performs a ServerTravel to load a map as a host.
	 * @details As a listen server, destroying or leaving the last created session later stops hosting
	 * and returns to the map this player was on before travelling.
	 * @param MapPath The path of the map to load.
	 * @param bIsListenServer True to host as a listen server.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void HostTravelToMap(const FString& MapPath, bool bIsListenServer = true);


	/**
	 * @brief Updates the user's rich presence status.
	 * @param ServiceType The backend service to use.
	 * @param Options The presence data to set.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Presence")
	void UpdatePresence(EMSFServiceType ServiceType, FMSFPresenceOptions Options);

	/**
	 * @brief Clears the user's rich presence status.
	 * @param ServiceType The backend service to use.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Presence")
	void ClearPresence(EMSFServiceType ServiceType);

	/// Event triggered when a presence update completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Presence")
	FOnMSFPresenceCompleteDynamic OnUpdatePresenceComplete;

	/// Event triggered when clearing presence completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Presence")
	FOnMSFPresenceCompleteDynamic OnClearPresenceComplete;


	/**
	 * @brief Joins a voice chat channel.
	 * @param ServiceType The backend service to use.
	 * @param Options Configuration for joining voice.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void JoinVoice(EMSFServiceType ServiceType, FMSFVoiceOptions Options);

	/**
	 * @brief Leaves a voice chat channel.
	 * @param ServiceType The backend service to use.
	 * @param SessionName The local session name.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void LeaveVoice(EMSFServiceType ServiceType, FName SessionName);

	/**
	 * @brief Mutes or unmutes the local microphone.
	 * @param ServiceType The backend service to use.
	 * @param bMuted True to mute.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceMuted(EMSFServiceType ServiceType, bool bMuted);

	/**
	 * @brief Deafens or undeafens the local user.
	 * @param ServiceType The backend service to use.
	 * @param bDeafened True to deafen.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceDeafened(EMSFServiceType ServiceType, bool bDeafened);

	/**
	 * @brief Checks if the local user is in a voice channel.
	 * @param ServiceType The backend service to check.
	 * @return True if in voice.
	 */
	UFUNCTION(BlueprintPure, Category = "MSF|Voice")
	bool IsInVoice(EMSFServiceType ServiceType) const;

	/**
	 * @brief Checks if the local microphone is muted with SetVoiceMuted or JoinVoice.
	 * @param ServiceType The backend service to check.
	 * @return True if muted. Being deafened does not change this value.
	 */
	UFUNCTION(BlueprintPure, Category = "MSF|Voice")
	bool IsVoiceMuted(EMSFServiceType ServiceType) const;

	/**
	 * @brief Checks if the local user is deafened.
	 * @param ServiceType The backend service to check.
	 * @return True if deafened.
	 */
	UFUNCTION(BlueprintPure, Category = "MSF|Voice")
	bool IsVoiceDeafened(EMSFServiceType ServiceType) const;

	/**
	 * @brief Sets the active audio input device.
	 * @param ServiceType The backend service to use.
	 * @param DeviceId The device identifier.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceInputDevice(EMSFServiceType ServiceType, FString DeviceId);

	/**
	 * @brief Sets the active audio output device.
	 * @param ServiceType The backend service to use.
	 * @param DeviceId The device identifier.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceOutputDevice(EMSFServiceType ServiceType, FString DeviceId);

	/**
	 * @brief Requests the list of available audio input devices.
	 * @param ServiceType The backend service to use.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void GetAvailableInputDevices(EMSFServiceType ServiceType);

	/**
	 * @brief Requests the list of available audio output devices.
	 * @param ServiceType The backend service to use.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void GetAvailableOutputDevices(EMSFServiceType ServiceType);

	/**
	 * @brief Applies advanced audio processing settings.
	 * @param ServiceType The backend service to use.
	 * @param Settings The settings to apply.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void ApplyAdvancedVoiceSettings(EMSFServiceType ServiceType, FMSFAdvancedVoiceSettings Settings);
	
	/**
	 * @brief Sets the global microphone input volume.
	 * @param ServiceType The backend service to use.
	 * @param Volume The volume multiplier.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceInputVolume(EMSFServiceType ServiceType, float Volume);

	/**
	 * @brief Sets the global speaker output volume.
	 * @param ServiceType The backend service to use.
	 * @param Volume The volume multiplier.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceOutputVolume(EMSFServiceType ServiceType, float Volume);

	/**
	 * @brief Sets the playback volume for a specific participant.
	 * @param ServiceType The backend service to use.
	 * @param UserId The participant's ID.
	 * @param Volume The volume multiplier.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetParticipantVolume(EMSFServiceType ServiceType, const FString& UserId, float Volume);

	/**
	 * @brief Mutes a specific participant locally.
	 * @param ServiceType The backend service to use.
	 * @param UserId The participant's ID.
	 * @param bMuted True to mute.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetParticipantMuted(EMSFServiceType ServiceType, const FString& UserId, bool bMuted);
	
	/**
	 * @brief Gets the playback volume for a specific participant.
	 * @param ServiceType The backend service to use.
	 * @param UserId The participant's ID.
	 * @return The current volume multiplier.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice", BlueprintPure)
	float GetParticipantVolume(EMSFServiceType ServiceType, const FString& UserId);

	/**
	 * @brief Checks if a specific participant is locally muted.
	 * @param ServiceType The backend service to use.
	 * @param UserId The participant's ID.
	 * @return True if muted.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice", BlueprintPure)
	bool IsParticipantMuted(EMSFServiceType ServiceType, const FString& UserId);

	/**
	 * @brief Returns the display name of a voice participant.
	 * @param ServiceType The backend service to use.
	 * @param UserId The participant's ID, as given by OnVoiceParticipantChanged.
	 * @return The participant's name.
	 */
	UFUNCTION(BlueprintPure, Category = "MSF|Voice")
	FString GetVoiceParticipantDisplayName(EMSFServiceType ServiceType, const FString& UserId);
	
	/// Event triggered when joining voice completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFJoinVoiceCompleteDynamic OnJoinVoiceComplete;

	/// Event triggered when leaving voice completes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFLeaveVoiceCompleteDynamic OnLeaveVoiceComplete;
	
	/// Event triggered on voice call status changes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFVoiceCallStatusChangedDynamic OnVoiceCallStatusChanged;

	/// Event triggered when a participant joins or leaves.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFVoiceParticipantChangedDynamic OnVoiceParticipantChanged;

	/// Event triggered when a participant's speaking status changes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFVoiceSpeakingStatusChangedDynamic OnVoiceSpeakingStatusChanged;

	/// Event triggered when a participant's state changes.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFVoiceStateChangedDynamic OnVoiceStateChanged;
	
	/// Event triggered when input devices are retrieved.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnInputDevicesRetrievedDynamic OnInputDevicesRetrieved;
	
	/// Event triggered when output devices are retrieved.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnOutputDevicesRetrievedDynamic OnOutputDevicesRetrieved;


	/**
	 * @brief Gets the cached friends list for a specific local user.
	 * @param ServiceType The backend service to use.
	 * @param LocalUserNum The local user index.
	 * @return An array of friend information.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	TArray<FMSFFriendInfo> GetFriendsList(EMSFServiceType ServiceType, int32 LocalUserNum);
	
	/**
	 * @brief Asynchronously fetches the latest friends list from the backend.
	 * @param ServiceType The backend service to use.
	 * @param LocalUserNum The local user index.
	 * @param OnComplete Callback on completion.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void QueryFriendsList(EMSFServiceType ServiceType, int32 LocalUserNum, FOnQueryFriendsComplete OnComplete);
	
	/**
	 * @brief Sends a friend request to another user.
	 * @param ServiceType The backend service to use.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The target user's ID.
	 * @param bIsGameFriendOnly True to add only as a game friend.
	 * @param OnComplete Callback on completion.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void SendFriendRequest(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		bool bIsGameFriendOnly, FOnFriendActionComplete OnComplete);

	/**
	 * @brief Accepts a pending friend request.
	 * @param ServiceType The backend service to use.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The target user's ID.
	 * @param OnComplete Callback on completion.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void AcceptFriendRequest(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	/**
	 * @brief Rejects a pending friend request.
	 * @param ServiceType The backend service to use.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The target user's ID.
	 * @param OnComplete Callback on completion.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void RejectFriendRequest(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	/**
	 * @brief Removes a user from the friends list.
	 * @param ServiceType The backend service to use.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The target user's ID.
	 * @param OnComplete Callback on completion.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void RemoveFriend(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	/**
	 * @brief Blocks a specific user.
	 * @param ServiceType The backend service to use.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The target user's ID.
	 * @param OnComplete Callback on completion.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void BlockUser(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	/**
	 * @brief Unblocks a previously blocked user.
	 * @param ServiceType The backend service to use.
	 * @param LocalUserNum The local user index.
	 * @param TargetUserId The target user's ID.
	 * @param OnComplete Callback on completion.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void UnblockUser(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	/// Event triggered when the friends list is updated.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Friends")
	FOnMSFFriendsListUpdatedDynamic OnFriendsListUpdated;


	/**
	 * @brief Sends a direct message to a user.
	 * @param ServiceType The backend service to use.
	 * @param RecipientId The recipient's ID.
	 * @param Message The message content.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void SendDirectMessage(EMSFServiceType ServiceType, const FString& RecipientId, const FString& Message);

	/**
	 * @brief Sends a message to a lobby or channel.
	 * @param ServiceType The backend service to use.
	 * @param LobbyId The lobby or channel ID.
	 * @param Message The message content.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void SendLobbyMessage(EMSFServiceType ServiceType, const FString& LobbyId, const FString& Message);

	/**
	 * @brief Requests message history for a lobby.
	 * @param ServiceType The backend service to use.
	 * @param LobbyId The lobby or channel ID.
	 * @param Limit Maximum number of messages.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void RequestLobbyHistory(EMSFServiceType ServiceType, const FString& LobbyId, int32 Limit = 50);

	/**
	 * @brief Requests direct message history with a user.
	 * @param ServiceType The backend service to use.
	 * @param RecipientId The recipient's ID.
	 * @param Limit Maximum number of messages.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void RequestDirectMessageHistory(EMSFServiceType ServiceType, const FString& RecipientId, int32 Limit = 50);

	/**
	 * @brief Edits a previously sent message.
	 * @param ServiceType The backend service to use.
	 * @param RecipientId The recipient or channel ID.
	 * @param MessageId The message ID.
	 * @param NewContent The new content.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void EditMessage(EMSFServiceType ServiceType, const FString& RecipientId, const FString& MessageId,
		const FString& NewContent);

	/**
	 * @brief Deletes a previously sent message.
	 * @param ServiceType The backend service to use.
	 * @param RecipientId The recipient or channel ID.
	 * @param MessageId The message ID.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void DeleteMessage(EMSFServiceType ServiceType, const FString& RecipientId, const FString& MessageId);

	/**
	 * @brief Opens a specific message in the native application.
	 * @param ServiceType The backend service to use.
	 * @param MessageId The message ID.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void OpenMessageInApp(EMSFServiceType ServiceType, const FString& MessageId);

	/**
	 * @brief Sets the visibility of the external chat overlay.
	 * @param ServiceType The backend service to use.
	 * @param bIsVisible True to show, false to hide.
	 */
	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void SetChatVisible(EMSFServiceType ServiceType, bool bIsVisible);

	/// Event triggered when a chat message is received.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Chat|Events")
	FOnMSFChatMessageReceivedDynamic OnChatMessageReceived;

	/// Event triggered when a chat message is updated.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Chat|Events")
	FOnMSFChatMessageUpdatedDynamic OnChatMessageUpdated;

	/// Event triggered when a chat message is deleted.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Chat|Events")
	FOnMSFChatMessageDeletedDynamic OnChatMessageDeleted;

	/// Event triggered when chat history is received.
	UPROPERTY(BlueprintAssignable, Category = "MSF|Chat|Events")
	FOnMSFChatHistoryReceivedDynamic OnChatHistoryReceived;

protected:
	/// Manages the instantiated backend services.
	UPROPERTY()
	TObjectPtr<UMSFServiceRegistry> ServiceRegistry;
	
private:
	/// Internal initialization of all required online services.
	void InitializeServices();

	/// Helper to execute an action on a specific session service and bind a completion delegate.
	void WithSessionService(EMSFServiceType ServiceType, FOnMSFSessionCompleteDynamic& OutDelegate,
		TFunction<void(IMSFSessionInterface*)> Action);

	/// Callback triggered when a login operation completes.
	void HandleLoginComplete(const FMSFLoginResult& Result);

	/// Callback triggered when a logout operation completes.
	void HandleLogoutComplete(const FMSFLogoutResult& Result);

	/// Callback triggered when session creation completes.
	void HandleCreateSessionComplete(const FMSFSessionResult& Result);

	/// Callback triggered when a session starts.
	void HandleStartSessionComplete(const FMSFSessionResult& Result);

	/// Callback triggered when a session ends.
	void HandleEndSessionComplete(const FMSFSessionResult& Result);

	/// Callback triggered when a session is destroyed.
	void HandleDestroySessionComplete(const FMSFSessionResult& Result);

	/// Callback triggered when a session search completes.
	void HandleFindSessionsComplete(const FMSFFindSessionsResult& Result);

	/// Callback triggered when joining a session completes.
	void HandleJoinSessionComplete(const FMSFSessionResult& Result);

	/// Callback triggered when leaving a session completes.
	void HandleLeaveSessionComplete(const FMSFSessionResult& Result);

	/// Callback triggered when sending an invite completes.
	void HandleSendInviteComplete(const FMSFInviteResult& Result);

	/// Callback triggered when another player joins or leaves the current session.
	void HandleSessionMemberChanged(const FMSFUserId& UserId, bool bJoined, EMSFServiceType ServiceType);

	/// Callback triggered when the number of players in the current session changes.
	void HandleSessionMemberCountChanged(int32 CurrentSize, int32 MaxSize, EMSFServiceType ServiceType);

	/// Leaves the session when a client loses the connection with the host, so it does not stay in a lobby without game.
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);

	/// Callback triggered when a session invite is received.
	void HandleSessionInviteReceived(const FMSFSessionInvite& Invite);

	/// Callback triggered when a presence update completes.
	void HandleUpdatePresenceComplete(const FMSFPresenceResult& Result);

	/// Callback triggered when clearing presence completes.
	void HandleClearPresenceComplete(const FMSFPresenceResult& Result);

	/// Callback triggered when joining a voice channel completes.
	void HandleJoinVoiceComplete(const FMSFVoiceResult& Result);

	/// Callback triggered when leaving a voice channel completes.
	void HandleLeaveVoiceComplete(const FMSFVoiceResult& Result);

	/// Callback triggered when the voice call status changes.
	void HandleVoiceCallStatusChanged(EMSFVoiceCallStatus Status);

	/// Callback triggered when a participant joins or leaves voice.
	void HandleVoiceParticipantChanged(const FString& UserId, bool bJoined);

	/// Callback triggered when a participant's speaking status changes.
	void HandleVoiceSpeakingStatusChanged(const FString& UserId, bool bIsSpeaking);

	/// Callback triggered when a participant's voice state updates.
	void HandleVoiceStateChanged(const FString& UserId);

	/// Callback triggered when audio input devices are retrieved.
	void HandleInputDevicesRetrieved(const TArray<FMSFAudioDeviceInfo>& Devices);

	/// Callback triggered when audio output devices are retrieved.
	void HandleOutputDevicesRetrieved(const TArray<FMSFAudioDeviceInfo>& Devices);

	/// Returns the registered service for Type/Category, or nullptr if there is none or it does not
	/// implement the interface of that category.
	UObject* GetServiceObject(EMSFServiceType Type, EMSFServiceCategory Category) const;

	/// Handles joining a session triggered from an external overlay, using the service that requested it.
	void JoinSessionFromOverlay(const FMSFJoinSessionOptions& Options, EMSFServiceType ServiceType);

	/// Callback triggered when the friends list is updated.
	void HandleFriendsListUpdated(EMSFServiceType ServiceType);
	
	/// Callback triggered when a chat message is received.
	void HandleChatMessageReceived(const FMSFChatMessage& Message);

	/// Callback triggered when a chat message is updated.
	void HandleChatMessageUpdated(const FMSFChatMessage& Message);

	/// Callback triggered when a chat message is deleted.
	void HandleChatMessageDeleted(const FString& MessageId);

	/// Callback triggered when chat history is retrieved.
	void HandleChatHistoryReceived(const FString& ChannelOrLobbyId, const TArray<FMSFChatMessage>& Messages);

	/// Remembers the current map as the one to return to, if not already in a networked game.
	void CachePreSessionMap();

	/// Disconnects from the game server or cancels the connection in progress (client), or stops hosting
	/// (listen server), after the session that started the networked game is left or destroyed.
	void LeaveGameServer(const FMSFSessionResult& Result);

	/// Cached options used for Discord rich presence updates.
	FMSFPresenceOptions CachedDiscordPresenceOptions;

	/// Service of the last session created successfully, used when hosting with HostTravelToMap.
	EMSFServiceType LastCreatedSessionService = EMSFServiceType::None;

	/// Service whose session started the current networked game, or None.
	EMSFServiceType GameSessionService = EMSFServiceType::None;

	/// Host of the session this client is travelling to or playing in. Empty when hosting.
	FMSFUserId GameHostUserId;

	/// Local name of the last session joined, used to leave it if the connection with the host is lost.
	FName LastJoinedSessionName = NAME_GameSession;

	/// Handle for the engine network failure event.
	FDelegateHandle NetworkFailureHandle;

	/// Map loaded before travelling to a networked game, without PIE prefix.
	FString PreSessionMapPath;
};
