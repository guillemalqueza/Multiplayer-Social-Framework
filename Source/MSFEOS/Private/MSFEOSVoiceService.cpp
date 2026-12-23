// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#include "MSFEOSVoiceService.h"

#include "Engine/World.h"
#include "EOSVoiceChat.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "IOnlineSubsystemEOS.h"
#include "MSFLog.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "VoiceChat.h"

#if PLATFORM_ANDROID
#include "AndroidPermissionCallbackProxy.h"
#include "AndroidPermissionFunctionLibrary.h"
#endif

void UMSFEOSVoiceService::Initialize()
{
#if WITH_EOSVOICECHAT
    AudioStatusChangedHandle = FEOSVoiceChatDelegates::OnAudioStatusChanged.AddWeakLambda(this,
        [this](const FString& LocalPlayerName, const FString& ChannelName, const FString& PlayerName, const EOS_ERTCAudioStatus Status)
        {
            if (Status == EOS_ERTCAudioStatus::EOS_RTCAS_Enabled)
            {
                HandleParticipantAudioEnabled(LocalPlayerName, ChannelName, PlayerName);
            }
        });
#endif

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

#if WITH_EOSVOICECHAT
    FEOSVoiceChatDelegates::OnAudioStatusChanged.Remove(AudioStatusChangedHandle);
    AudioStatusChangedHandle.Reset();
#endif

    if (bVoiceEventsBound)
    {
        if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
        {
            VoiceUser->OnVoiceChatPlayerAdded().RemoveAll(this);
            VoiceUser->OnVoiceChatPlayerRemoved().RemoveAll(this);
            VoiceUser->OnVoiceChatPlayerTalkingUpdated().RemoveAll(this);
            VoiceUser->OnVoiceChatChannelExited().RemoveAll(this);
            VoiceUser->OnVoiceChatLoggedOut().RemoveAll(this);
        }
        bVoiceEventsBound = false;
    }

    ActiveChannelName.Reset();
    AnnouncedParticipants.Reset();
    bHasLeftVoice = false;

    Super::Shutdown();
    UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Shutdown"));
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

    IOnlineSubsystemEOS* EOSSub = static_cast<IOnlineSubsystemEOS*>(Subsystem);
    IVoiceChatUser* VoiceUser = EOSSub->GetVoiceChatUserInterface(*UserId);
    
    if (!VoiceUser)
    {
        UE_LOG(LogMSFEOS, Error, TEXT("MSFEOSVoiceService: GetVoiceChatUserInterface returned NULL for user %s"), *UserId->ToString());
        return nullptr;
    }

    return VoiceUser;
}

void UMSFEOSVoiceService::BindVoiceEvents(IVoiceChatUser& VoiceUser)
{
    if (bVoiceEventsBound)
    {
        return;
    }

    VoiceUser.OnVoiceChatPlayerAdded().AddUObject(this, &UMSFEOSVoiceService::HandlePlayerAdded);
    VoiceUser.OnVoiceChatPlayerRemoved().AddUObject(this, &UMSFEOSVoiceService::HandlePlayerRemoved);
    VoiceUser.OnVoiceChatPlayerTalkingUpdated().AddUObject(this, &UMSFEOSVoiceService::HandlePlayerTalkingUpdated);
    VoiceUser.OnVoiceChatChannelExited().AddUObject(this, &UMSFEOSVoiceService::HandleChannelExited);
    VoiceUser.OnVoiceChatLoggedOut().AddUObject(this, &UMSFEOSVoiceService::HandleVoiceLoggedOut);
    bVoiceEventsBound = true;
}

void UMSFEOSVoiceService::ApplyAudioState(IVoiceChatUser& VoiceUser) const
{
    VoiceUser.SetAudioInputDeviceMuted(bIsMuted || bIsDeafened);
    VoiceUser.SetAudioOutputDeviceMuted(bIsDeafened || bHasLeftVoice);

    if (bHasLeftVoice)
    {
        VoiceUser.TransmitToNoChannels();
    }
    else
    {
        VoiceUser.TransmitToAllChannels();
    }
}

void UMSFEOSVoiceService::AnnounceCurrentParticipants(const IVoiceChatUser& VoiceUser)
{
    const TArray<FString> PlayerNames = VoiceUser.GetPlayersInChannel(ActiveChannelName);
    AnnouncedParticipants.Reset();
    AnnouncedParticipants.Append(PlayerNames);

    for (const FString& PlayerName : PlayerNames)
    {
        OnVoiceParticipantChangedDelegate.Broadcast(PlayerName, true);
    }
}

