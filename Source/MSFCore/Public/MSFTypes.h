// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MSFTypes.generated.h"

UENUM(BlueprintType)
enum class EMSFServiceType : uint8
{
    None = 0,
    EOS,
    Discord
};

UENUM(BlueprintType)
enum class EMSFServiceCategory : uint8
{
	Authentication,
	Session,
	Presence,
	Voice,
	Friends,
	Chat
};

USTRUCT()
struct MSFCORE_API FMSFServiceKey
{
	GENERATED_BODY()
 
	UPROPERTY()
	EMSFServiceType Type = EMSFServiceType::None;
 
	UPROPERTY()
	EMSFServiceCategory Category = EMSFServiceCategory::Authentication;
 
	FMSFServiceKey() = default;
 
	FMSFServiceKey(EMSFServiceType InType, EMSFServiceCategory InCategory)
		: Type(InType), Category(InCategory)
	{}
 
	bool operator==(const FMSFServiceKey& Other) const
	{
		return Type == Other.Type && Category == Other.Category;
	}
};

FORCEINLINE uint32 GetTypeHash(const FMSFServiceKey& Key)
{
	return HashCombine(GetTypeHash(Key.Category), GetTypeHash(Key.Type));
}

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFUserId
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "MSF|User")
    FString InternalId;
    
    FMSFUserId() = default;
    
    FMSFUserId(EMSFServiceType Service, const FString& Id)
       : InternalId(FString::Printf(TEXT("%d:%s"), static_cast<int32>(Service), *Id))
    {
    }
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFUserInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "MSF|User")
    FMSFUserId UserId;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|User")
    FString DisplayName;
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFLoginOptions
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "MSF|Authentication")
    FString ExternalAuthToken;

    UPROPERTY(BlueprintReadWrite, Category = "MSF|Authentication")
    FString ExternalAuthType;
    
    UPROPERTY(BlueprintReadWrite, Category = "MSF|Authentication")
    FString ExternalAuthId;
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFLoginResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    bool bWasSuccessful = false;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    EMSFServiceType ServiceUsed = EMSFServiceType::None;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    FMSFUserInfo UserInfo;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    FString AuthToken;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    FString ErrorMessage;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    int32 LocalUserNum = 0;

	static FMSFLoginResult MakeFail(EMSFServiceType Service, const FString& Msg, int32 InLocalUserNum = 0)
	{
		FMSFLoginResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		Result.LocalUserNum = InLocalUserNum;
		return Result;
	}
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFLogoutResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
	bool bWasSuccessful = false;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
	int32 LocalUserNum = 0;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	static FMSFLogoutResult MakeSuccess(EMSFServiceType Service, int32 InLocalUserNum = 0)
	{
		FMSFLogoutResult Res;
		Res.bWasSuccessful = true;
		Res.ServiceUsed = Service;
		Res.LocalUserNum = InLocalUserNum;
		return Res;
	}
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFCreateSessionOptions
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	FName SessionName = NAME_GameSession;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	int32 MaxPublicConnections = 4;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bShouldAdvertise = true;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bUsesPresence = true;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bAllowJoinInProgress = true;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bAllowJoinViaPresence = true;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bAllowInvites = true;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bIsDedicated = false;
	
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bUseLobbiesVoiceChatIfAvailable = true;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	TMap<FString, FString> CustomSettings = {
		{ TEXT("SESSIONTEMPLATENAME"), TEXT("GameSession") }
	};
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFFindSessionsOptions
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	int32 MaxResults = 20;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	FString SessionTemplateName = TEXT("GameSession");
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFSessionSearchResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 ResultHandle = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString OwningUserName;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 OpenPublicConnections = 0;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 MaxPublicConnections = 0;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 PingInMs = -1;
	
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	TMap<FString, FString> CustomSettings;
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFFindSessionsResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	bool bWasSuccessful = false;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	TArray<FMSFSessionSearchResult> Sessions;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString ErrorMessage;

	static FMSFFindSessionsResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFFindSessionsResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFJoinSessionOptions
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	FName SessionName = NAME_GameSession;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	int32 SearchResultHandle = INDEX_NONE;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	FString JoinSecret;
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFSessionResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	bool bWasSuccessful = false;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString ConnectString;
	
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString SessionSecret;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString ErrorMessage;
		
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	TMap<FString, FString> CustomSettings;

	static FMSFSessionResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFSessionResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFInviteResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    bool bWasSuccessful = false;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    EMSFServiceType ServiceUsed = EMSFServiceType::None;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    FString ErrorMessage;

    static FMSFInviteResult MakeFail(EMSFServiceType Service, const FString& Msg)
    {
        FMSFInviteResult Result;
        Result.bWasSuccessful = false;
        Result.ServiceUsed = Service;
        Result.ErrorMessage = Msg;
        return Result;
    }
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFSessionInvite
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    FString SenderUserId;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    FString SenderDisplayName;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    int32 InviteHandle = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    EMSFServiceType ServiceUsed = EMSFServiceType::None;
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFPresenceOptions
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	FString StatusText;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	FString Details;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	FString JoinSecret;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	int32 PartyCurrentSize = 1;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	int32 PartyMaxSize = 4;
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFPresenceResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Presence")
	bool bWasSuccessful = false;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Presence")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Presence")
	FString ErrorMessage;

	static FMSFPresenceResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFPresenceResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFVoiceOptions
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	FName SessionName = NAME_GameSession;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bMuted = false;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bDeafened = false;
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFVoiceResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	bool bWasSuccessful = false;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	FString ErrorMessage;

	static FMSFVoiceResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFVoiceResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFAudioDeviceInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	FString DeviceId;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	FString DisplayName;
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFAdvancedVoiceSettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bEnableNoiseSuppression = true;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bEnableEchoCancellation = true;

	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bEnableAutomaticGainControl = true;
	
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bEnableHighQualityNoiseCancellation = false;
};

UENUM(BlueprintType)
enum class EMSFVoiceCallStatus : uint8
{
	Disconnected,
	Joining,
	Connecting,
	Connected,
	Reconnecting,
	Error
};

USTRUCT(BlueprintType)
struct FMSFEOSFriendInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString UniqueNetIdStr;
};

UENUM(BlueprintType)
enum class EMSFFriendStatus : uint8
{
	Offline,
	Online,
	Idle,
	DoNotDisturb,
	PlayingThisGame,
	PlayingOtherGame
};

UENUM(BlueprintType)
enum class EMSFFriendRelationship : uint8
{
	None,
	Friend,
	PendingIncoming,
	PendingOutgoing,
	Blocked
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFFriendInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FMSFUserId UserId;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString Username;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString AvatarUrl;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	EMSFFriendStatus Status = EMSFFriendStatus::Offline;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	EMSFFriendRelationship Relationship = EMSFFriendRelationship::None;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	bool bIsProvisional = false;
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFFriendActionResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	bool bWasSuccessful = false;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString ErrorMessage;

	static FMSFFriendActionResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFFriendActionResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

USTRUCT(BlueprintType)
struct MSFCORE_API FMSFChatMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	FString MessageId;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	FString SenderId;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	FString ChannelId;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	FString Content;

	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	bool bIsLobbyMessage = false;
};
