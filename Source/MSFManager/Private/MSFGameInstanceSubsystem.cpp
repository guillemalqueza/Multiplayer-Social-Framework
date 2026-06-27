// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFGameInstanceSubsystem.h"

#include "MSFDiscordAuthenticationService.h"
#include "MSFDiscordFriendsService.h"
#include "MSFDiscordPresenceService.h"
#include "MSFDiscordSessionService.h"
#include "MSFDiscordVoiceService.h"
#include "MSFDiscordChatService.h"
#include "MSFEOSAuthenticationService.h"
#include "MSFEOSFriendsService.h"
#include "MSFEOSPresenceService.h"
#include "MSFEOSSessionService.h"
#include "MSFEOSVoiceService.h"
#include "MSFLog.h"
#include "MSFServiceRegistry.h"
#include "MSFSettings.h"
#include "Interfaces/MSFAuthenticationInterface.h"
#include "Interfaces/MSFPresenceInterface.h"
#include "Interfaces/MSFSessionInterface.h"
#include "Interfaces/MSFFriendsInterface.h"
#include "Interfaces/MSFChatInterface.h"
#include "Interfaces/MSFVoiceInterface.h"

void UMSFGameInstanceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Initialized"));
	
	ServiceRegistry = NewObject<UMSFServiceRegistry>(this);
	
	InitializeServices();
}

void UMSFGameInstanceSubsystem::Deinitialize()
{
	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Deinitialized"));
	
	if (ServiceRegistry)
	{
		ServiceRegistry->Shutdown();
		ServiceRegistry = nullptr;
	}
	
	Super::Deinitialize();
}

void UMSFGameInstanceSubsystem::Login(EMSFServiceType ServiceType, FMSFLoginOptions Options)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Authentication);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No authentication service registered for type %d"),
		       static_cast<int32>(ServiceType));
		OnLoginComplete.Broadcast(FMSFLoginResult::MakeFail(ServiceType,
			TEXT("Service not available or not enabled in project settings.")));
		return;
	}

	IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(ServiceObject);
	Service->GetOnLoginCompleteDelegate().RemoveAll(this);
	Service->GetOnLoginCompleteDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleLoginComplete);
	Service->Login(Options);
}

void UMSFGameInstanceSubsystem::Logout(EMSFServiceType ServiceType)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Authentication);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No authentication service registered for type %d"),
		       static_cast<int32>(ServiceType));

		FMSFLogoutResult FailResult;
		FailResult.bWasSuccessful = false;
		FailResult.ServiceUsed = ServiceType;
		OnLogoutComplete.Broadcast(FailResult);
		return;
	}

	IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(ServiceObject);
	Service->GetOnLogoutCompleteDelegate().RemoveAll(this);
	Service->GetOnLogoutCompleteDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleLogoutComplete);
	Service->Logout();
}

bool UMSFGameInstanceSubsystem::IsLoggedIn(EMSFServiceType ServiceType)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Authentication);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No authentication service registered for type %d"),
		       static_cast<int32>(ServiceType));
		return false;
	}

	IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(ServiceObject);
	return Service && Service->IsLoggedIn();
}

