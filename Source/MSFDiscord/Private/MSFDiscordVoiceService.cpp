// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFDiscordVoiceService.h"
 
#include "MSFLog.h"
 
#if PLATFORM_ANDROID
#include "AndroidPermissionCallbackProxy.h"
#include "AndroidPermissionFunctionLibrary.h"
#endif

void UMSFDiscordVoiceService::Initialize()
{
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Initialized"));
}
 
void UMSFDiscordVoiceService::Shutdown()
{
	if (bIsInVoice)
	{
		UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
		if (Discord && Discord->Client && ActiveLobbyId.Value != 0)
		{
			Discord->Client->EndCall(
				ActiveLobbyId,
				FDiscordClientEndCallCallback::CreateLambda([]()
				{
					UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Call ended on shutdown"));
				})
			);
		}
	}
 
	bIsInVoice = false;
	bIsMuted = false;
	bIsDeafened = false;
	ActiveLobbyId.Value = 0;
 
	IMSFVoiceInterface::Shutdown();
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Shutdown"));
}
 
UDiscordLocalPlayerSubsystem* UMSFDiscordVoiceService::GetDiscordSubsystem() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const ULocalPlayer* LP = World->GetGameInstance()->GetFirstGamePlayer())
		{
			return LP->GetSubsystem<UDiscordLocalPlayerSubsystem>();
		}
	}
	return nullptr;
}
 
void UMSFDiscordVoiceService::JoinVoice(const FMSFVoiceOptions& Options)
{
	if (bIsInVoice)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Already in voice"));
		FMSFVoiceResult Result;
		Result.bWasSuccessful = true;
		Result.ServiceUsed = EMSFServiceType::Discord;
		OnJoinVoiceCompleteDelegate.Broadcast(Result);
		return;
	}
 
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: Discord client not available"));
		OnJoinVoiceCompleteDelegate.Broadcast(
			FMSFVoiceResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available.")));
		return;
	}

	TArray<FDiscordUniqueID> LobbyIds = Discord->Client->GetLobbyIds();
	if (LobbyIds.IsEmpty())
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: No active lobby to join voice"));
		OnJoinVoiceCompleteDelegate.Broadcast(
			FMSFVoiceResult::MakeFail(EMSFServiceType::Discord,
				TEXT("No active Discord lobby. Create or join a lobby before joining voice.")));
		return;
	}
 
#if PLATFORM_ANDROID
	const FString RecordPermission = TEXT("android.permission.RECORD_AUDIO");
	
	TArray<FString> PermissionsToRequest;
	
	if (!UAndroidPermissionFunctionLibrary::CheckPermission(RecordPermission))
	{
		PermissionsToRequest.Add(RecordPermission);
	}

	if (PermissionsToRequest.Num() > 0)
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Required permissions are missing. Requesting from Android OS"));

		PendingVoiceOptions = Options;

		UAndroidPermissionCallbackProxy::GetInstance()->OnPermissionsGrantedDynamicDelegate.AddDynamic(
			this, &UMSFDiscordVoiceService::OnAndroidMicrophonePermissionGranted);

		UAndroidPermissionFunctionLibrary::AcquirePermissions(PermissionsToRequest);
		return;
	}
