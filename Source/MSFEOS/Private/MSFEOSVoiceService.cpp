// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFEOSVoiceService.h"

#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "MSFLog.h"
#include "OnlineSubsystemUtils.h"
#include "OnlineSubsystemEOS/Private/OnlineSubsystemEOS.h"
#include "VoiceChat.h"

#if PLATFORM_ANDROID
#include "AndroidPermissionCallbackProxy.h"
#include "AndroidPermissionFunctionLibrary.h"
#endif

void UMSFEOSVoiceService::Initialize()
{
    UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Initialized using VoiceChat Interface"));
}

void UMSFEOSVoiceService::Shutdown()
{
#if PLATFORM_ANDROID
    if (UAndroidPermissionCallbackProxy* Proxy = UAndroidPermissionCallbackProxy::GetInstance())
    {
        Proxy->OnPermissionsGrantedDynamicDelegate.RemoveAll(this);
    }
#endif

    UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Shutdown"));
    IMSFVoiceInterface::Shutdown();
}

IVoiceChatUser* UMSFEOSVoiceService::GetVoiceChatUser() const
{
    IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld(), FName("EOS"));
    if (!Subsystem)
    {
        UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSVoiceService: Subsystem is NULL"));
        return nullptr;
    }

    IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface();
    if (!Identity.IsValid())
    {
        UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSVoiceService: Identity interface is NULL"));
        return nullptr;
    }

    FUniqueNetIdPtr UserId = Identity->GetUniquePlayerId(0);
    if (!UserId.IsValid())
    {
        UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSVoiceService: UserId is NULL. Local player is not ready or not logged in."));
        return nullptr;
    }

    FOnlineSubsystemEOS* EOSSub = static_cast<FOnlineSubsystemEOS*>(Subsystem);
    IVoiceChatUser* VoiceUser = EOSSub->GetVoiceChatUserInterface(*UserId);
    
    if (!VoiceUser)
    {
        UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSVoiceService: GetVoiceChatUserInterface returned NULL for user %s"), *UserId->ToString());
        return nullptr;
    }

    return VoiceUser;
}

void UMSFEOSVoiceService::JoinVoice(const FMSFVoiceOptions& Options)
{
    IVoiceChatUser* VoiceUser = GetVoiceChatUser();
    if (!VoiceUser)
    {
        UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSVoiceService: VoiceChatUser not available yet"));
        OnJoinVoiceCompleteDelegate.Broadcast(
            FMSFVoiceResult::MakeFail(EMSFServiceType::EOS, TEXT("EOS VoiceChatUser is not available.")));
        return;
    }

    if (bIsInVoice)
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: Already in voice"));
        FMSFVoiceResult Result;
        Result.bWasSuccessful = true;
        Result.ServiceUsed = EMSFServiceType::EOS;
        OnJoinVoiceCompleteDelegate.Broadcast(Result);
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
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Required microphone permission is missing. Requesting from Android OS"));

        PendingVoiceOptions = Options;

        UAndroidPermissionCallbackProxy::GetInstance()->OnPermissionsGrantedDynamicDelegate.AddDynamic(
            this, &UMSFEOSVoiceService::OnAndroidMicrophonePermissionGranted);

        UAndroidPermissionFunctionLibrary::AcquirePermissions(PermissionsToRequest);
        return;
    }
#endif

    ExecuteJoinVoice(Options);
}

void UMSFEOSVoiceService::ExecuteJoinVoice(const FMSFVoiceOptions& Options)
{
    IVoiceChatUser* VoiceUser = GetVoiceChatUser();
    if (!VoiceUser)
    {
        UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSVoiceService: VoiceChatUser became unavailable during JoinVoice"));
        OnJoinVoiceCompleteDelegate.Broadcast(
            FMSFVoiceResult::MakeFail(EMSFServiceType::EOS, TEXT("Voice user interface lost before final join.")));
        return;
    }

    bIsInVoice = true;

    SetMuted(Options.bMuted);
    SetDeafened(Options.bDeafened);

    VoiceUser->TransmitToAllChannels();

    UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Joined voice successfully"));

    FMSFVoiceResult Result;
    Result.bWasSuccessful = true;
    Result.ServiceUsed = EMSFServiceType::EOS;
    OnJoinVoiceCompleteDelegate.Broadcast(Result);
}

void UMSFEOSVoiceService::OnAndroidMicrophonePermissionGranted(const TArray<FString>& Permissions, const TArray<bool>& GrantResults)
{
#if PLATFORM_ANDROID
    UAndroidPermissionCallbackProxy::GetInstance()->OnPermissionsGrantedDynamicDelegate.RemoveAll(this);

    int32 MicroIndex = Permissions.Find(TEXT("android.permission.RECORD_AUDIO"));
    bool bMicroGranted = (MicroIndex != INDEX_NONE && GrantResults.IsValidIndex(MicroIndex) && GrantResults[MicroIndex]);

    if (bMicroGranted)
    {
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: RECORD_AUDIO permission successfully granted. Continuing JoinVoice"));
        ExecuteJoinVoice(PendingVoiceOptions);
    }
    else
    {
        UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSVoiceService: RECORD_AUDIO permission denied. Microphone is mandatory for voice services."));
        FMSFVoiceResult Result;
        Result.bWasSuccessful = false;
        Result.ErrorMessage = TEXT("Microphone permission was denied by the user.");
        Result.ServiceUsed = EMSFServiceType::EOS;
        OnJoinVoiceCompleteDelegate.Broadcast(Result);
    }
#endif
}

