// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "Services/Base/MSFSessionServiceBase.h"

void UMSFSessionServiceBase::Shutdown()
{
	OnCreateSessionCompleteDelegate.Clear();
	OnStartSessionCompleteDelegate.Clear();
	OnEndSessionCompleteDelegate.Clear();
	OnDestroySessionCompleteDelegate.Clear();
	OnFindSessionsCompleteDelegate.Clear();
	OnJoinSessionCompleteDelegate.Clear();
	OnLeaveSessionCompleteDelegate.Clear();
	OnSendInviteCompleteDelegate.Clear();
	OnSessionInviteReceivedDelegate.Clear();
	OnLobbyMembersChangedDelegate.Clear();
	OnSessionMemberChangedDelegate.Clear();
}