void UMSFGameInstanceSubsystem::InitializeServices()
{
	const UMSFSettings* Settings = UMSFSettings::Get();
	if (!Settings)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: Failed to get settings"));
		return;
	}
	
	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Initializing services"));
	
	if (Settings->bEnableEOS)
	{
		UMSFEOSAuthenticationService* EOSAuthService = NewObject<UMSFEOSAuthenticationService>(this);
		EOSAuthService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::EOS, EMSFServiceCategory::Authentication, EOSAuthService);

		UMSFEOSSessionService* EOSSessionService = NewObject<UMSFEOSSessionService>(this);
		EOSSessionService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::EOS, EMSFServiceCategory::Session, EOSSessionService);

		EOSSessionService->OnSessionUserInviteAcceptedInternal.AddUObject(
			this, &UMSFGameInstanceSubsystem::JoinSessionFromOverlay);
		EOSSessionService->GetOnSessionInviteReceivedDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleSessionInviteReceived);

		UMSFEOSPresenceService* EOSPresenceService = NewObject<UMSFEOSPresenceService>(this);
		EOSPresenceService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::EOS, EMSFServiceCategory::Presence, EOSPresenceService);
		
		UMSFEOSFriendsService* EOSFriendsService = NewObject<UMSFEOSFriendsService>(this);
		EOSFriendsService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::EOS, EMSFServiceCategory::Friends, EOSFriendsService);
		EOSFriendsService->GetOnFriendsListUpdatedDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleFriendsListUpdated);

		UMSFEOSVoiceService* EOSVoiceService = NewObject<UMSFEOSVoiceService>(this);
		EOSVoiceService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::EOS, EMSFServiceCategory::Voice, EOSVoiceService);
	}
	
	if (Settings->bEnableDiscord)
	{
		UMSFDiscordAuthenticationService* DiscordAuthService = NewObject<UMSFDiscordAuthenticationService>(this);
		DiscordAuthService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::Discord, EMSFServiceCategory::Authentication, DiscordAuthService);

		UMSFDiscordSessionService* DiscordSessionService = NewObject<UMSFDiscordSessionService>(this);
		DiscordSessionService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::Discord, EMSFServiceCategory::Session, DiscordSessionService);
		DiscordSessionService->GetOnJoinSessionCompleteDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleJoinSessionComplete);
		DiscordSessionService->GetOnSessionInviteReceivedDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleSessionInviteReceived);

		DiscordSessionService->GetOnLobbyMembersChangedDelegate().AddLambda(
		[this](int32 CurrentSize, int32 MaxSize)
		{
			UObject* PresenceObj = ServiceRegistry->GetService(
				EMSFServiceType::Discord, EMSFServiceCategory::Presence);
			if (IMSFPresenceInterface* Presence = Cast<IMSFPresenceInterface>(PresenceObj))
			{
				FMSFPresenceOptions Options = CachedDiscordPresenceOptions;
				Options.PartyCurrentSize = CurrentSize;
				Options.PartyMaxSize = MaxSize;
				Presence->UpdatePresence(Options);
			}
		});	
		
		UMSFDiscordPresenceService* DiscordPresenceService = NewObject<UMSFDiscordPresenceService>(this);
		DiscordPresenceService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::Discord, EMSFServiceCategory::Presence, DiscordPresenceService);
	
		UMSFDiscordVoiceService* DiscordVoiceService = NewObject<UMSFDiscordVoiceService>(this);
		DiscordVoiceService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::Discord, EMSFServiceCategory::Voice, DiscordVoiceService);
		
		UMSFDiscordFriendsService* DiscordFriendsService = NewObject<UMSFDiscordFriendsService>(this);
		DiscordFriendsService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::Discord, EMSFServiceCategory::Friends, DiscordFriendsService);
		DiscordFriendsService->GetOnFriendsListUpdatedDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleFriendsListUpdated);

		UMSFDiscordChatService* DiscordChatService = NewObject<UMSFDiscordChatService>(this);
		DiscordChatService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::Discord, EMSFServiceCategory::Chat, DiscordChatService);
		DiscordChatService->GetOnMessageReceivedDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleChatMessageReceived);
		DiscordChatService->GetOnMessageUpdatedDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleChatMessageUpdated);
		DiscordChatService->GetOnMessageDeletedDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleChatMessageDeleted);
		DiscordChatService->GetOnHistoryReceivedDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleChatHistoryReceived);
	}

	if (!ServiceRegistry->HasAnyService())
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No services available"));
	}
}

