// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiscordLocalPlayerSubsystem.h"
#include "Services/Base/MSFSessionServiceBase.h"
#include "MSFDiscordSessionService.generated.h"

UCLASS()
class MSFDISCORD_API UMSFDiscordSessionService : public UMSFSessionServiceBase
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;

	//~ Begin IMSFSessionInterface
	virtual void CreateSession(const FMSFCreateSessionOptions& Options) override;
	virtual void DestroySession(FName SessionName) override;
	virtual void JoinSession(const FMSFJoinSessionOptions& Options) override;
	virtual void LeaveSession(FName SessionName) override;

	virtual void SendInvite(FName SessionName, const FString& FriendUserId) override;
	virtual void AcceptInvite(const FMSFSessionInvite& Invite) override;
	//~ End IMSFSessionInterface

	void BindDiscordCallbacks();
	void UnbindDiscordCallbacks();

private:
	UDiscordLocalPlayerSubsystem* GetDiscordSubsystem() const;

	void LeaveLobbyInternal(FOnMSFSessionComplete& Delegate, const TCHAR* ActionName) const;

	UFUNCTION()
	void OnDiscordActivityInvite(UDiscordActivityInvite* Invite);

	UFUNCTION()
	void OnDiscordActivityJoin(FString Secret);

	void JoinLobbyWithSecret(FString Secret);
	void CheckAndProcessPendingInvite();

	UFUNCTION()
	void OnLobbyMemberAdded(FDiscordUniqueID LobbyId, FDiscordUniqueID UserId);

	UFUNCTION()
	void OnLobbyMemberRemoved(FDiscordUniqueID LobbyId, FDiscordUniqueID UserId);
	
	UFUNCTION()
	void HandleSubsystemLogin(const FMSFLoginResult& Result);

	UFUNCTION()
	void HandleSubsystemLogout(const FMSFLogoutResult& Result);

	UPROPERTY()
	TArray<TObjectPtr<UDiscordActivityInvite>> PendingDiscordInvites;

	FString PendingJoinSecret;
	int32 CachedMaxPlayers = 4;
};