void UMSFEOSVoiceService::RestoreParticipantAudio(IVoiceChatUser& VoiceUser, const FString& PlayerName) const
{
    if (PlayerName != VoiceUser.GetLoggedInPlayerName())
    {
        VoiceUser.SetPlayerVolume(PlayerName, VoiceUser.GetPlayerVolume(PlayerName));
    }
}

void UMSFEOSVoiceService::HandleParticipantAudioEnabled(const FString& LocalPlayerName, const FString& ChannelName, const FString& PlayerName)
{
    if (!bIsInVoice || ChannelName != ActiveChannelName)
    {
        return;
    }

    IVoiceChatUser* VoiceUser = GetVoiceChatUser();
    if (VoiceUser && VoiceUser->GetLoggedInPlayerName() == LocalPlayerName)
    {
        RestoreParticipantAudio(*VoiceUser, PlayerName);
    }
}

void UMSFEOSVoiceService::ResetVoiceState()
{
    if (!bIsInVoice)
    {
        return;
    }

    bIsInVoice = false;
    ActiveChannelName.Reset();

    const TSet<FString> RemovedParticipants = MoveTemp(AnnouncedParticipants);
    AnnouncedParticipants.Reset();
    for (const FString& PlayerName : RemovedParticipants)
    {
        OnVoiceParticipantChangedDelegate.Broadcast(PlayerName, false);
    }

    OnVoiceCallStatusChangedDelegate.Broadcast(EMSFVoiceCallStatus::Disconnected);
}

FString UMSFEOSVoiceService::ToVoicePlayerName(const FString& UserId)
{
    const FString PlatformId = FMSFUserId::ToPlatformId(UserId);
    FString EpicAccountId;
    FString ProductUserId;
    return PlatformId.Split(TEXT("|"), &EpicAccountId, &ProductUserId) ? ProductUserId : PlatformId;
}

void UMSFEOSVoiceService::HandlePlayerAdded(const FString& ChannelName, const FString& PlayerName)
{
    if (!bIsInVoice || ChannelName != ActiveChannelName)
    {
        return;
    }

    bool bAlreadyAnnounced = false;
    AnnouncedParticipants.Add(PlayerName, &bAlreadyAnnounced);
    if (!bAlreadyAnnounced)
    {
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Participant %s joined voice"), *PlayerName);
        OnVoiceParticipantChangedDelegate.Broadcast(PlayerName, true);
    }
}

void UMSFEOSVoiceService::HandlePlayerRemoved(const FString& ChannelName, const FString& PlayerName)
{
    if (!bIsInVoice || ChannelName != ActiveChannelName)
    {
        return;
    }

    if (AnnouncedParticipants.Remove(PlayerName) > 0)
    {
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Participant %s left voice"), *PlayerName);
        OnVoiceParticipantChangedDelegate.Broadcast(PlayerName, false);
    }
}

void UMSFEOSVoiceService::HandlePlayerTalkingUpdated(const FString& ChannelName, const FString& PlayerName, bool bIsTalking)
{
    if (bIsInVoice && ChannelName == ActiveChannelName)
    {
        OnVoiceSpeakingStatusChangedDelegate.Broadcast(PlayerName, bIsTalking);
    }
}

void UMSFEOSVoiceService::HandleChannelExited(const FString& ChannelName, const FVoiceChatResult& Reason)
{
    if (bIsInVoice && ChannelName == ActiveChannelName)
    {
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Voice channel closed"));
        ResetVoiceState();
    }
}