void UMSFGameInstanceSubsystem::HandleLoginComplete(const FMSFLoginResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::Discord)
	{
		UObject* SessionObj = ServiceRegistry->GetService(
			EMSFServiceType::Discord, EMSFServiceCategory::Session);
		if (UMSFDiscordSessionService* DiscordSession = Cast<UMSFDiscordSessionService>(SessionObj))
		{
			DiscordSession->BindDiscordCallbacks();
		}
		UObject* FriendsObj = ServiceRegistry->GetService(EMSFServiceType::Discord, EMSFServiceCategory::Friends);
		if (UMSFDiscordFriendsService* DiscordFriends = Cast<UMSFDiscordFriendsService>(FriendsObj))
		{
			DiscordFriends->BindDiscordCallbacks();
		}
	}
	else if (Result.ServiceUsed == EMSFServiceType::EOS)
	{
		FMSFPresenceOptions DefaultEOSPresence;
		DefaultEOSPresence.StatusText = TEXT("Online");
		UpdatePresence(EMSFServiceType::EOS, DefaultEOSPresence);
		
		UObject* FriendsObj = ServiceRegistry->GetService(EMSFServiceType::EOS, EMSFServiceCategory::Friends);
		if (UMSFEOSFriendsService* EOSFriends = Cast<UMSFEOSFriendsService>(FriendsObj))
		{
			EOSFriends->BindEOSCallbacks(Result.LocalUserNum);
		}
	}

	OnLoginComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleLogoutComplete(const FMSFLogoutResult& Result)
{
	if (Result.bWasSuccessful)
	{
		if (Result.ServiceUsed == EMSFServiceType::Discord)
		{
			UObject* SessionObj = ServiceRegistry->GetService(EMSFServiceType::Discord, EMSFServiceCategory::Session);
			if (UMSFDiscordSessionService* DiscordSession = Cast<UMSFDiscordSessionService>(SessionObj))
			{
				DiscordSession->UnbindDiscordCallbacks();
			}
			UObject* FriendsObj = ServiceRegistry->GetService(EMSFServiceType::Discord, EMSFServiceCategory::Friends);
			if (UMSFDiscordFriendsService* DiscordFriends = Cast<UMSFDiscordFriendsService>(FriendsObj))
			{
				DiscordFriends->UnbindDiscordCallbacks();
			}
		}
		else if (Result.ServiceUsed == EMSFServiceType::EOS)
		{
			UObject* FriendsObj = ServiceRegistry->GetService(EMSFServiceType::EOS, EMSFServiceCategory::Friends);
			if (UMSFEOSFriendsService* EOSFriends = Cast<UMSFEOSFriendsService>(FriendsObj))
			{
				EOSFriends->UnbindEOSCallbacks(Result.LocalUserNum);
			}
		}
	}
	
	OnLogoutComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::WithSessionService(EMSFServiceType ServiceType, FOnMSFSessionCompleteDynamic& OutDelegate,
	TFunction<void(IMSFSessionInterface*)> Action)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Session);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No session service registered for type %d"),
		       static_cast<int32>(ServiceType));
		OutDelegate.Broadcast(FMSFSessionResult::MakeFail(ServiceType,
			TEXT("Session service not available or not enabled in project settings.")));
		return;
	}

	Action(Cast<IMSFSessionInterface>(ServiceObject));
}

void UMSFGameInstanceSubsystem::CreateSession(EMSFServiceType ServiceType, FMSFCreateSessionOptions Options)
{
	WithSessionService(ServiceType, OnCreateSessionComplete, [&](IMSFSessionInterface* Service)
	{
		Service->GetOnCreateSessionCompleteDelegate().RemoveAll(this);
		Service->GetOnCreateSessionCompleteDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleCreateSessionComplete);
		Service->CreateSession(Options);
	});
}

void UMSFGameInstanceSubsystem::StartSession(EMSFServiceType ServiceType, FName SessionName)
{
	WithSessionService(ServiceType, OnStartSessionComplete, [&](IMSFSessionInterface* Service)
	{
		Service->GetOnStartSessionCompleteDelegate().RemoveAll(this);
		Service->GetOnStartSessionCompleteDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleStartSessionComplete);
		Service->StartSession(SessionName);
	});
}

void UMSFGameInstanceSubsystem::EndSession(EMSFServiceType ServiceType, FName SessionName)
{
	WithSessionService(ServiceType, OnEndSessionComplete, [&](IMSFSessionInterface* Service)
	{
		Service->GetOnEndSessionCompleteDelegate().RemoveAll(this);
		Service->GetOnEndSessionCompleteDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleEndSessionComplete);
		Service->EndSession(SessionName);
	});
}

void UMSFGameInstanceSubsystem::DestroySession(EMSFServiceType ServiceType, FName SessionName)
{
	WithSessionService(ServiceType, OnDestroySessionComplete, [&](IMSFSessionInterface* Service)
	{
		Service->GetOnDestroySessionCompleteDelegate().RemoveAll(this);
		Service->GetOnDestroySessionCompleteDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleDestroySessionComplete);
		Service->DestroySession(SessionName);
	});
}

