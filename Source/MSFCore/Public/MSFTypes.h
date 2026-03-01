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
};