void UMSFEOSVoiceService::HandleVoiceLoggedOut(const FString& PlayerName)
{
    bVoiceEventsBound = false;
    bIsMuted = false;
    bIsDeafened = false;
    bHasLeftVoice = false;
    ResetVoiceState();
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
        UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Already in voice, announcing current participants again"));
        FMSFVoiceResult Result;
        Result.bWasSuccessful = true;
        Result.ServiceUsed = EMSFServiceType::EOS;
        OnJoinVoiceCompleteDelegate.Broadcast(Result);
        AnnounceCurrentParticipants(*VoiceUser);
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

        UAndroidPermissionCallbackProxy::GetInstance()->OnPermissionsGrantedDynamicDelegate.AddUniqueDynamic(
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

    const TArray<FString> Channels = VoiceUser->GetChannels();
    if (Channels.IsEmpty())
    {
        UE_LOG(LogMSFEOS, Warning,
               TEXT("MSFEOSVoiceService: No voice channel. Join a lobby created with bUseLobbiesVoiceChatIfAvailable first"));
        OnJoinVoiceCompleteDelegate.Broadcast(
            FMSFVoiceResult::MakeFail(EMSFServiceType::EOS, TEXT("The current lobby has no voice channel.")));
        return;
    }

    ActiveChannelName = Channels.Last();
    bIsInVoice = true;
    bHasLeftVoice = false;
    bIsMuted = Options.bMuted;
    bIsDeafened = Options.bDeafened;

    BindVoiceEvents(*VoiceUser);
    ApplyAudioState(*VoiceUser);

    UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Joined voice successfully"));

    FMSFVoiceResult Result;
    Result.bWasSuccessful = true;
    Result.ServiceUsed = EMSFServiceType::EOS;
    OnJoinVoiceCompleteDelegate.Broadcast(Result);
    OnVoiceCallStatusChangedDelegate.Broadcast(EMSFVoiceCallStatus::Connected);

    for (const FString& PlayerName : VoiceUser->GetPlayersInChannel(ActiveChannelName))
    {
        RestoreParticipantAudio(*VoiceUser, PlayerName);
    }
    AnnounceCurrentParticipants(*VoiceUser);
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
        bHasLeftVoice = true;
        BindVoiceEvents(*VoiceUser);
        ApplyAudioState(*VoiceUser);
    }

    ResetVoiceState();

    UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSVoiceService: Left voice successfully"));

    FMSFVoiceResult Result;
    Result.bWasSuccessful = true;
    Result.ServiceUsed = EMSFServiceType::EOS;
    OnLeaveVoiceCompleteDelegate.Broadcast(Result);
}

void UMSFEOSVoiceService::SetMuted(bool bNewMuted)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        bIsMuted = bNewMuted;
        BindVoiceEvents(*VoiceUser);
        ApplyAudioState(*VoiceUser);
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
        bIsDeafened = bNewDeafened;
        BindVoiceEvents(*VoiceUser);
        ApplyAudioState(*VoiceUser);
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
        VoiceUser->SetPlayerVolume(ToVoicePlayerName(UserId), Volume);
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
        return VoiceUser->GetPlayerVolume(ToVoicePlayerName(UserId));
    }
    
    UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for GetParticipantVolume"));
    return 1.0f;
}

void UMSFEOSVoiceService::SetParticipantMuted(const FString& UserId, bool bMuted)
{
    if (IVoiceChatUser* VoiceUser = GetVoiceChatUser())
    {
        VoiceUser->SetPlayerMuted(ToVoicePlayerName(UserId), bMuted);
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
        return VoiceUser->IsPlayerMuted(ToVoicePlayerName(UserId));
    }
    
    UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSVoiceService: VoiceChatUser not available for IsParticipantMuted"));
    return false;
}

FString UMSFEOSVoiceService::GetParticipantDisplayName(const FString& UserId) const
{
    const FString PlayerName = ToVoicePlayerName(UserId);
    if (PlayerName.IsEmpty())
    {
        return UserId;
    }

    const UWorld* World = GetWorld();
    if (const AGameStateBase* GameState = World ? World->GetGameState() : nullptr)
    {
        for (const APlayerState* PlayerState : GameState->PlayerArray)
        {
            if (PlayerState && PlayerState->GetUniqueId().IsValid()
                && ToVoicePlayerName(PlayerState->GetUniqueId().ToString()) == PlayerName
                && !PlayerState->GetPlayerName().IsEmpty())
            {
                return PlayerState->GetPlayerName();
            }
        }
    }

    if (const IOnlineSubsystem* Subsystem = Online::GetSubsystem(World, FName("EOS")))
    {
        const IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface();
        const FUniqueNetIdPtr LocalUserId = Identity.IsValid() ? Identity->GetUniquePlayerId(0) : nullptr;
        if (LocalUserId.IsValid() && ToVoicePlayerName(LocalUserId->ToString()) == PlayerName)
        {
            const FString Nickname = Identity->GetPlayerNickname(0);
            return Nickname.IsEmpty() ? PlayerName : Nickname;
        }

        const IOnlineFriendsPtr FriendsInterface = Subsystem->GetFriendsInterface();
        TArray<TSharedRef<FOnlineFriend>> Friends;
        if (FriendsInterface.IsValid()
            && FriendsInterface->GetFriendsList(0, EFriendsLists::ToString(EFriendsLists::Default), Friends))
        {
            for (const TSharedRef<FOnlineFriend>& Friend : Friends)
            {
                if (ToVoicePlayerName(Friend->GetUserId()->ToString()) == PlayerName
                    && !Friend->GetDisplayName().IsEmpty())
                {
                    return Friend->GetDisplayName();
                }
            }
        }
    }

    return PlayerName;
}