void UMSFGameInstanceSubsystem::FindSessions(EMSFServiceType ServiceType, FMSFFindSessionsOptions Options)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Session);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No session service registered for type %d"),
		       static_cast<int32>(ServiceType));
		OnFindSessionsComplete.Broadcast(FMSFFindSessionsResult::MakeFail(ServiceType,
			TEXT("Session service not available or not enabled in project settings.")));
		return;
	}

	IMSFSessionInterface* Service = Cast<IMSFSessionInterface>(ServiceObject);
	Service->GetOnFindSessionsCompleteDelegate().RemoveAll(this);
	Service->GetOnFindSessionsCompleteDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleFindSessionsComplete);
	Service->FindSessions(Options);
}

void UMSFGameInstanceSubsystem::JoinSession(EMSFServiceType ServiceType, FMSFJoinSessionOptions Options)
{
	WithSessionService(ServiceType, OnJoinSessionComplete, [&](IMSFSessionInterface* Service)
	{
		Service->GetOnJoinSessionCompleteDelegate().RemoveAll(this);
		Service->GetOnJoinSessionCompleteDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleJoinSessionComplete);
		Service->JoinSession(Options);
	});
}

void UMSFGameInstanceSubsystem::LeaveSession(EMSFServiceType ServiceType, FName SessionName)
{
	WithSessionService(ServiceType, OnLeaveSessionComplete, [&](IMSFSessionInterface* Service)
	{
		Service->GetOnLeaveSessionCompleteDelegate().RemoveAll(this);
		Service->GetOnLeaveSessionCompleteDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleLeaveSessionComplete);
		Service->LeaveSession(SessionName);
	});
}

void UMSFGameInstanceSubsystem::SendInvite(EMSFServiceType ServiceType, FName SessionName, FString FriendUserId)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Session);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No session service registered for type %d"),
		       static_cast<int32>(ServiceType));
		OnSendInviteComplete.Broadcast(FMSFInviteResult::MakeFail(ServiceType,
			TEXT("Session service not available or not enabled in project settings.")));
		return;
	}

	IMSFSessionInterface* Service = Cast<IMSFSessionInterface>(ServiceObject);
	Service->GetOnSendInviteCompleteDelegate().RemoveAll(this);
	Service->GetOnSendInviteCompleteDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleSendInviteComplete);
	Service->SendInvite(SessionName, FriendUserId);
}

void UMSFGameInstanceSubsystem::AcceptInvite(EMSFServiceType ServiceType, const FMSFSessionInvite& Invite)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Session);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No session service registered for type %d"),
		       static_cast<int32>(ServiceType));
		OnJoinSessionComplete.Broadcast(FMSFSessionResult::MakeFail(ServiceType,
			TEXT("Session service not available or not enabled in project settings.")));
		return;
	}

	IMSFSessionInterface* Service = Cast<IMSFSessionInterface>(ServiceObject);
	Service->GetOnJoinSessionCompleteDelegate().RemoveAll(this);
	Service->GetOnJoinSessionCompleteDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleJoinSessionComplete);
	Service->AcceptInvite(Invite);
}

void UMSFGameInstanceSubsystem::UpdatePresence(EMSFServiceType ServiceType, FMSFPresenceOptions Options)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Presence);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No presence service registered for type %d"),
		       static_cast<int32>(ServiceType));
		OnUpdatePresenceComplete.Broadcast(FMSFPresenceResult::MakeFail(ServiceType,
			TEXT("Presence service not available or not enabled in project settings.")));
		return;
	}
	
	if (ServiceType == EMSFServiceType::Discord)
	{
		CachedDiscordPresenceOptions = Options;
	}

	IMSFPresenceInterface* Service = Cast<IMSFPresenceInterface>(ServiceObject);
	Service->GetOnUpdatePresenceCompleteDelegate().RemoveAll(this);
	Service->GetOnUpdatePresenceCompleteDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleUpdatePresenceComplete);
	Service->UpdatePresence(Options);
}

void UMSFGameInstanceSubsystem::ClearPresence(EMSFServiceType ServiceType)
{
	UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Presence);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No presence service registered for type %d"),
		       static_cast<int32>(ServiceType));
		OnClearPresenceComplete.Broadcast(FMSFPresenceResult::MakeFail(ServiceType,
			TEXT("Presence service not available or not enabled in project settings.")));
		return;
	}

	IMSFPresenceInterface* Service = Cast<IMSFPresenceInterface>(ServiceObject);
	Service->GetOnClearPresenceCompleteDelegate().RemoveAll(this);
	Service->GetOnClearPresenceCompleteDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleClearPresenceComplete);
	Service->ClearPresence();
}

