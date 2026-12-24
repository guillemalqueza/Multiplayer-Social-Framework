// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFTypes.h
 * @brief Core data types, enumerations, and structures used across the MSF plugin.
 */

#pragma once

#include "CoreMinimal.h"
#include "MSFTypes.generated.h"

/**
 * @brief Defines the available backend service providers.
 */
UENUM(BlueprintType)
enum class EMSFServiceType : uint8
{
	/// No service specified or invalid service.
    None = 0,
	/// Epic Online Services provider.
    EOS,
	/// Discord Social SDK provider.
    Discord
};

/**
 * @brief Defines the different categories of services available in the framework.
 */
UENUM(BlueprintType)
enum class EMSFServiceCategory : uint8
{
	/// Authentication and user identity services.
	Authentication,
	/// Matchmaking, lobbies, and game sessions.
	Session,
	/// Rich presence and activity status.
	Presence,
	/// Voice chat communications.
	Voice,
	/// Social relationships and friends management.
	Friends,
	/// Text chat and direct messaging.
	Chat
};

/**
 * @struct FMSFServiceKey
 * @brief A unique identifier key for a specific service type and category combination.
 */
USTRUCT()
struct MSFCORE_API FMSFServiceKey
{
	GENERATED_BODY()
 
	/// The backend service provider.
	UPROPERTY()
	EMSFServiceType Type = EMSFServiceType::None;
 
	/// The category of the service.
	UPROPERTY()
	EMSFServiceCategory Category = EMSFServiceCategory::Authentication;
 
	/** @brief Default constructor. */
	FMSFServiceKey() = default;
 
	/**
	 * @brief Constructs a service key with a specific type and category.
	 * @param InType The backend service provider.
	 * @param InCategory The category of the service.
	 */
	FMSFServiceKey(EMSFServiceType InType, EMSFServiceCategory InCategory)
		: Type(InType), Category(InCategory)
	{}
 
	/** @brief Equality operator for map hashing and comparisons. */
	bool operator==(const FMSFServiceKey& Other) const
	{
		return Type == Other.Type && Category == Other.Category;
	}
};

/**
 * @brief Generates a hash for the service key to be used in maps.
 * @param Key The service key to hash.
 * @return The generated hash value.
 */
FORCEINLINE uint32 GetTypeHash(const FMSFServiceKey& Key)
{
	return HashCombine(GetTypeHash(Key.Category), GetTypeHash(Key.Type));
}

/**
 * @struct FMSFUserId
 * @brief A standardized wrapper for representing a user's unique identifier across different platforms.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFUserId
{
    GENERATED_BODY()

	/// The internal string representation of the user ID (usually formatted as "ServiceType:Id").
    UPROPERTY(BlueprintReadOnly, Category = "MSF|User")
    FString InternalId;
    
	/** @brief Default constructor. */
    FMSFUserId() = default;
    
	/**
	 * @brief Constructs a standardized user ID from a service type and a platform-specific ID.
	 * @param Service The service provider this ID belongs to.
	 * @param Id The raw platform-specific identifier.
	 */
    FMSFUserId(EMSFServiceType Service, const FString& Id)
       : InternalId(FString::Printf(TEXT("%d:%s"), static_cast<int32>(Service), *Id))
    {
    }

	/**
	 * @brief Returns the raw platform-specific identifier, without the "ServiceType:" prefix.
	 * @return The identifier as expected by the backend SDK.
	 */
	FString GetPlatformId() const
	{
		return ToPlatformId(InternalId);
	}

	/**
	 * @brief Strips the "ServiceType:" prefix from an identifier string, if present.
	 *
	 * Accepts both standardized ids ("2:123456") and raw platform ids ("123456"), so callers can
	 * pass either form to any service API.
	 * @param InId The identifier string, with or without prefix.
	 * @return The raw platform-specific identifier.
	 */
	static FString ToPlatformId(const FString& InId)
	{
		int32 ColonIndex = INDEX_NONE;
		if (InId.FindChar(TEXT(':'), ColonIndex) && ColonIndex > 0)
		{
			bool bPrefixIsDigits = true;
			for (int32 Index = 0; Index < ColonIndex; ++Index)
			{
				if (!FChar::IsDigit(InId[Index]))
				{
					bPrefixIsDigits = false;
					break;
				}
			}

			if (bPrefixIsDigits)
			{
				return InId.Mid(ColonIndex + 1);
			}
		}
		return InId;
	}
};

