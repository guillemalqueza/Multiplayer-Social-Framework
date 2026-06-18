// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MSFTypes.h"
#include "MSFGameInstanceSubsystem.generated.h"

class IMSFSessionInterface;
class UMSFServiceRegistry;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLoginCompleteDynamic, const FMSFLoginResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLogoutCompleteDynamic, bool, bWasSuccessful);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFSessionCompleteDynamic, const FMSFSessionResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFFindSessionsCompleteDynamic, const FMSFFindSessionsResult&, Result);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFSendInviteCompleteDynamic, const FMSFInviteResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFSessionInviteReceivedDynamic, const FMSFSessionInvite&, Invite);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFPresenceCompleteDynamic, const FMSFPresenceResult&, Result);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFJoinVoiceCompleteDynamic, const FMSFVoiceResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMSFLeaveVoiceCompleteDynamic, const FMSFVoiceResult&, Result);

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
	
	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFJoinVoiceCompleteDynamic OnJoinVoiceComplete;

	UPROPERTY(BlueprintAssignable, Category = "MSF|Voice")
	FOnMSFLeaveVoiceCompleteDynamic OnLeaveVoiceComplete;

protected:
	UPROPERTY()
	TObjectPtr<UMSFServiceRegistry> ServiceRegistry;
	
private:
	void InitializeServices();

	void WithSessionService(EMSFServiceType ServiceType, FOnMSFSessionCompleteDynamic& OutDelegate,
		TFunction<void(IMSFSessionInterface*)> Action);

	void HandleLoginComplete(const FMSFLoginResult& Result);
	void HandleLogoutComplete(bool bWasSuccessful);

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

	FMSFPresenceOptions CachedDiscordPresenceOptions;
};