void UMSFGameInstanceSubsystem::JoinVoice(EMSFServiceType ServiceType, FMSFVoiceOptions Options)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
               static_cast<int32>(ServiceType));
        OnJoinVoiceComplete.Broadcast(FMSFVoiceResult::MakeFail(ServiceType,
            TEXT("Voice service not available or not enabled in project settings.")));
        return;
    }

    IMSFVoiceInterface* Service = Cast<IMSFVoiceInterface>(ServiceObject);
    Service->GetOnJoinVoiceCompleteDelegate().RemoveAll(this);
    Service->GetOnJoinVoiceCompleteDelegate().AddUObject(
        this, &UMSFGameInstanceSubsystem::HandleJoinVoiceComplete);

	Service->GetOnVoiceCallStatusChangedDelegate().RemoveAll(this);
	Service->GetOnVoiceCallStatusChangedDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleVoiceCallStatusChanged);

	Service->GetOnVoiceParticipantChangedDelegate().RemoveAll(this);
	Service->GetOnVoiceParticipantChangedDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleVoiceParticipantChanged);

	Service->GetOnVoiceSpeakingStatusChangedDelegate().RemoveAll(this);
	Service->GetOnVoiceSpeakingStatusChangedDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleVoiceSpeakingStatusChanged);

	Service->GetOnVoiceStateChangedDelegate().RemoveAll(this);
	Service->GetOnVoiceStateChangedDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleVoiceStateChanged);

	Service->GetOnInputDevicesRetrievedDelegate().RemoveAll(this);
	Service->GetOnInputDevicesRetrievedDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleInputDevicesRetrieved);

	Service->GetOnOutputDevicesRetrievedDelegate().RemoveAll(this);
	Service->GetOnOutputDevicesRetrievedDelegate().AddUObject(
		this, &UMSFGameInstanceSubsystem::HandleOutputDevicesRetrieved);

    Service->JoinVoice(Options);
}

void UMSFGameInstanceSubsystem::LeaveVoice(EMSFServiceType ServiceType, FName SessionName)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
               static_cast<int32>(ServiceType));
        OnLeaveVoiceComplete.Broadcast(FMSFVoiceResult::MakeFail(ServiceType,
            TEXT("Voice service not available or not enabled in project settings.")));
        return;
    }

    IMSFVoiceInterface* Service = Cast<IMSFVoiceInterface>(ServiceObject);
    Service->GetOnLeaveVoiceCompleteDelegate().RemoveAll(this);
    Service->GetOnLeaveVoiceCompleteDelegate().AddUObject(
        this, &UMSFGameInstanceSubsystem::HandleLeaveVoiceComplete);
    Service->LeaveVoice(SessionName);
}

void UMSFGameInstanceSubsystem::SetVoiceMuted(EMSFServiceType ServiceType, bool bMuted)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
               static_cast<int32>(ServiceType));
        return;
    }

    Cast<IMSFVoiceInterface>(ServiceObject)->SetMuted(bMuted);
}

void UMSFGameInstanceSubsystem::SetVoiceDeafened(EMSFServiceType ServiceType, bool bDeafened)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
               static_cast<int32>(ServiceType));
        return;
    }

    Cast<IMSFVoiceInterface>(ServiceObject)->SetDeafened(bDeafened);
}

void UMSFGameInstanceSubsystem::SetVoiceInputDevice(EMSFServiceType ServiceType, FString DeviceId)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFVoiceInterface>(ServiceObject)->SetInputDevice(DeviceId);
}

void UMSFGameInstanceSubsystem::SetVoiceOutputDevice(EMSFServiceType ServiceType, FString DeviceId)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFVoiceInterface>(ServiceObject)->SetOutputDevice(DeviceId);
}

void UMSFGameInstanceSubsystem::GetAvailableInputDevices(EMSFServiceType ServiceType)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFVoiceInterface>(ServiceObject)->GetAvailableInputDevices();
}

void UMSFGameInstanceSubsystem::GetAvailableOutputDevices(EMSFServiceType ServiceType)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFVoiceInterface>(ServiceObject)->GetAvailableOutputDevices();
}

void UMSFGameInstanceSubsystem::ApplyAdvancedVoiceSettings(EMSFServiceType ServiceType, FMSFAdvancedVoiceSettings Settings)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFVoiceInterface>(ServiceObject)->ApplyAdvancedVoiceSettings(Settings);
}