/**
 * @struct FMSFUserInfo
 * @brief Contains basic display and identification information about a user.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFUserInfo
{
    GENERATED_BODY()

	/// The standardized unique identifier for the user.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|User")
    FMSFUserId UserId;

	/// The display name or nickname of the user.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|User")
    FString DisplayName;
};

/**
 * @struct FMSFLoginOptions
 * @brief Configuration options required to perform a login request.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFLoginOptions
{
    GENERATED_BODY()

	/// Token provided by an external authentication provider.
    UPROPERTY(BlueprintReadWrite, Category = "MSF|Authentication")
    FString ExternalAuthToken;

	/// Identifier string for the type of external authentication being used.
    UPROPERTY(BlueprintReadWrite, Category = "MSF|Authentication")
    FString ExternalAuthType;
    
	/// Additional ID parameter required by some external authentication providers.
    UPROPERTY(BlueprintReadWrite, Category = "MSF|Authentication")
    FString ExternalAuthId;
};

/**
 * @struct FMSFLoginResult
 * @brief The result of an authentication login attempt.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFLoginResult
{
    GENERATED_BODY()

	/// True if the login was successful, false otherwise.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    bool bWasSuccessful = false;

	/// The backend service that processed the login.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    EMSFServiceType ServiceUsed = EMSFServiceType::None;

	/// Information about the authenticated user. Valid only if successful.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    FMSFUserInfo UserInfo;

	/// Authentication token generated upon successful login.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    FString AuthToken;

	/// Human-readable error message if the login failed.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    FString ErrorMessage;

	/// The local controller index that attempted the login.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
    int32 LocalUserNum = 0;

	/**
	 * @brief Helper function to quickly construct a failed login result.
	 * @param Service The service that failed the login.
	 * @param Msg The error message.
	 * @param InLocalUserNum The local user index.
	 * @return A populated FMSFLoginResult indicating failure.
	 */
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

/**
 * @struct FMSFLogoutResult
 * @brief The result of an authentication logout attempt.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFLogoutResult
{
	GENERATED_BODY()

	/// True if the logout was successful.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
	bool bWasSuccessful = false;

	/// The local controller index that was logged out.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
	int32 LocalUserNum = 0;

	/// The backend service that processed the logout.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Authentication")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	/**
	 * @brief Helper function to quickly construct a successful logout result.
	 * @param Service The service used.
	 * @param InLocalUserNum The local user index.
	 * @return A populated FMSFLogoutResult indicating success.
	 */
	static FMSFLogoutResult MakeSuccess(EMSFServiceType Service, int32 InLocalUserNum = 0)
	{
		FMSFLogoutResult Res;
		Res.bWasSuccessful = true;
		Res.ServiceUsed = Service;
		Res.LocalUserNum = InLocalUserNum;
		return Res;
	}
};

/**
 * @struct FMSFCreateSessionOptions
 * @brief Configuration parameters for creating a new multiplayer session or lobby.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFCreateSessionOptions
{
	GENERATED_BODY()

	/// The local name assigned to this session.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	FName SessionName = NAME_GameSession;

	/// Maximum number of players allowed in the session.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	int32 MaxPublicConnections = 4;

	/// Whether the session should be advertised to matchmaking services.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bShouldAdvertise = true;

	/// Whether the session uses rich presence.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bUsesPresence = true;

	/// Whether players can join the session while the match is already in progress.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bAllowJoinInProgress = true;

	/// Whether friends can join directly via the user's presence card.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bAllowJoinViaPresence = true;

	/// Whether users in the session can invite others.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bAllowInvites = true;

	/// True if this session is hosted by a dedicated server.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bIsDedicated = false;
	
	/// Automatically enable voice chat features for this lobby if supported by the backend.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	bool bUseLobbiesVoiceChatIfAvailable = true;

	/// Custom key-value pairs associated with the session.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	TMap<FString, FString> CustomSettings = {
		{ TEXT("SESSIONTEMPLATENAME"), TEXT("GameSession") }
	};
};

/**
 * @struct FMSFFindSessionsOptions
 * @brief Configuration parameters for searching active sessions.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFFindSessionsOptions
{
	GENERATED_BODY()

	/// The maximum number of search results to retrieve.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	int32 MaxResults = 20;

	/// A specific template name to filter sessions by.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	FString SessionTemplateName = TEXT("GameSession");
};

/**
 * @struct FMSFSessionSearchResult
 * @brief Contains information about a single session found during a search.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFSessionSearchResult
{
	GENERATED_BODY()

	/// Internal index handle used to identify this search result when joining.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 ResultHandle = INDEX_NONE;

	/// The display name of the user hosting the session.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString OwningUserName;

	/// Number of currently available slots in the session.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 OpenPublicConnections = 0;

	/// Total maximum capacity of the session.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 MaxPublicConnections = 0;

	/// Network latency to the session in milliseconds. -1 if unknown.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 PingInMs = -1;
	
	/// Custom key-value settings retrieved from the session host.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	TMap<FString, FString> CustomSettings;
};

/**
 * @struct FMSFFindSessionsResult
 * @brief The full result set from a session search operation.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFFindSessionsResult
{
	GENERATED_BODY()

	/// True if the search query completed successfully.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	bool bWasSuccessful = false;

	/// The backend service that executed the search.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	/// Array of sessions found during the search.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	TArray<FMSFSessionSearchResult> Sessions;

	/// Human-readable error message if the search failed.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString ErrorMessage;

	/**
	 * @brief Helper function to construct a failed search result.
	 * @param Service The service that failed.
	 * @param Msg The error message.
	 * @return A populated FMSFFindSessionsResult indicating failure.
	 */
	static FMSFFindSessionsResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFFindSessionsResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

