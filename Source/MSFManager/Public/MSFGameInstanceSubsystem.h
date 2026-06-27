// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MSFTypes.h"
#include "Interfaces/MSFFriendsInterface.h"
#include "MSFGameInstanceSubsystem.generated.h"

class IMSFSessionInterface;
class UMSFServiceRegistry;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLoginCompleteDynamic, const FMSFLoginResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLogoutCompleteDynamic, const FMSFLogoutResult&, Result);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFSessionCompleteDynamic, const FMSFSessionResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFFindSessionsCompleteDynamic, const FMSFFindSessionsResult&, Result);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFSendInviteCompleteDynamic, const FMSFInviteResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFSessionInviteReceivedDynamic, const FMSFSessionInvite&, Invite);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFPresenceCompleteDynamic, const FMSFPresenceResult&, Result);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFJoinVoiceCompleteDynamic, const FMSFVoiceResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLeaveVoiceCompleteDynamic, const FMSFVoiceResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFVoiceCallStatusChangedDynamic, EMSFVoiceCallStatus, Status);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMSFVoiceParticipantChangedDynamic, const FString&, UserId, bool, bJoined);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMSFVoiceSpeakingStatusChangedDynamic, const FString&, UserId, bool, bIsSpeaking);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFVoiceStateChangedDynamic, const FString&, UserId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInputDevicesRetrievedDynamic, const TArray<FMSFAudioDeviceInfo>&, Devices);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOutputDevicesRetrievedDynamic, const TArray<FMSFAudioDeviceInfo>&, Devices);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFFriendsListUpdatedDynamic, EMSFServiceType, ServiceType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFFriendActionCompleteDynamic, const FMSFFriendActionResult&, Result);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageReceivedDynamic, const FMSFChatMessage&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageUpdatedDynamic, const FMSFChatMessage&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFChatMessageDeletedDynamic, const FString&, MessageId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMSFChatHistoryReceivedDynamic, const FString&, ChannelOrLobbyId,
	const TArray<FMSFChatMessage>&, Messages);

