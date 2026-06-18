// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFGameInstanceSubsystem.h"

#include "MSFDiscordAuthenticationService.h"
#include "MSFDiscordPresenceService.h"
#include "MSFDiscordSessionService.h"
#include "MSFDiscordVoiceService.h"
#include "MSFEOSAuthenticationService.h"
#include "MSFEOSPresenceService.h"
#include "MSFEOSSessionService.h"
#include "MSFLog.h"
#include "MSFServiceRegistry.h"
#include "MSFSettings.h"
#include "Interfaces/MSFAuthenticationInterface.h"
#include "Interfaces/MSFPresenceInterface.h"
#include "Interfaces/MSFSessionInterface.h"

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
		OnLogoutComplete.Broadcast(false);
		return;
	}

	IMSFAuthenticationInterface* Service = Cast<IMSFAuthenticationInterface>(ServiceObject);
	Service->GetOnLogoutCompleteDelegate().RemoveAll(this);
	Service->GetOnLogoutCompleteDelegate().AddUObject(this, &UMSFGameInstanceSubsystem::HandleLogoutComplete);
	Service->Logout();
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

		EOSSessionService->GetOnSessionInviteReceivedDelegate().AddUObject(
			this, &UMSFGameInstanceSubsystem::HandleSessionInviteReceived);

		UMSFEOSPresenceService* EOSPresenceService = NewObject<UMSFEOSPresenceService>(this);
		EOSPresenceService->Initialize();
		ServiceRegistry->RegisterService(EMSFServiceType::EOS, EMSFServiceCategory::Presence, EOSPresenceService);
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
	}

	OnLoginComplete.Broadcast(Result);
}

void UMSFGameInstanceSubsystem::HandleLogoutComplete(bool bWasSuccessful)
{
	OnLogoutComplete.Broadcast(bWasSuccessful);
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