void UMSFGameInstanceSubsystem::SetVoiceInputVolume(EMSFServiceType ServiceType, float Volume)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFVoiceInterface>(ServiceObject)->SetInputVolume(Volume);
}

void UMSFGameInstanceSubsystem::SetVoiceOutputVolume(EMSFServiceType ServiceType, float Volume)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFVoiceInterface>(ServiceObject)->SetOutputVolume(Volume);
}

void UMSFGameInstanceSubsystem::SetParticipantVolume(EMSFServiceType ServiceType, const FString& UserId, float Volume)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFVoiceInterface>(ServiceObject)->SetParticipantVolume(UserId, Volume);
}

void UMSFGameInstanceSubsystem::SetParticipantMuted(EMSFServiceType ServiceType, const FString& UserId, bool bMuted)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFVoiceInterface>(ServiceObject)->SetParticipantMuted(UserId, bMuted);
}

float UMSFGameInstanceSubsystem::GetParticipantVolume(EMSFServiceType ServiceType, const FString& UserId)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return 1.0f;
    }
    return Cast<IMSFVoiceInterface>(ServiceObject)->GetParticipantVolume(UserId);
}

bool UMSFGameInstanceSubsystem::IsParticipantMuted(EMSFServiceType ServiceType, const FString& UserId)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return false;
    }
    return Cast<IMSFVoiceInterface>(ServiceObject)->IsParticipantMuted(UserId);
}

TArray<FMSFFriendInfo> UMSFGameInstanceSubsystem::GetFriendsList(EMSFServiceType ServiceType, int32 LocalUserNum)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Friends);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No friends service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return TArray<FMSFFriendInfo>();
    }
    return Cast<IMSFFriendsInterface>(ServiceObject)->GetFriendsList(LocalUserNum);
}

void UMSFGameInstanceSubsystem::QueryFriendsList(EMSFServiceType ServiceType, int32 LocalUserNum, FOnQueryFriendsComplete OnComplete)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Friends);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No friends service registered for type %d"),
        	static_cast<int32>(ServiceType));
        OnComplete.ExecuteIfBound(LocalUserNum, false, TEXT("Friends service not available."));
        return;
    }
    Cast<IMSFFriendsInterface>(ServiceObject)->QueryFriendsList(LocalUserNum, OnComplete);
}

void UMSFGameInstanceSubsystem::SendFriendRequest(EMSFServiceType ServiceType, int32 LocalUserNum,
	const FMSFUserId& TargetUserId, bool bIsGameFriendOnly, FOnFriendActionComplete OnComplete)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Friends);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No friends service registered for type %d"),
        	static_cast<int32>(ServiceType));
        OnComplete.ExecuteIfBound(false, TEXT("Friends service not available."));
        return;
    }
    Cast<IMSFFriendsInterface>(ServiceObject)->SendFriendRequest(LocalUserNum, TargetUserId,
    	bIsGameFriendOnly, OnComplete);
}

void UMSFGameInstanceSubsystem::AcceptFriendRequest(EMSFServiceType ServiceType, int32 LocalUserNum,
	const FMSFUserId& TargetUserId, FOnFriendActionComplete OnComplete)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Friends);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No friends service registered for type %d"),
        	static_cast<int32>(ServiceType));
        OnComplete.ExecuteIfBound(false, TEXT("Friends service not available."));
        return;
    }
    Cast<IMSFFriendsInterface>(ServiceObject)->AcceptFriendRequest(LocalUserNum, TargetUserId, OnComplete);
}

void UMSFGameInstanceSubsystem::RejectFriendRequest(EMSFServiceType ServiceType, int32 LocalUserNum,
	const FMSFUserId& TargetUserId, FOnFriendActionComplete OnComplete)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Friends);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No friends service registered for type %d"),
        	static_cast<int32>(ServiceType));
        OnComplete.ExecuteIfBound(false, TEXT("Friends service not available."));
        return;
    }
    Cast<IMSFFriendsInterface>(ServiceObject)->RejectFriendRequest(LocalUserNum, TargetUserId, OnComplete);
}

void UMSFGameInstanceSubsystem::RemoveFriend(EMSFServiceType ServiceType, int32 LocalUserNum,
	const FMSFUserId& TargetUserId, FOnFriendActionComplete OnComplete)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Friends);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No friends service registered for type %d"),
        	static_cast<int32>(ServiceType));
        OnComplete.ExecuteIfBound(false, TEXT("Friends service not available."));
        return;
    }
    Cast<IMSFFriendsInterface>(ServiceObject)->RemoveFriend(LocalUserNum, TargetUserId, OnComplete);
}