/**
 * 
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
	
	UFUNCTION(BlueprintCallable, Category = "MSF|Authentication")
	void Login(EMSFServiceType ServiceType, FMSFLoginOptions Options);

	UFUNCTION(BlueprintCallable, Category = "MSF|Authentication")
	void Logout(EMSFServiceType ServiceType);
	
	UFUNCTION(BlueprintCallable, Category = "MSF|Authentication")
	bool IsLoggedIn(EMSFServiceType ServiceType);

	UPROPERTY(BlueprintAssignable, Category = "MSF|Authentication")
	FOnMSFLoginCompleteDynamic OnLoginComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Authentication")
	FOnMSFLogoutCompleteDynamic OnLogoutComplete;

	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void CreateSession(EMSFServiceType ServiceType, FMSFCreateSessionOptions Options);

	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void StartSession(EMSFServiceType ServiceType, FName SessionName);

	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void EndSession(EMSFServiceType ServiceType, FName SessionName);

	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void DestroySession(EMSFServiceType ServiceType, FName SessionName);

	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void FindSessions(EMSFServiceType ServiceType, FMSFFindSessionsOptions Options);

	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void JoinSession(EMSFServiceType ServiceType, FMSFJoinSessionOptions Options);

	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void LeaveSession(EMSFServiceType ServiceType, FName SessionName);
	
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void SendInvite(EMSFServiceType ServiceType, FName SessionName, FString FriendUserId);

	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void AcceptInvite(EMSFServiceType ServiceType, const FMSFSessionInvite& Invite);

	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnCreateSessionComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnStartSessionComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnEndSessionComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnDestroySessionComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFFindSessionsCompleteDynamic OnFindSessionsComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnJoinSessionComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionCompleteDynamic OnLeaveSessionComplete;
	
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSendInviteCompleteDynamic OnSendInviteComplete;
		
	UPROPERTY(BlueprintAssignable, Category = "MSF|Session")
	FOnMSFSessionInviteReceivedDynamic OnSessionInviteReceived;

	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void TravelToSession(const FMSFSessionResult& Result);
	
	UFUNCTION(BlueprintCallable, Category = "MSF|Session")
	void HostTravelToMap(const FString& MapPath, bool bIsListenServer = true);

	UFUNCTION(BlueprintCallable, Category = "MSF|Presence")
	void UpdatePresence(EMSFServiceType ServiceType, FMSFPresenceOptions Options);

	UFUNCTION(BlueprintCallable, Category = "MSF|Presence")
	void ClearPresence(EMSFServiceType ServiceType);

	UPROPERTY(BlueprintAssignable, Category = "MSF|Presence")
	FOnMSFPresenceCompleteDynamic OnUpdatePresenceComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Presence")
	FOnMSFPresenceCompleteDynamic OnClearPresenceComplete;

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void JoinVoice(EMSFServiceType ServiceType, FMSFVoiceOptions Options);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void LeaveVoice(EMSFServiceType ServiceType, FName SessionName);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceMuted(EMSFServiceType ServiceType, bool bMuted);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceDeafened(EMSFServiceType ServiceType, bool bDeafened);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceInputDevice(EMSFServiceType ServiceType, FString DeviceId);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceOutputDevice(EMSFServiceType ServiceType, FString DeviceId);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void GetAvailableInputDevices(EMSFServiceType ServiceType);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void GetAvailableOutputDevices(EMSFServiceType ServiceType);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void ApplyAdvancedVoiceSettings(EMSFServiceType ServiceType, FMSFAdvancedVoiceSettings Settings);
	
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceInputVolume(EMSFServiceType ServiceType, float Volume);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetVoiceOutputVolume(EMSFServiceType ServiceType, float Volume);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetParticipantVolume(EMSFServiceType ServiceType, const FString& UserId, float Volume);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice")
	void SetParticipantMuted(EMSFServiceType ServiceType, const FString& UserId, bool bMuted);
	
	UFUNCTION(BlueprintCallable, Category = "MSF|Voice", BlueprintPure)
	float GetParticipantVolume(EMSFServiceType ServiceType, const FString& UserId);

	UFUNCTION(BlueprintCallable, Category = "MSF|Voice", BlueprintPure)
	bool IsParticipantMuted(EMSFServiceType ServiceType, const FString& UserId);
	
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFJoinVoiceCompleteDynamic OnJoinVoiceComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFLeaveVoiceCompleteDynamic OnLeaveVoiceComplete;
	
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFVoiceCallStatusChangedDynamic OnVoiceCallStatusChanged;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFVoiceParticipantChangedDynamic OnVoiceParticipantChanged;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFVoiceSpeakingStatusChangedDynamic OnVoiceSpeakingStatusChanged;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFVoiceStateChangedDynamic OnVoiceStateChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnInputDevicesRetrievedDynamic OnInputDevicesRetrieved;
	
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnOutputDevicesRetrievedDynamic OnOutputDevicesRetrieved;

	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	TArray<FMSFFriendInfo> GetFriendsList(EMSFServiceType ServiceType, int32 LocalUserNum);
	
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void QueryFriendsList(EMSFServiceType ServiceType, int32 LocalUserNum, FOnQueryFriendsComplete OnComplete);
	
	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void SendFriendRequest(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		bool bIsGameFriendOnly, FOnFriendActionComplete OnComplete);

	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void AcceptFriendRequest(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void RejectFriendRequest(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void RemoveFriend(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void BlockUser(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	UFUNCTION(BlueprintCallable, Category = "MSF|Friends")
	void UnblockUser(EMSFServiceType ServiceType, int32 LocalUserNum, const FMSFUserId& TargetUserId,
		FOnFriendActionComplete OnComplete);

	UPROPERTY(BlueprintAssignable, Category = "MSF|Friends")
	FOnMSFFriendsListUpdatedDynamic OnFriendsListUpdated;

	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void SendDirectMessage(EMSFServiceType ServiceType, const FString& RecipientId, const FString& Message);

	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void SendLobbyMessage(EMSFServiceType ServiceType, const FString& LobbyId, const FString& Message);

	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void RequestLobbyHistory(EMSFServiceType ServiceType, const FString& LobbyId, int32 Limit = 50);

	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void RequestDirectMessageHistory(EMSFServiceType ServiceType, const FString& RecipientId, int32 Limit = 50);

	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void EditMessage(EMSFServiceType ServiceType, const FString& RecipientId, const FString& MessageId,
		const FString& NewContent);

	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void DeleteMessage(EMSFServiceType ServiceType, const FString& RecipientId, const FString& MessageId);

	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void OpenMessageInApp(EMSFServiceType ServiceType, const FString& MessageId);

	UFUNCTION(BlueprintCallable, Category = "MSF|Chat")
	void SetChatVisible(EMSFServiceType ServiceType, bool bIsVisible);

	UPROPERTY(BlueprintAssignable, Category = "MSF|Chat|Events")
	FOnMSFChatMessageReceivedDynamic OnChatMessageReceived;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Chat|Events")
	FOnMSFChatMessageUpdatedDynamic OnChatMessageUpdated;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Chat|Events")
	FOnMSFChatMessageDeletedDynamic OnChatMessageDeleted;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Chat|Events")
	FOnMSFChatHistoryReceivedDynamic OnChatHistoryReceived;

protected:
	UPROPERTY()
	TObjectPtr<UMSFServiceRegistry> ServiceRegistry;
	
private:
	void InitializeServices();

	void WithSessionService(EMSFServiceType ServiceType, FOnMSFSessionCompleteDynamic& OutDelegate,
		TFunction<void(IMSFSessionInterface*)> Action);

	void HandleLoginComplete(const FMSFLoginResult& Result);
	void HandleLogoutComplete(const FMSFLogoutResult& Result);

	void HandleCreateSessionComplete(const FMSFSessionResult& Result);
	void HandleStartSessionComplete(const FMSFSessionResult& Result);
	void HandleEndSessionComplete(const FMSFSessionResult& Result);
	void HandleDestroySessionComplete(const FMSFSessionResult& Result);
	void HandleFindSessionsComplete(const FMSFFindSessionsResult& Result);
	void HandleJoinSessionComplete(const FMSFSessionResult& Result);
	void HandleLeaveSessionComplete(const FMSFSessionResult& Result);

	void HandleSendInviteComplete(const FMSFInviteResult& Result);
	void HandleSessionInviteReceived(const FMSFSessionInvite& Invite);

	void HandleUpdatePresenceComplete(const FMSFPresenceResult& Result);
	void HandleClearPresenceComplete(const FMSFPresenceResult& Result);

	void HandleJoinVoiceComplete(const FMSFVoiceResult& Result);
	void HandleLeaveVoiceComplete(const FMSFVoiceResult& Result);
	void HandleVoiceCallStatusChanged(EMSFVoiceCallStatus Status);
	void HandleVoiceParticipantChanged(const FString& UserId, bool bJoined);
	void HandleVoiceSpeakingStatusChanged(const FString& UserId, bool bIsSpeaking);
	void HandleVoiceStateChanged(const FString& UserId);
	void HandleInputDevicesRetrieved(const TArray<FMSFAudioDeviceInfo>& Devices);
	void HandleOutputDevicesRetrieved(const TArray<FMSFAudioDeviceInfo>& Devices);

	void JoinSessionFromOverlay(const FMSFJoinSessionOptions& Options);

	void HandleFriendsListUpdated(EMSFServiceType ServiceType);
	
	void HandleChatMessageReceived(const FMSFChatMessage& Message);
	void HandleChatMessageUpdated(const FMSFChatMessage& Message);
	void HandleChatMessageDeleted(const FString& MessageId);
	void HandleChatHistoryReceived(const FString& ChannelOrLobbyId, const TArray<FMSFChatMessage>& Messages);

	FMSFPresenceOptions CachedDiscordPresenceOptions;
};