#endif

	ActiveLobbyId = LobbyIds.Last();
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Starting call in lobby %llu"),
		ActiveLobbyId.Value);
 
	UDiscordCall* Call = Discord->Client->StartCall(ActiveLobbyId);
	if (!Call)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: StartCall returned null for lobby %llu"),
			ActiveLobbyId.Value);
		OnJoinVoiceCompleteDelegate.Broadcast(
			FMSFVoiceResult::MakeFail(EMSFServiceType::Discord, TEXT("StartCall failed.")));
		return;
	}
 
	if (Options.bMuted)
	{
		Call->SetSelfMute(true);
		bIsMuted = true;
	}
	else
	{
		Call->SetSelfMute(false);
	}
 
	if (Options.bDeafened)
	{
		Call->SetSelfDeaf(true);
		bIsDeafened = true;
	}
	else
	{
		Call->SetSelfDeaf(false);
	}
 
	TWeakObjectPtr<UMSFDiscordVoiceService> WeakThis(this);

	Call->SetStatusChangedCallback(FDiscordCallOnStatusChanged::CreateLambda([WeakThis](EDiscordCallStatus Status, EDiscordCallError Error, int ErrorCode)
	{
		if (!WeakThis.IsValid()) return;

		if (Error != EDiscordCallError::None)
		{
			UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: Discord Voice Error. Code: %d"), ErrorCode);
			WeakThis->GetOnVoiceCallStatusChangedDelegate().Broadcast(EMSFVoiceCallStatus::Error);
			return;
		}

		EMSFVoiceCallStatus MSFStatus = EMSFVoiceCallStatus::Disconnected;
		switch (Status)
		{
			case EDiscordCallStatus::Joining: 
				MSFStatus = EMSFVoiceCallStatus::Joining; break;
			case EDiscordCallStatus::Connecting:
			case EDiscordCallStatus::SignalingConnected: 
				MSFStatus = EMSFVoiceCallStatus::Connecting; break;
			case EDiscordCallStatus::Connected: 
				MSFStatus = EMSFVoiceCallStatus::Connected; break;
			case EDiscordCallStatus::Reconnecting: 
				MSFStatus = EMSFVoiceCallStatus::Reconnecting; break;
			case EDiscordCallStatus::Disconnected:
			case EDiscordCallStatus::Disconnecting: 
				MSFStatus = EMSFVoiceCallStatus::Disconnected; break;
		}

		WeakThis->GetOnVoiceCallStatusChangedDelegate().Broadcast(MSFStatus);
	}));

	Call->SetParticipantChangedCallback(FDiscordCallOnParticipantChanged::CreateLambda([WeakThis](FDiscordUniqueID UserID, bool bJoined)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->GetOnVoiceParticipantChangedDelegate().Broadcast(UserID.ToString(), bJoined);
		}
	}));

	Call->SetSpeakingStatusChangedCallback(FDiscordCallOnSpeakingStatusChanged::CreateLambda([WeakThis](FDiscordUniqueID UserID, bool bSpeaking)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->GetOnVoiceSpeakingStatusChangedDelegate().Broadcast(UserID.ToString(), bSpeaking);
		}
	}));

	Call->SetOnVoiceStateChangedCallback(FDiscordCallOnVoiceStateChanged::CreateLambda([WeakThis](FDiscordUniqueID UserID)
	{
		if (WeakThis.IsValid())
		{
			WeakThis->GetOnVoiceStateChangedDelegate().Broadcast(UserID.ToString());
		}
	}));
 
	bIsInVoice = true;
 
	FMSFVoiceResult Result;
	Result.bWasSuccessful = true;
	Result.ServiceUsed = EMSFServiceType::Discord;
	OnJoinVoiceCompleteDelegate.Broadcast(Result);
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Joined voice successfully in lobby %llu"),
		ActiveLobbyId.Value);
}
 
void UMSFDiscordVoiceService::LeaveVoice(FName SessionName)
{
	if (!bIsInVoice)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Not in voice"));
		FMSFVoiceResult Result;
		Result.bWasSuccessful = true;
		Result.ServiceUsed = EMSFServiceType::Discord;
		OnLeaveVoiceCompleteDelegate.Broadcast(Result);
		return;
	}
 
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: Discord client not available"));
		OnLeaveVoiceCompleteDelegate.Broadcast(
			FMSFVoiceResult::MakeFail(EMSFServiceType::Discord, TEXT("Discord client not available.")));
		return;
	}
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Ending call in lobby %llu"),
		ActiveLobbyId.Value);
 
	TWeakObjectPtr<UMSFDiscordVoiceService> WeakThis(this);
	Discord->Client->EndCall(
		ActiveLobbyId,
		FDiscordClientEndCallCallback::CreateLambda([WeakThis]()
		{
			if (!WeakThis.IsValid()) return;

			UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Left voice successfully"));
			WeakThis->bIsInVoice = false;
			WeakThis->bIsMuted = false;
			WeakThis->bIsDeafened = false;
			WeakThis->ActiveLobbyId.Value = 0;

			FMSFVoiceResult VoiceResult;
			VoiceResult.bWasSuccessful = true;
			VoiceResult.ServiceUsed = EMSFServiceType::Discord;
			WeakThis->OnLeaveVoiceCompleteDelegate.Broadcast(VoiceResult);
		})
	);
}
 
void UMSFDiscordVoiceService::SetMuted(bool bNewMuted)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for SetMuted"));
		return;
	}
 
	Discord->Client->SetSelfMuteAll(bNewMuted);
	bIsMuted = bNewMuted;
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Mute set to %s"),
		bNewMuted ? TEXT("true") : TEXT("false"));
}
 