void UMSFGameInstanceSubsystem::BlockUser(EMSFServiceType ServiceType, int32 LocalUserNum,
	const FMSFUserId& TargetUserId, FOnFriendActionComplete OnComplete)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Friends);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No friends service registered for type %d"),
        	static_cast<int32>(ServiceType));
        OnComplete.ExecuteIfBound(false, TEXT("Friends service not available."));
        return;
    }
    Cast<IMSFFriendsInterface>(ServiceObject)->BlockUser(LocalUserNum, TargetUserId, OnComplete);
}

void UMSFGameInstanceSubsystem::UnblockUser(EMSFServiceType ServiceType, int32 LocalUserNum,
	const FMSFUserId& TargetUserId, FOnFriendActionComplete OnComplete)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Friends);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No friends service registered for type %d"),
        	static_cast<int32>(ServiceType));
        OnComplete.ExecuteIfBound(false, TEXT("Friends service not available."));
        return;
    }
    Cast<IMSFFriendsInterface>(ServiceObject)->UnblockUser(LocalUserNum, TargetUserId, OnComplete);
}

void UMSFGameInstanceSubsystem::SendDirectMessage(EMSFServiceType ServiceType, const FString& RecipientId, const FString& Message)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Chat);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No chat service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFChatInterface>(ServiceObject)->SendDirectMessage(RecipientId, Message);
}

void UMSFGameInstanceSubsystem::SendLobbyMessage(EMSFServiceType ServiceType, const FString& LobbyId, const FString& Message)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Chat);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No chat service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFChatInterface>(ServiceObject)->SendLobbyMessage(LobbyId, Message);
}

void UMSFGameInstanceSubsystem::RequestLobbyHistory(EMSFServiceType ServiceType, const FString& LobbyId, int32 Limit)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Chat);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No chat service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFChatInterface>(ServiceObject)->RequestLobbyHistory(LobbyId, Limit);
}

void UMSFGameInstanceSubsystem::RequestDirectMessageHistory(EMSFServiceType ServiceType, const FString& RecipientId, int32 Limit)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Chat);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No chat service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFChatInterface>(ServiceObject)->RequestDirectMessageHistory(RecipientId, Limit);
}

void UMSFGameInstanceSubsystem::EditMessage(EMSFServiceType ServiceType, const FString& RecipientId,
	const FString& MessageId, const FString& NewContent)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Chat);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No chat service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFChatInterface>(ServiceObject)->EditMessage(RecipientId, MessageId, NewContent);
}

void UMSFGameInstanceSubsystem::DeleteMessage(EMSFServiceType ServiceType, const FString& RecipientId,
	const FString& MessageId)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Chat);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No chat service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFChatInterface>(ServiceObject)->DeleteMessage(RecipientId, MessageId);
}

void UMSFGameInstanceSubsystem::OpenMessageInApp(EMSFServiceType ServiceType, const FString& MessageId)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Chat);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No chat service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFChatInterface>(ServiceObject)->OpenMessageInApp(MessageId);
}

void UMSFGameInstanceSubsystem::SetChatVisible(EMSFServiceType ServiceType, bool bIsVisible)
{
    UObject* ServiceObject = ServiceRegistry->GetService(ServiceType, EMSFServiceCategory::Chat);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No chat service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return;
    }
    Cast<IMSFChatInterface>(ServiceObject)->SetChatVisible(bIsVisible);
}

