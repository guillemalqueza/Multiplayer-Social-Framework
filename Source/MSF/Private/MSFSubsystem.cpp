#include "MSFSubsystem.h"

#include "MSF.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"

UMSFSubsystem::UMSFSubsystem()
{
}

void UMSFSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (const IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld()))
	{
		UE_LOG(LogMSF, Log, TEXT("Subsystem Initialized: %s"), *Subsystem->GetSubsystemName().ToString());
	}
}

void UMSFSubsystem::Deinitialize()
{
	if (const IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld()))
	{
		if (const IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface())
		{
			if (LoginDelegateHandle.IsValid())
			{
				Identity->ClearOnLoginCompleteDelegate_Handle(0, LoginDelegateHandle);
				LoginDelegateHandle.Reset();
			}

			if (LogoutDelegateHandle.IsValid())
			{
				Identity->ClearOnLogoutCompleteDelegate_Handle(0, LogoutDelegateHandle);
				LogoutDelegateHandle.Reset();
			}
		}
	}

	Super::Deinitialize();
}

void UMSFSubsystem::Login()
{
	const IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem) return;

	const IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface();
	if (!Identity.IsValid())
	{
		OnLoginComplete.Broadcast(false, TEXT("Identity invalid"));
		return;
	}

	if (Identity->GetLoginStatus(0) == ELoginStatus::LoggedIn)
	{
		UE_LOG(LogMSF, Log, TEXT("Already logged in"));
		OnLoginComplete.Broadcast(true, TEXT("AutoLogin"));
		return;
	}

	LoginDelegateHandle = Identity->AddOnLoginCompleteDelegate_Handle(
		0,
		FOnLoginCompleteDelegate::CreateUObject(this, &UMSFSubsystem::HandleLoginComplete)
	);

	FOnlineAccountCredentials Credentials;

	FString AuthTypeCmd;
	FParse::Value(FCommandLine::Get(), TEXT("AUTH_TYPE="), AuthTypeCmd);

#if WITH_EDITOR
	Credentials.Type = TEXT("Developer");
	Credentials.Id = TEXT("localhost:8081");
	Credentials.Token = TEXT("DevUser");
#else
	if (!AuthTypeCmd.IsEmpty())
	{
		UE_LOG(LogMSF, Log, TEXT("Login with AuthType=%s"), *AuthTypeCmd);
		Credentials.Type = AuthTypeCmd;
	}
	else
	{
		UE_LOG(LogMSF, Log, TEXT("Login with AccountPortal."));
		Credentials.Type = TEXT("AccountPortal");
	}
#endif

	if (!Identity->Login(0, Credentials))
	{
		Identity->ClearOnLoginCompleteDelegate_Handle(0, LoginDelegateHandle);
		LoginDelegateHandle.Reset();
		OnLoginComplete.Broadcast(false, TEXT("Login call failed"));
	}
}

void UMSFSubsystem::HandleLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error)
{
	if (const IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld()))
	{
		if (const IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface())
		{
			Identity->ClearOnLoginCompleteDelegate_Handle(LocalUserNum, LoginDelegateHandle);
			LoginDelegateHandle.Reset();
		}
	}

	if (bWasSuccessful)
	{
		UE_LOG(LogMSF, Log, TEXT("Login successful for UserId: %s"), *UserId.ToString());
	}
	else
	{
		UE_LOG(LogMSF, Error, TEXT("Login failed for UserId: %s"), *Error);
	}

	OnLoginComplete.Broadcast(bWasSuccessful, Error);
}

void UMSFSubsystem::Logout()
{
	const IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem) return;

	const IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface();
	if (!Identity.IsValid()) return;

	if (Identity->GetLoginStatus(0) != ELoginStatus::LoggedIn)
	{
		OnLogoutComplete.Broadcast(false);
		return;
	}

	LogoutDelegateHandle = Identity->AddOnLogoutCompleteDelegate_Handle(
		0,
		FOnLogoutCompleteDelegate::CreateUObject(this, &UMSFSubsystem::HandleLogoutComplete)
	);

	if (!Identity->Logout(0))
	{
		Identity->ClearOnLogoutCompleteDelegate_Handle(0, LogoutDelegateHandle);
		LogoutDelegateHandle.Reset();
		OnLogoutComplete.Broadcast(false);
	}
}

void UMSFSubsystem::HandleLogoutComplete(int32 LocalUserNum, bool bWasSuccessful)
{
	if (const IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld()))
	{
		if (const IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface())
		{
			Identity->ClearOnLogoutCompleteDelegate_Handle(LocalUserNum, LogoutDelegateHandle);
			LogoutDelegateHandle.Reset();
		}
	}

	if (bWasSuccessful)
	{
		UE_LOG(LogMSF, Log, TEXT("Logout successful for LocalUserNum: %d"), LocalUserNum);
	}
	else
	{
		UE_LOG(LogMSF, Warning, TEXT("Logout failed for LocalUserNum: %d"), LocalUserNum);
	}

	OnLogoutComplete.Broadcast(bWasSuccessful);
}