/**
 * @struct FMSFJoinSessionOptions
 * @brief Information required to join a specific session.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFJoinSessionOptions
{
	GENERATED_BODY()

	/// The local name to assign to the session upon joining.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	FName SessionName = NAME_GameSession;

	/// The handle ID obtained from an FMSFSessionSearchResult. Required for standard matchmaking joins.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	int32 SearchResultHandle = INDEX_NONE;

	/// The handle ID obtained from an FMSFSessionInvite. When set, it is used instead of SearchResultHandle.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	int32 InviteHandle = INDEX_NONE;

	/// A secret string used for direct connects or Discord rich presence joins.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Session")
	FString JoinSecret;
};

/**
 * @struct FMSFSessionResult
 * @brief The result of a generic session operation (Create, Join, Leave, etc.).
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFSessionResult
{
	GENERATED_BODY()

	/// True if the operation succeeded.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	bool bWasSuccessful = false;

	/// The backend service that handled the operation.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	/// IP or connection string needed to perform a ClientTravel to the session host.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString ConnectString;
	
	/// Player hosting the joined session. Empty if the backend does not report it.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FMSFUserId HostUserId;

	/// Secret string required to invite others or join via presence.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString SessionSecret;

	/// Backend identifier of the session.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString SessionId;

	/// Human-readable error message if the operation failed.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString ErrorMessage;
		
	/// Any custom settings established or retrieved during the operation.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	TMap<FString, FString> CustomSettings;

	/**
	 * @brief Helper function to construct a failed session operation result.
	 * @param Service The service that failed.
	 * @param Msg The error message.
	 * @return A populated FMSFSessionResult indicating failure.
	 */
	static FMSFSessionResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFSessionResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

/**
 * @struct FMSFSessionInfo
 * @brief State of the session or lobby the local player is currently in.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFSessionInfo
{
	GENERATED_BODY()

	/// The backend service that manages the session.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	/// The local name of the session, as used by LeaveSession, DestroySession and SendInvite.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FName SessionName;

	/// Backend identifier of the session.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString SessionId;

	/// Secret string required to invite others or join via presence. Empty if the backend does not use it.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString SessionSecret;

	/// Player hosting the session. Empty if the backend does not report it.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FMSFUserId HostUserId;

	/// True if the local player is hosting the session.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	bool bIsHost = false;

	/// Number of players in the session, including the local one.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 CurrentPlayers = 0;

	/// Maximum number of players of the session. 0 if the backend does not report it.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	int32 MaxPlayers = 0;

	/// Custom settings published by the session. Empty if the backend does not support them.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	TMap<FString, FString> CustomSettings;
};

/**
 * @struct FMSFSessionMember
 * @brief A player who is in the same session as the local player.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFSessionMember
{
	GENERATED_BODY()

	/// The standardized unique identifier of the player, the same one OnSessionMemberChanged reports.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FMSFUserId UserId;

	/// The display name of the player, or the platform id if the backend does not know the name.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	FString DisplayName;

	/// True if the player is hosting the session. In Discord, the player who created the lobby.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
	bool bIsHost = false;
};

/**
 * @struct FMSFInviteResult
 * @brief The result of sending a session invitation.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFInviteResult
{
    GENERATED_BODY()

	/// True if the invitation was successfully dispatched.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    bool bWasSuccessful = false;

	/// The backend service used to send the invite.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    EMSFServiceType ServiceUsed = EMSFServiceType::None;

	/// Error message if the invite dispatch failed.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    FString ErrorMessage;

	/**
	 * @brief Helper function to construct a failed invite result.
	 * @param Service The service that failed.
	 * @param Msg The error message.
	 * @return A populated FMSFInviteResult indicating failure.
	 */
    static FMSFInviteResult MakeFail(EMSFServiceType Service, const FString& Msg)
    {
        FMSFInviteResult Result;
        Result.bWasSuccessful = false;
        Result.ServiceUsed = Service;
        Result.ErrorMessage = Msg;
        return Result;
    }
};