void UMSFDiscordVoiceService::SetDeafened(bool bNewDeafened)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for SetDeafened"));
		return;
	}
 
	Discord->Client->SetSelfDeafAll(bNewDeafened);
	bIsDeafened = bNewDeafened;
 
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Deafened set to %s"),
		bNewDeafened ? TEXT("true") : TEXT("false"));
}

void UMSFDiscordVoiceService::SetInputDevice(const FString& DeviceId)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client)
	{
		Discord->Client->SetInputDevice(
			DeviceId,
			FDiscordClientSetInputDeviceCallback::CreateLambda([DeviceId](UDiscordClientResult* Result)
			{
				if (Result->Successful())
				{
					UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Input device set successfully to %s"), *DeviceId);
				}
				else
				{
					UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: Failed to set input device: %s"), *Result->Error());
				}
			})
		);
	}
	else
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for SetInputDevice"));
	}
}

void UMSFDiscordVoiceService::SetOutputDevice(const FString& DeviceId)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client)
	{
		Discord->Client->SetOutputDevice(
			DeviceId,
			FDiscordClientSetOutputDeviceCallback::CreateLambda([DeviceId](UDiscordClientResult* Result)
			{
				if (Result->Successful())
				{
					UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Output device set successfully to %s"), *DeviceId);
				}
				else
				{
					UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: Failed to set output device: %s"), *Result->Error());
				}
			})
		);
	}
	else
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for SetOutputDevice"));
	}
}

void UMSFDiscordVoiceService::GetAvailableInputDevices()
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client)
	{
		Discord->Client->GetInputDevices(
			FDiscordClientGetInputDevicesCallback::CreateLambda([this](const TArray<UDiscordAudioDevice*>& Devices)
			{
				TArray<FMSFAudioDeviceInfo> MSFDevices;
				for (auto* Device : Devices)
				{
					if (Device)
					{
						FMSFAudioDeviceInfo Info;
						Info.DeviceId = Device->Id();
						Info.DisplayName = Device->Name();
						MSFDevices.Add(Info);
					}
				}
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Retrieved %d available input devices"), MSFDevices.Num());
				OnInputDevicesRetrievedDelegate.Broadcast(MSFDevices);
			})
		);
	}
	else
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for GetAvailableInputDevices"));
	}
}

void UMSFDiscordVoiceService::GetAvailableOutputDevices()
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client)
	{
		Discord->Client->GetOutputDevices(
			FDiscordClientGetOutputDevicesCallback::CreateLambda([this](const TArray<UDiscordAudioDevice*>& Devices)
			{
				TArray<FMSFAudioDeviceInfo> MSFDevices;
				for (auto* Device : Devices)
				{
					if (Device)
					{
						FMSFAudioDeviceInfo Info;
						Info.DeviceId = Device->Id();
						Info.DisplayName = Device->Name();
						MSFDevices.Add(Info);
					}
				}
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Retrieved %d available output devices"), MSFDevices.Num());
				OnOutputDevicesRetrievedDelegate.Broadcast(MSFDevices);
			})
		);
	}
	else
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for GetAvailableOutputDevices"));
	}
}

void UMSFDiscordVoiceService::ApplyAdvancedVoiceSettings(const FMSFAdvancedVoiceSettings& Settings)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (!Discord || !Discord->Client)
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available to apply voice settings"));
		return;
	}

	Discord->Client->SetEchoCancellation(Settings.bEnableEchoCancellation);
	Discord->Client->SetAutomaticGainControl(Settings.bEnableAutomaticGainControl);

	if (Settings.bEnableHighQualityNoiseCancellation)
	{
		Discord->Client->SetNoiseCancellation(true);
	}
	else
	{
		Discord->Client->SetNoiseCancellation(false);
		Discord->Client->SetNoiseSuppression(Settings.bEnableNoiseSuppression);
	}
    
	UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Advanced voice settings applied successfully"));
}

void UMSFDiscordVoiceService::SetInputVolume(float Volume)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client)
	{
		Discord->Client->SetInputVolume(Volume);
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Input volume set to %f"), Volume);
	}
	else
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for SetInputVolume"));
	}
}

