// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFGameInstanceSubsystem.h"

#include "MSFLog.h"
#include "MSFServiceRegistry.h"
#include "MSFSettings.h"
#include "Interfaces/MSFAuthenticationInterface.h"
#include "Interfaces/MSFPresenceInterface.h"
#include "Interfaces/MSFSessionInterface.h"
#include "Interfaces/MSFFriendsInterface.h"
#include "Interfaces/MSFChatInterface.h"
#include "Interfaces/MSFVoiceInterface.h"
#include "Services/Base/MSFServiceBase.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/NetDriver.h"
#include "Engine/PendingNetGame.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void UMSFGameInstanceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Initialized"));
	
	ServiceRegistry = NewObject<UMSFServiceRegistry>(this);
	
	InitializeServices();

	if (GEngine)
	{
		NetworkFailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &UMSFGameInstanceSubsystem::HandleNetworkFailure);
	}
}

void UMSFGameInstanceSubsystem::Deinitialize()
{
	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Deinitialized"));

	if (GEngine)
	{
		GEngine->OnNetworkFailure().Remove(NetworkFailureHandle);
	}
	NetworkFailureHandle.Reset();
	
	if (ServiceRegistry)
	{
		ServiceRegistry->Shutdown();
		ServiceRegistry = nullptr;
	}
	
	Super::Deinitialize();
}

void UMSFGameInstanceSubsystem::Login(EMSFServiceType ServiceType, FMSFLoginOptions Options)
{
	UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Authentication);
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
	UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Authentication);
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
	UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Authentication);
	if (!ServiceObject)
	{
		UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No authentication service registered for type %d"),
		       static_cast<int32>(ServiceType));
		return false;
	}

	IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(ServiceObject);
	return Service && Service->IsLoggedIn();
}

FMSFUserInfo UMSFGameInstanceSubsystem::GetCurrentUser(EMSFServiceType ServiceType) const
{
	const IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(
		GetServiceObject(ServiceType, EMSFServiceCategory::Authentication));
	return Service && Service->IsLoggedIn() ? Service->GetCurrentUser() : FMSFUserInfo();
}

UObject* UMSFGameInstanceSubsystem::GetServiceObject(EMSFServiceType Type, EMSFServiceCategory Category) const
{
	if (!ServiceRegistry)
	{
		return nullptr;
	}

	UObject* ServiceObject = ServiceRegistry->GetService(Type, Category);
	if (!ServiceObject)
	{
		return nullptr;
	}

	UClass* RequiredInterface = nullptr;
	switch (Category)
	{
	case EMSFServiceCategory::Authentication: RequiredInterface = UMSFAuthenticationInterface::StaticClass(); break;
	case EMSFServiceCategory::Session: RequiredInterface = UMSFSessionInterface::StaticClass(); break;
	case EMSFServiceCategory::Presence: RequiredInterface = UMSFPresenceInterface::StaticClass(); break;
	case EMSFServiceCategory::Friends: RequiredInterface = UMSFFriendsInterface::StaticClass(); break;
	case EMSFServiceCategory::Chat: RequiredInterface = UMSFChatInterface::StaticClass(); break;
	case EMSFServiceCategory::Voice: RequiredInterface = UMSFVoiceInterface::StaticClass(); break;
	default: break;
	}

	if (RequiredInterface && !ServiceObject->GetClass()->ImplementsInterface(RequiredInterface))
	{
		UE_LOG(LogMSF, Error, TEXT("MSFGameInstanceSubsystem: Service %s does not implement %s"),
		       *ServiceObject->GetClass()->GetName(), *RequiredInterface->GetName());
		return nullptr;
	}
	return ServiceObject;
}