void UMSFEOSVoiceService::LeaveVoice(FName SessionName)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->LeaveChannel(SessionName.ToString(), FOnVoiceChatChannelLeaveCompleteDelegate::CreateLambda(
            [this](const FString& ChannelName, const FVoiceChatResult& Result)
            {
                bIsInVoice = false;

                FMSFVoiceResult VoiceResult;
                VoiceResult.bWasSuccessful = Result.IsSuccess();
                VoiceResult.ServiceUsed = EMSFServiceType::EOS;

                if (Result.IsSuccess())
                {
                    UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Left voice successfully"));
                }
                else
                {
                    UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSVoiceService: Failed to leave voice channel: %s"), *Result.ErrorDesc);
                }

                OnLeaveVoiceCompleteDelegate.Broadcast(VoiceResult);
            }
        ));
    }
    else
    {
        bIsInVoice = false;
        
        FMSFVoiceResult Result;
        Result.bWasSuccessful = true;
        Result.ServiceUsed = EMSFServiceType::EOS;
        OnLeaveVoiceCompleteDelegate.Broadcast(Result);
    }
}

void UMSFEOSVoiceService::SetMuted(bool bNewMuted)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->SetAudioInputDeviceMuted(bNewMuted);
        bIsMuted = bNewMuted;
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Mute set to %s"), bNewMuted ? TEXT("true") : TEXT("false"));
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for SetMuted"));
    }
}

void UMSFEOSVoiceService::SetDeafened(bool bNewDeafened)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->SetAudioOutputDeviceMuted(bNewDeafened);
        VoiceUser->SetAudioInputDeviceMuted(bNewDeafened);
        bIsDeafened = bNewDeafened;
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Deafened set to %s"), bNewDeafened ? TEXT("true") : TEXT("false"));
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for SetDeafened"));
    }
}

void UMSFEOSVoiceService::SetInputDevice(const FString& DeviceId)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->SetInputDeviceId(DeviceId);
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Input device set to %s"), *DeviceId);
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for SetInputDevice"));
    }
}

void UMSFEOSVoiceService::SetOutputDevice(const FString& DeviceId)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->SetOutputDeviceId(DeviceId);
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Output device set to %s"), *DeviceId);
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for SetOutputDevice"));
    }
}

void UMSFEOSVoiceService::GetAvailableInputDevices()
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        TArray<FVoiceChatDeviceInfo> Devices = VoiceUser->GetAvailableInputDeviceInfos();
        TArray<FMSFAudioDeviceInfo> MSFDevices;
        
        for (const FVoiceChatDeviceInfo& Device : Devices)
        {
            FMSFAudioDeviceInfo Info;
            Info.DeviceId = Device.Id;
            Info.DisplayName = Device.DisplayName;
            MSFDevices.Add(Info);
        }
        
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Retrieved %d available input devices"), MSFDevices.Num());
        OnInputDevicesRetrievedDelegate.Broadcast(MSFDevices);
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for GetAvailableInputDevices"));
    }
}

void UMSFEOSVoiceService::GetAvailableOutputDevices()
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        TArray<FVoiceChatDeviceInfo> Devices = VoiceUser->GetAvailableOutputDeviceInfos();
        TArray<FMSFAudioDeviceInfo> MSFDevices;
        
        for (const FVoiceChatDeviceInfo& Device : Devices)
        {
            FMSFAudioDeviceInfo Info;
            Info.DeviceId = Device.Id;
            Info.DisplayName = Device.DisplayName;
            MSFDevices.Add(Info);
        }
        
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Retrieved %d available output devices"), MSFDevices.Num());
        OnOutputDevicesRetrievedDelegate.Broadcast(MSFDevices);
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for GetAvailableOutputDevices"));
    }
}

void UMSFEOSVoiceService::ApplyAdvancedVoiceSettings(const FMSFAdvancedVoiceSettings& Settings)
{
    UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: ApplyAdvancedVoiceSettings is not natively supported by the generic EOS VoiceChat interface"));
}

void UMSFEOSVoiceService::SetInputVolume(float Volume)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->SetAudioInputVolume(Volume);
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Input volume set to %f"), Volume);
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for SetInputVolume"));
    }
}

void UMSFEOSVoiceService::SetOutputVolume(float Volume)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->SetAudioOutputVolume(Volume);
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Output volume set to %f"), Volume);
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for SetOutputVolume"));
    }
}

void UMSFEOSVoiceService::SetParticipantVolume(const FString& UserId, float Volume)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->SetPlayerVolume(UserId, Volume);
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Participant %s volume set to %f"), *UserId, Volume);
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for SetParticipantVolume"));
    }
}

float UMSFEOSVoiceService::GetParticipantVolume(const FString& UserId) const
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        return VoiceUser->GetPlayerVolume(UserId);
    }
    
    UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for GetParticipantVolume"));
    return 1.0f;
}

void UMSFEOSVoiceService::SetParticipantMuted(const FString& UserId, bool bMuted)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->SetPlayerMuted(UserId, bMuted);
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Participant %s muted set to %s"), *UserId, bMuted ? TEXT("true") : TEXT("false"));
    }
    else
    {
        UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for SetParticipantMuted"));
    }
}

bool UMSFEOSVoiceService::IsParticipantMuted(const FString& UserId) const
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        return VoiceUser->IsPlayerMuted(UserId);
    }
    
    UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for IsParticipantMuted"));
    return false;
}