void UMSFGameInstanceSubsystem::HandleCreateSessionComplete(const FMSFSessionResult& Result)
{
	OnCreateSessionComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleStartSessionComplete(const FMSFSessionResult& Result)
{
	OnStartSessionComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleEndSessionComplete(const FMSFSessionResult& Result)
{
	OnEndSessionComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleDestroySessionComplete(const FMSFSessionResult& Result)
{
	OnDestroySessionComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleFindSessionsComplete(const FMSFFindSessionsResult& Result)
{
	OnFindSessionsComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleJoinSessionComplete(const FMSFSessionResult& Result)
{
	OnJoinSessionComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleLeaveSessionComplete(const FMSFSessionResult& Result)
{
	OnLeaveSessionComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleSendInviteComplete(const FMSFInviteResult& Result)
{
	OnSendInviteComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleSessionInviteReceived(const FMSFSessionInvite& Invite)
{
	OnSessionInviteReceived.Broadcast(Invite);
}

void UMSFGameInstanceSubsystem::HandleUpdatePresenceComplete(const FMSFPresenceResult& Result)
{
	OnUpdatePresenceComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleClearPresenceComplete(const FMSFPresenceResult& Result)
{
	OnClearPresenceComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleJoinVoiceComplete(const FMSFVoiceResult& Result)
{
	OnJoinVoiceComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleLeaveVoiceComplete(const FMSFVoiceResult& Result)
{
	OnLeaveVoiceComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleVoiceCallStatusChanged(EMSFVoiceCallStatus Status)
{
	OnVoiceCallStatusChanged.Broadcast(Status);
}

void UMSFGameInstanceSubsystem::HandleVoiceParticipantChanged(const FString& UserId, bool bJoined)
{
	OnVoiceParticipantChanged.Broadcast(UserId, bJoined);
}

void UMSFGameInstanceSubsystem::HandleVoiceSpeakingStatusChanged(const FString& UserId, bool bIsSpeaking)
{
	OnVoiceSpeakingStatusChanged.Broadcast(UserId, bIsSpeaking);
}

void UMSFGameInstanceSubsystem::HandleVoiceStateChanged(const FString& UserId)
{
	OnVoiceStateChanged.Broadcast(UserId);
}

void UMSFGameInstanceSubsystem::HandleInputDevicesRetrieved(const TArray<FMSFAudioDeviceInfo>& Devices)
{
	OnInputDevicesRetrieved.Broadcast(Devices);
}

void UMSFGameInstanceSubsystem::HandleOutputDevicesRetrieved(const TArray<FMSFAudioDeviceInfo>& Devices)
{
	OnOutputDevicesRetrieved.Broadcast(Devices);
}

void UMSFGameInstanceSubsystem::JoinSessionFromOverlay(const FMSFJoinSessionOptions& Options)
{
	JoinSession(EMSFServiceType::EOS, Options); 
}

void UMSFGameInstanceSubsystem::HandleFriendsListUpdated(EMSFServiceType ServiceType)
{
	OnFriendsListUpdated.Broadcast(ServiceType);
}

void UMSFGameInstanceSubsystem::HandleChatMessageReceived(const FMSFChatMessage& Message)
{
	OnChatMessageReceived.Broadcast(Message);
}

void UMSFGameInstanceSubsystem::HandleChatMessageUpdated(const FMSFChatMessage& Message)
{
	OnChatMessageUpdated.Broadcast(Message);
}

void UMSFGameInstanceSubsystem::HandleChatMessageDeleted(const FString& MessageId)
{
	OnChatMessageDeleted.Broadcast(MessageId);
}

void UMSFGameInstanceSubsystem::HandleChatHistoryReceived(const FString& ChannelOrLobbyId,
	const TArray<FMSFChatMessage>& Messages)
{
	OnChatHistoryReceived.Broadcast(ChannelOrLobbyId, Messages);
}

void UMSFGameInstanceSubsystem::TravelToSession(const FMSFSessionResult& Result)
{
	if (!Result.bWasSuccessful || Result.ConnectString.IsEmpty())
	{
		UE_LOG(LogMSF, Error,
			TEXT("MSFGameInstanceSubsystem: TravelToSession failed. Invalid result or empty ConnectString"));
		return;
	}

	UWorld* World = GetWorld();
	if (!World) return;

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC) return;

	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: TravelToSession '%s'"), *Result.ConnectString);

	PC->ClientTravel(Result.ConnectString, ETravelType::TRAVEL_Absolute);
}

void UMSFGameInstanceSubsystem::HostTravelToMap(const FString& MapPath, bool bIsListenServer)
{
	UWorld* World = GetWorld();
	if (!World) return;

	if (MapPath.IsEmpty())
	{
		UE_LOG(LogMSF, Error, TEXT("MSFGameInstanceSubsystem: Empty MapPath."));
		return;
	}

	FString TravelURL = MapPath;
    
	if (bIsListenServer)
	{
		TravelURL += TEXT("?listen");
	}

	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Host ServerTravel to '%s'"), *TravelURL);

	World->ServerTravel(TravelURL, true, false);
}
