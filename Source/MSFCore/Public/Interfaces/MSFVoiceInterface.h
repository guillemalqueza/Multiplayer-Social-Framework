// Copyright Guillem Alqueza Mayench. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MSFTypes.h"
#include "MSFVoiceInterface.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMSFVoiceInterface : public UInterface
{
    GENERATED_BODY()
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFJoinVoiceComplete, const FMSFVoiceResult& /*Result*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMSFLeaveVoiceComplete, const FMSFVoiceResult& /*Result*/);

class MSFCORE_API IMSFVoiceInterface
{
    GENERATED_BODY()

public:
    virtual void Initialize() = 0;
    virtual void Shutdown();

    virtual void JoinVoice(const FMSFVoiceOptions& Options) = 0;
    virtual void LeaveVoice(FName SessionName) = 0;

    virtual void SetMuted(bool bMuted) = 0;
    virtual void SetDeafened(bool bDeafened) = 0;

    virtual bool IsMuted() const { return bIsMuted; }
    virtual bool IsDeafened() const { return bIsDeafened; }
    virtual bool IsInVoice() const { return bIsInVoice; }

    virtual FOnMSFJoinVoiceComplete& GetOnJoinVoiceCompleteDelegate() { return OnJoinVoiceCompleteDelegate; }
    virtual FOnMSFLeaveVoiceComplete& GetOnLeaveVoiceCompleteDelegate() { return OnLeaveVoiceCompleteDelegate; }

protected:
    bool bIsInVoice = false;
    bool bIsMuted = false;
    bool bIsDeafened = false;

    FOnMSFJoinVoiceComplete  OnJoinVoiceCompleteDelegate;
    FOnMSFLeaveVoiceComplete OnLeaveVoiceCompleteDelegate;
};