void UMSFGameInstanceSubsystem::InitializeServices()
{
	if (!ServiceRegistry)
	{
		ServiceRegistry = NewObject<UMSFServiceRegistry>(this);
	}

	const UMSFSettings* Settings = GetDefault<UMSFSettings>();
	TArray<EMSFServiceType> EnabledTypes;

	if (Settings->bEnableEOS)
	{
		EnabledTypes.Add(EMSFServiceType::EOS);
	}
	if (Settings->bEnableDiscord)
	{
		EnabledTypes.Add(EMSFServiceType::Discord);
	}

	TArray<EMSFServiceCategory> Categories = {
		EMSFServiceCategory::Authentication,
		EMSFServiceCategory::Session,
		EMSFServiceCategory::Presence,
		EMSFServiceCategory::Friends,
		EMSFServiceCategory::Chat,
		EMSFServiceCategory::Voice
	};

	for (EMSFServiceType Type : EnabledTypes)
	{
		for (EMSFServiceCategory Category : Categories)
		{
			if (TSubclassOf<UObject> Class = UMSFServiceRegistry::GetServiceClass(Type, Category))
			{
				UObject* Obj = NewObject<UObject>(this, Class);

				ServiceRegistry->RegisterService(Type, Category, Obj);

				if (UMSFServiceBase* BaseService = Cast<UMSFServiceBase>(Obj))
				{
					BaseService->Initialize();
				}

				if (auto* SessionService = Cast<IMSFSessionInterface>(Obj)) 
				{
					SessionService->GetOnJoinSessionRequestedDelegate().AddUObject(
						this, &UMSFGameInstanceSubsystem::JoinSessionFromOverlay, Type);
					SessionService->GetOnSessionInviteReceivedDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleSessionInviteReceived);
					SessionService->GetOnSessionMemberChangedDelegate().AddUObject(
						this, &UMSFGameInstanceSubsystem::HandleSessionMemberChanged, Type);
					SessionService->GetOnLobbyMembersChangedDelegate().AddUObject(
						this, &UMSFGameInstanceSubsystem::HandleSessionMemberCountChanged, Type);

					SessionService->GetOnLeaveSessionCompleteDelegate().AddUObject(
						this, &UMSFGameInstanceSubsystem::HandleLeaveSessionComplete);
				}
				else if (auto* FriendsService = Cast<IMSFFriendsInterface>(Obj)) 
				{
					FriendsService->GetOnFriendsListUpdatedDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleFriendsListUpdated);
				}
				else if (auto* ChatService = Cast<IMSFChatInterface>(Obj)) 
				{
					ChatService->GetOnMessageReceivedDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleChatMessageReceived);
					ChatService->GetOnMessageUpdatedDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleChatMessageUpdated);
					ChatService->GetOnMessageDeletedDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleChatMessageDeleted);
					ChatService->GetOnHistoryReceivedDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleChatHistoryReceived);
				}
				else if (auto* VoiceService = Cast<IMSFVoiceInterface>(Obj))
				{
					VoiceService->GetOnVoiceCallStatusChangedDelegate().RemoveAll(this);
					VoiceService->GetOnVoiceCallStatusChangedDelegate().AddUObject(
						this, &UMSFGameInstanceSubsystem::HandleVoiceCallStatusChanged);

					VoiceService->GetOnVoiceParticipantChangedDelegate().RemoveAll(this);
					VoiceService->GetOnVoiceParticipantChangedDelegate().AddUObject(
						this, &UMSFGameInstanceSubsystem::HandleVoiceParticipantChanged);

					VoiceService->GetOnVoiceSpeakingStatusChangedDelegate().RemoveAll(this);
					VoiceService->GetOnVoiceSpeakingStatusChangedDelegate().AddUObject(
						this, &UMSFGameInstanceSubsystem::HandleVoiceSpeakingStatusChanged);

					VoiceService->GetOnVoiceStateChangedDelegate().RemoveAll(this);
					VoiceService->GetOnVoiceStateChangedDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleVoiceStateChanged);

					VoiceService->GetOnInputDevicesRetrievedDelegate().RemoveAll(this);
					VoiceService->GetOnInputDevicesRetrievedDelegate().AddUObject(
						this, &UMSFGameInstanceSubsystem::HandleInputDevicesRetrieved);

					VoiceService->GetOnOutputDevicesRetrievedDelegate().RemoveAll(this);
					VoiceService->GetOnOutputDevicesRetrievedDelegate().AddUObject(
						this, &UMSFGameInstanceSubsystem::HandleOutputDevicesRetrieved);
				}
			}
		}
	}
	
	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Initializing services"));
}

void UMSFGameInstanceSubsystem::HandleLoginComplete(const FMSFLoginResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::EOS)
	{
		FMSFPresenceOptions DefaultEOSPresence;
		DefaultEOSPresence.StatusText = TEXT("Online");
		UpdatePresence(EMSFServiceType::EOS, DefaultEOSPresence);
	}

	OnLoginComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleLogoutComplete(const FMSFLogoutResult& Result)
{
	OnLogoutComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::WithSessionService(EMSFServiceType ServiceType, FOnMSFSessionCompleteDynamic& OutDelegate,
	TFunction<void(IMSFSessionInterface*)> Action)
{
	UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Session);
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
	UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Session);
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
		LastJoinedSessionName = Options.SessionName;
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
	UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Session);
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
	UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Session);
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
	LastJoinedSessionName = NAME_GameSession;
	Service->AcceptInvite(Invite);
}

