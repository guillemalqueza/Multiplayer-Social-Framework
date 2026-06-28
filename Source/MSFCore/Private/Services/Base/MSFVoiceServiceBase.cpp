// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "Services/Base/MSFVoiceServiceBase.h"

void UMSFVoiceServiceBase::Shutdown()
{
	OnJoinVoiceCompleteDelegate.Clear();
	OnLeaveVoiceCompleteDelegate.Clear();
	OnVoiceCallStatusChangedDelegate.Clear();
	OnVoiceParticipantChangedDelegate.Clear();
	OnVoiceSpeakingStatusChangedDelegate.Clear();
	OnVoiceStateChangedDelegate.Clear();
	OnInputDevicesRetrievedDelegate.Clear();
	OnOutputDevicesRetrievedDelegate.Clear();

	bIsInVoice = false;
	bIsMuted = false;
	bIsDeafened = false;
}