void UMSFDiscordVoiceService::SetOutputVolume(float Volume)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client)
	{
		Discord->Client->SetOutputVolume(Volume);
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Output volume set to %f"), Volume);
	}
	else
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Discord client not available for SetOutputVolume"));
	}
}

void UMSFDiscordVoiceService::SetParticipantVolume(const FString& UserId, float Volume)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client && ActiveLobbyId.Value != 0)
	{
		uint64 TargetId = FCString::Strtoui64(*UserId, nullptr, 10);
		if (TargetId > 0)
		{
			FDiscordUniqueID DiscordUserId;
			DiscordUserId.Value = TargetId;

			if (UDiscordCall* Call = Discord->Client->GetCall(ActiveLobbyId))
			{
				Call->SetParticipantVolume(DiscordUserId, Volume);
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Set volume to %f for user %llu"), Volume, TargetId);
			}
		}
	}
	else
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Cannot set participant volume, client unavailable or no active lobby"));
	}
}

float UMSFDiscordVoiceService::GetParticipantVolume(const FString& UserId) const
{
    UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
    if (Discord && Discord->Client && ActiveLobbyId.Value != 0)
    {
        uint64 TargetId = FCString::Strtoui64(*UserId, nullptr, 10);
        FDiscordUniqueID DiscordUserId;
        DiscordUserId.Value = TargetId;
        
        if (UDiscordCall* Call = Discord->Client->GetCall(ActiveLobbyId))
        {
            return Call->GetParticipantVolume(DiscordUserId);
        }
    }

    UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Cannot get participant volume, client unavailable or no active lobby"));
    return 1.0f;
}

void UMSFDiscordVoiceService::SetParticipantMuted(const FString& UserId, bool bMuted)
{
	UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
	if (Discord && Discord->Client && ActiveLobbyId.Value != 0)
	{
		uint64 TargetId = FCString::Strtoui64(*UserId, nullptr, 10);
		if (TargetId > 0)
		{
			FDiscordUniqueID DiscordUserId;
			DiscordUserId.Value = TargetId;

			if (UDiscordCall* Call = Discord->Client->GetCall(ActiveLobbyId))
			{
				Call->SetLocalMute(DiscordUserId, bMuted);
				UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: Muted user %llu: %s"), TargetId, bMuted ? TEXT("true") : TEXT("false"));
			}
		}
	}
	else
	{
		UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Cannot set participant muted, client unavailable or no active lobby"));
	}
}

bool UMSFDiscordVoiceService::IsParticipantMuted(const FString& UserId) const
{
    UDiscordLocalPlayerSubsystem* Discord = GetDiscordSubsystem();
    if (Discord && Discord->Client && ActiveLobbyId.Value != 0)
    {
        uint64 TargetId = FCString::Strtoui64(*UserId, nullptr, 10);
        FDiscordUniqueID DiscordUserId;
        DiscordUserId.Value = TargetId;
        
        if (UDiscordCall* Call = Discord->Client->GetCall(ActiveLobbyId))
        {
            return Call->GetLocalMute(DiscordUserId);
        }
    }

    UE_LOG(LogMSFDiscord, Warning, TEXT("MSFDiscordVoiceService: Cannot check if participant is muted, client unavailable or no active lobby"));
    return false;
}

void UMSFDiscordVoiceService::OnAndroidMicrophonePermissionGranted(const TArray<FString>& Permissions, const TArray<bool>& GrantResults)
{
#if PLATFORM_ANDROID
	UAndroidPermissionCallbackProxy::GetInstance()->OnPermissionsGrantedDynamicDelegate.RemoveAll(this);

	int32 MicroIndex = Permissions.Find(TEXT("android.permission.RECORD_AUDIO"));
	bool bMicroGranted = (MicroIndex != INDEX_NONE && GrantResults.IsValidIndex(MicroIndex) && GrantResults[MicroIndex]);

	if (bMicroGranted)
	{
		UE_LOG(LogMSFDiscord, Log, TEXT("MSFDiscordVoiceService: RECORD_AUDIO permission successfully granted."));

		JoinVoice(PendingVoiceOptions);
	}
	else
	{
		UE_LOG(LogMSFDiscord, Error, TEXT("MSFDiscordVoiceService: RECORD_AUDIO permission denied. Microphone is mandatory."));
		OnJoinVoiceCompleteDelegate.Broadcast(
			FMSFVoiceResult::MakeFail(EMSFServiceType::Discord, TEXT("Microphone permission was denied.")));
	}
#endif
}