/**
 * @struct FMSFSessionInvite
 * @brief Data describing an incoming session invitation.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFSessionInvite
{
    GENERATED_BODY()

	/// The standardized ID of the user who sent the invite.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    FString SenderUserId;

	/// The display name of the user who sent the invite.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    FString SenderDisplayName;

	/// Internal handle used by the framework to accept or reject the invite.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    int32 InviteHandle = INDEX_NONE;

	/// The backend service through which the invite was received.
    UPROPERTY(BlueprintReadOnly, Category = "MSF|Session")
    EMSFServiceType ServiceUsed = EMSFServiceType::None;
};

/**
 * @struct FMSFPresenceOptions
 * @brief Information used to update the local user's rich presence.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFPresenceOptions
{
	GENERATED_BODY()

	/// The main status message.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	FString StatusText;

	/// Additional details about the current activity.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	FString Details;

	/// The secret string required for other players to join the user's game.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	FString JoinSecret;

	/// Current number of players in the user's party.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	int32 PartyCurrentSize = 1;

	/// Maximum number of players allowed in the user's party.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Presence")
	int32 PartyMaxSize = 4;
};

/**
 * @struct FMSFPresenceResult
 * @brief The result of a presence update or clear operation.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFPresenceResult
{
	GENERATED_BODY()

	/// True if the presence operation was successful.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Presence")
	bool bWasSuccessful = false;

	/// The backend service handling the presence.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Presence")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	/// Error message if the operation failed.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Presence")
	FString ErrorMessage;

	/**
	 * @brief Helper function to construct a failed presence result.
	 * @param Service The service that failed.
	 * @param Msg The error message.
	 * @return A populated FMSFPresenceResult indicating failure.
	 */
	static FMSFPresenceResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFPresenceResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

/**
 * @struct FMSFVoiceOptions
 * @brief Options to configure when joining a voice chat channel.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFVoiceOptions
{
	GENERATED_BODY()

	/// The name of the session/channel to join for voice communications.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	FName SessionName = NAME_GameSession;

	/// If true, the local user will join with their microphone muted.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bMuted = false;

	/// If true, the local user will join deafened.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bDeafened = false;
};

/**
 * @struct FMSFVoiceResult
 * @brief The result of joining or leaving a voice channel.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFVoiceResult
{
	GENERATED_BODY()

	/// True if the voice operation succeeded.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	bool bWasSuccessful = false;

	/// The backend service handling the voice chat.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	/// Error message if the operation failed.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	FString ErrorMessage;

	/**
	 * @brief Helper function to construct a failed voice operation result.
	 * @param Service The service that failed.
	 * @param Msg The error message.
	 * @return A populated FMSFVoiceResult indicating failure.
	 */
	static FMSFVoiceResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFVoiceResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

/**
 * @struct FMSFAudioDeviceInfo
 * @brief Contains information about a hardware audio device.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFAudioDeviceInfo
{
	GENERATED_BODY()

	/// Hardware identifier string used by the OS/backend for the device.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	FString DeviceId;

	/// Human-readable display name of the device.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Voice")
	FString DisplayName;
};

/**
 * @struct FMSFAdvancedVoiceSettings
 * @brief Advanced audio processing toggles for voice communications.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFAdvancedVoiceSettings
{
	GENERATED_BODY()

	/// Enables software-based noise suppression.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bEnableNoiseSuppression = true;

	/// Enables software-based echo cancellation.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bEnableEchoCancellation = true;

	/// Enables automatic gain control to balance microphone volume levels.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bEnableAutomaticGainControl = true;
	
	/// Enables advanced high-quality noise cancellation.
	UPROPERTY(BlueprintReadWrite, Category = "MSF|Voice")
	bool bEnableHighQualityNoiseCancellation = false;
};

/**
 * @brief Represents the connection status of a voice call.
 */