bool UMSFGameInstanceSubsystem::IsInSession(EMSFServiceType ServiceType) const
{
	FMSFSessionInfo Session;
	return GetCurrentSession(ServiceType, Session);
}

bool UMSFGameInstanceSubsystem::GetCurrentSession(EMSFServiceType ServiceType, FMSFSessionInfo& OutSession) const
{
	OutSession = FMSFSessionInfo();

	const IMSFSessionInterface* Service = Cast<IMSFSessionInterface>(
		GetServiceObject(ServiceType, EMSFServiceCategory::Session));
	return Service && Service->GetCurrentSession(OutSession);
}

TArray<FMSFSessionMember> UMSFGameInstanceSubsystem::GetSessionMembers(EMSFServiceType ServiceType) const
{
	const IMSFSessionInterface* Service = Cast<IMSFSessionInterface>(
		GetServiceObject(ServiceType, EMSFServiceCategory::Session));
	return Service ? Service->GetSessionMembers() : TArray<FMSFSessionMember>();
}

void UMSFGameInstanceSubsystem::UpdatePresence(EMSFServiceType ServiceType, FMSFPresenceOptions Options)
{
	UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Presence);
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
	UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Presence);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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

    Service->JoinVoice(Options);
}

void UMSFGameInstanceSubsystem::LeaveVoice(EMSFServiceType ServiceType, FName SessionName)
{
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
               static_cast<int32>(ServiceType));
        return;
    }

    Cast<IMSFVoiceInterface>(ServiceObject)->SetDeafened(bDeafened);
}

bool UMSFGameInstanceSubsystem::IsInVoice(EMSFServiceType ServiceType) const
{
    const IMSFVoiceInterface* Service = Cast<IMSFVoiceInterface>(GetServiceObject(ServiceType, EMSFServiceCategory::Voice));
    return Service && Service->IsInVoice();
}

bool UMSFGameInstanceSubsystem::IsVoiceMuted(EMSFServiceType ServiceType) const
{
    const IMSFVoiceInterface* Service = Cast<IMSFVoiceInterface>(GetServiceObject(ServiceType, EMSFServiceCategory::Voice));
    return Service && Service->IsMuted();
}

bool UMSFGameInstanceSubsystem::IsVoiceDeafened(EMSFServiceType ServiceType) const
{
    const IMSFVoiceInterface* Service = Cast<IMSFVoiceInterface>(GetServiceObject(ServiceType, EMSFServiceCategory::Voice));
    return Service && Service->IsDeafened();
}

void UMSFGameInstanceSubsystem::SetVoiceInputDevice(EMSFServiceType ServiceType, FString DeviceId)
{
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        UE_LOG(LogMSF, Warning, TEXT("MSFGameInstanceSubsystem: No voice service registered for type %d"),
        	static_cast<int32>(ServiceType));
        return false;
    }
    return Cast<IMSFVoiceInterface>(ServiceObject)->IsParticipantMuted(UserId);
}

FString UMSFGameInstanceSubsystem::GetVoiceParticipantDisplayName(EMSFServiceType ServiceType, const FString& UserId)
{
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Voice);
    if (!ServiceObject)
    {
        return UserId;
    }
    return Cast<IMSFVoiceInterface>(ServiceObject)->GetParticipantDisplayName(UserId);
}

TArray<FMSFFriendInfo> UMSFGameInstanceSubsystem::GetFriendsList(EMSFServiceType ServiceType, int32 LocalUserNum)
{
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Friends);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Friends);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Friends);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Friends);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Friends);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Friends);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Friends);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Friends);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Chat);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Chat);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Chat);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Chat);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Chat);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Chat);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Chat);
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
    UObject* ServiceObject = GetServiceObject(ServiceType, EMSFServiceCategory::Chat);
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
	if (Result.bWasSuccessful)
	{
		LastCreatedSessionService = Result.ServiceUsed;
	}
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
	LeaveGameServer(Result);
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
	LeaveGameServer(Result);
}

void UMSFGameInstanceSubsystem::HandleSendInviteComplete(const FMSFInviteResult& Result)
{
	OnSendInviteComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleSessionInviteReceived(const FMSFSessionInvite& Invite)
{
	OnSessionInviteReceived.Broadcast(Invite);
}

void UMSFGameInstanceSubsystem::HandleSessionMemberChanged(const FMSFUserId& UserId, bool bJoined, EMSFServiceType ServiceType)
{
	OnSessionMemberChanged.Broadcast(ServiceType, UserId, bJoined);

	const UWorld* World = GetWorld();
	if (!bJoined && ServiceType == GameSessionService && !GameHostUserId.InternalId.IsEmpty()
		&& UserId.InternalId == GameHostUserId.InternalId && World && World->GetNetMode() == NM_Standalone)
	{
		UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: The host left before the connection finished, leaving session '%s'"),
		       *LastJoinedSessionName.ToString());
		LeaveSession(ServiceType, LastJoinedSessionName);
	}
}

void UMSFGameInstanceSubsystem::HandleSessionMemberCountChanged(int32 CurrentSize, int32 MaxSize, EMSFServiceType ServiceType)
{
	OnSessionMemberCountChanged.Broadcast(ServiceType, CurrentSize, MaxSize);
}

void UMSFGameInstanceSubsystem::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver,
	ENetworkFailure::Type FailureType, const FString& ErrorString)
{
	const FWorldContext* Context = GetGameInstance()->GetWorldContext();
	if (GameSessionService == EMSFServiceType::None || !NetDriver || !Context)
	{
		return;
	}

	const UPendingNetGame* PendingGame = Context->PendingNetGame;
	const bool bIsPendingDriver = PendingGame && PendingGame->NetDriver == NetDriver;
	if (!bIsPendingDriver)
	{
		if (!World || World->GetGameInstance() != GetGameInstance() || NetDriver->NetDriverName != NAME_GameNetDriver
			|| NetDriver->GetNetMode() != NM_Client || PendingGame)
		{
			return;
		}
	}

	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Connection with the host lost (%s), leaving session '%s'"),
	       ENetworkFailure::ToString(FailureType), *LastJoinedSessionName.ToString());

	const EMSFServiceType ServiceType = GameSessionService;
	GameSessionService = EMSFServiceType::None;
	LeaveSession(ServiceType, LastJoinedSessionName);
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

void UMSFGameInstanceSubsystem::JoinSessionFromOverlay(const FMSFJoinSessionOptions& Options,
	EMSFServiceType ServiceType)
{
	JoinSession(ServiceType, Options);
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

	CachePreSessionMap();
	GameSessionService = Result.ServiceUsed;
	GameHostUserId = Result.HostUserId;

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

	if (bIsListenServer)
	{
		CachePreSessionMap();
		GameSessionService = LastCreatedSessionService;
		GameHostUserId = FMSFUserId();
	}

	World->ServerTravel(TravelURL, true, false);
}

void UMSFGameInstanceSubsystem::CachePreSessionMap()
{
	const UWorld* World = GetWorld();
	if (!World || World->GetNetMode() != NM_Standalone)
	{
		return;
	}

	PreSessionMapPath = UWorld::RemovePIEPrefix(World->GetPackage()->GetName());
}

void UMSFGameInstanceSubsystem::LeaveGameServer(const FMSFSessionResult& Result)
{
	if (!Result.bWasSuccessful || GameSessionService == EMSFServiceType::None
		|| Result.ServiceUsed != GameSessionService)
	{
		return;
	}

	GameSessionService = EMSFServiceType::None;

	UWorld* World = GetWorld();
	if (!World || !GEngine)
	{
		return;
	}

	const FWorldContext* Context = GetGameInstance()->GetWorldContext();
	if (Context && Context->PendingNetGame)
	{
		UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Cancelling the connection in progress"));
		GEngine->CancelPending(World);
	}

	const ENetMode NetMode = World->GetNetMode();
	if (NetMode != NM_Client && NetMode != NM_ListenServer)
	{
		return;
	}

	if (PreSessionMapPath.IsEmpty())
	{
		UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Leaving game server, returning to the default map"));
		GEngine->HandleDisconnect(World, World->GetNetDriver());
		return;
	}

	UE_LOG(LogMSF, Log, TEXT("MSFGameInstanceSubsystem: Leaving game server, travelling to '%s'"),
	       *PreSessionMapPath);

	GEngine->SetClientTravel(World, *PreSessionMapPath, TRAVEL_Absolute);
}