UENUM(BlueprintType)
enum class EMSFVoiceCallStatus : uint8
{
	/// The user is entirely disconnected from voice.
	Disconnected,
	/// The connection process has started.
	Joining,
	/// Negotiating network signaling.
	Connecting,
	/// Successfully connected and transmitting/receiving audio.
	Connected,
	/// The connection dropped and is attempting to recover automatically.
	Reconnecting,
	/// A critical error occurred during the call.
	Error
};

/**
 * @struct FMSFEOSFriendInfo
 * @brief Internal specific struct for caching Epic Online Services friend data.
 */
USTRUCT(BlueprintType)
struct FMSFEOSFriendInfo
{
	GENERATED_BODY()

	/// Display name of the EOS friend.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString DisplayName;

	/// Internal net ID string mapped from EOS.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString UniqueNetIdStr;
};

/**
 * @brief Defines the online state of a friend.
 */
UENUM(BlueprintType)
enum class EMSFFriendStatus : uint8
{
	/// The user is currently offline.
	Offline,
	/// The user is online and available.
	Online,
	/// The user has been inactive for a while.
	Idle,
	/// The user does not wish to be disturbed.
	DoNotDisturb,
	/// The user is currently playing this specific game.
	PlayingThisGame,
	/// The user is playing a different game.
	PlayingOtherGame
};

/**
 * @brief Defines the relational state between the local user and another user.
 */
UENUM(BlueprintType)
enum class EMSFFriendRelationship : uint8
{
	/// No known relationship.
	None,
	/// The users are mutually friends.
	Friend,
	/// The local user has received a friend request from this user.
	PendingIncoming,
	/// The local user has sent a friend request to this user.
	PendingOutgoing,
	/// The local user has blocked this user.
	Blocked
};

/**
 * @struct FMSFFriendInfo
 * @brief Comprehensive data describing a user in the friends list.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFFriendInfo
{
	GENERATED_BODY()

	/// Standardized ID of the friend.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FMSFUserId UserId;

	/// The display name/nickname.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString DisplayName;

	/// The true underlying username or account handle.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString Username;

	/// URL pointing to the user's avatar image.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString AvatarUrl;

	/// The current online status of the user.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	EMSFFriendStatus Status = EMSFFriendStatus::Offline;

	/// The current relationship status.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	EMSFFriendRelationship Relationship = EMSFFriendRelationship::None;

	/// True if this is a provisional or unverified account.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	bool bIsProvisional = false;
};

/**
 * @struct FMSFFriendActionResult
 * @brief The result of a social action.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFFriendActionResult
{
	GENERATED_BODY()

	/// True if the social action was successfully processed.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	bool bWasSuccessful = false;

	/// The backend service that processed the action.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	EMSFServiceType ServiceUsed = EMSFServiceType::None;

	/// Error message if the action failed.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Friends")
	FString ErrorMessage;

	/**
	 * @brief Helper function to construct a failed friend action result.
	 * @param Service The service used.
	 * @param Msg The error message.
	 * @return A populated FMSFFriendActionResult indicating failure.
	 */
	static FMSFFriendActionResult MakeFail(EMSFServiceType Service, const FString& Msg)
	{
		FMSFFriendActionResult Result;
		Result.bWasSuccessful = false;
		Result.ServiceUsed = Service;
		Result.ErrorMessage = Msg;
		return Result;
	}
};

/**
 * @struct FMSFChatMessage
 * @brief Represents a single message within a chat system.
 */
USTRUCT(BlueprintType)
struct MSFCORE_API FMSFChatMessage
{
	GENERATED_BODY()

	/// Unique identifier for this specific message.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	FString MessageId;

	/// ID of the user who sent the message.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	FString SenderId;

	/// The display name of the user who sent the message.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	FString SenderName;

	/// ID of the channel or lobby where the message was sent.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	FString ChannelId;

	/// The raw text content of the message.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	FString Content;

	/// True if this message was sent to a group lobby. False if it's a Direct Message.
	UPROPERTY(BlueprintReadOnly, Category = "MSF|Chat")
	bool bIsLobbyMessage = false;
};
