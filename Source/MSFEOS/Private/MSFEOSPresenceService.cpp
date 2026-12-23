// Copyright Guillem Alqueza Mayench. All Rights Reserved.


#include "MSFEOSPresenceService.h"

#include "IEOSSDKManager.h"
#include "IOnlineSubsystemEOS.h"
#include "MSFGameInstanceSubsystem.h"
#include "MSFLog.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineIdentityInterface.h"

#include "eos_common.h"
#include "eos_presence.h"
#include "eos_sdk.h"

namespace MSFEOSPresence
{
	/// Data kept alive until EOS answers a SetPresence call.
	struct FRequest
	{
		TFunction<void(EOS_EResult)> OnComplete;
	};

	static void EOS_CALL OnSetPresenceComplete(const EOS_Presence_SetPresenceCallbackInfo* Info)
	{
		if (EOS_EResult_IsOperationComplete(Info->ResultCode) == EOS_FALSE)
		{
			return;
		}

		const TUniquePtr<FRequest> Request(static_cast<FRequest*>(Info->ClientData));
		Request->OnComplete(Info->ResultCode);
	}

	/// Shortens a text until it fits in the given number of UTF-8 bytes.
	static FString ClampToUtf8Length(FString Text, int32 MaxBytes)
	{
		while (FTCHARToUTF8(*Text).Length() > MaxBytes)
		{
			Text.LeftChopInline(1);
		}
		return Text;
	}
}

void UMSFEOSPresenceService::Initialize()
{
	if (UMSFGameInstanceSubsystem* Subsystem = Cast<UMSFGameInstanceSubsystem>(GetOuter()))
	{
		Subsystem->OnLogoutComplete.AddDynamic(this, &UMSFEOSPresenceService::HandleLogout);
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Initialized"));
}

void UMSFEOSPresenceService::Shutdown()
{
	PublishedDataKeys.Reset();

	Super::Shutdown();
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Shutdown"));
}

void UMSFEOSPresenceService::HandleLogout(const FMSFLogoutResult& Result)
{
	if (Result.bWasSuccessful && Result.ServiceUsed == EMSFServiceType::EOS)
	{
		PublishedDataKeys.Reset();
	}
}

FString UMSFEOSPresenceService::GetLocalEpicAccountId() const
{
	const IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM);
	const IOnlineIdentityPtr Identity = OnlineSub ? OnlineSub->GetIdentityInterface() : nullptr;
	const FUniqueNetIdPtr UserId = Identity.IsValid() ? Identity->GetUniquePlayerId(LocalUserIndex) : nullptr;

	FString EpicAccountId;
	FString ProductUserId;
	if (UserId.IsValid())
	{
		UserId->ToString().Split(TEXT("|"), &EpicAccountId, &ProductUserId);
	}
	return EpicAccountId;
}

void UMSFEOSPresenceService::UpdatePresence(const FMSFPresenceOptions& Options)
{
	TMap<FString, FString> Data;
	if (!Options.Details.IsEmpty())
	{
		Data.Add(TEXT("details"), Options.Details);
	}
	if (Options.PartyMaxSize > 0)
	{
		Data.Add(TEXT("party_size"), FString::Printf(TEXT("%d/%d"), Options.PartyCurrentSize, Options.PartyMaxSize));
	}

	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Setting presence: \"%s\" (%d/%d)"),
	       *Options.StatusText, Options.PartyCurrentSize, Options.PartyMaxSize);

	SendPresence(Options.StatusText, Data, false);
}

void UMSFEOSPresenceService::ClearPresence()
{
	UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Clearing presence"));

	SendPresence(FString(), TMap<FString, FString>(), true);
}

void UMSFEOSPresenceService::SendPresence(const FString& StatusText, const TMap<FString, FString>& Data, bool bIsClear)
{
	const FString EpicAccountId = GetLocalEpicAccountId();
	if (EpicAccountId.IsEmpty())
	{
		FinishRequest(bIsClear, TEXT("EOS presence requires a user logged in with an Epic account."));
		return;
	}

	const IOnlineSubsystemEOS* EOSSub = static_cast<IOnlineSubsystemEOS*>(Online::GetSubsystem(GetWorld(), EOS_SUBSYSTEM));
	const IEOSPlatformHandlePtr Platform = EOSSub ? EOSSub->GetEOSPlatformHandle() : nullptr;
	const EOS_HPresence PresenceHandle = Platform.IsValid() ? EOS_Platform_GetPresenceInterface(*Platform) : nullptr;
	if (!PresenceHandle)
	{
		FinishRequest(bIsClear, TEXT("EOS presence interface not available."));
		return;
	}

	const EOS_EpicAccountId LocalUserId = EOS_EpicAccountId_FromString(TCHAR_TO_UTF8(*EpicAccountId));

	EOS_Presence_CreatePresenceModificationOptions CreateOptions = {};
	CreateOptions.ApiVersion = EOS_PRESENCE_CREATEPRESENCEMODIFICATION_API_LATEST;
	CreateOptions.LocalUserId = LocalUserId;

	EOS_HPresenceModification Modification = nullptr;
	EOS_EResult Result = EOS_Presence_CreatePresenceModification(PresenceHandle, &CreateOptions, &Modification);

	if (Result == EOS_EResult::EOS_Success)
	{
		EOS_PresenceModification_SetStatusOptions StatusOptions = {};
		StatusOptions.ApiVersion = EOS_PRESENCEMODIFICATION_SETSTATUS_API_LATEST;
		StatusOptions.Status = EOS_Presence_EStatus::EOS_PS_Online;
		Result = EOS_PresenceModification_SetStatus(Modification, &StatusOptions);
	}

	if (Result == EOS_EResult::EOS_Success)
	{
		const FTCHARToUTF8 RichText(
			*MSFEOSPresence::ClampToUtf8Length(StatusText, EOS_PRESENCE_RICH_TEXT_MAX_VALUE_LENGTH));

		EOS_PresenceModification_SetRawRichTextOptions TextOptions = {};
		TextOptions.ApiVersion = EOS_PRESENCEMODIFICATION_SETRAWRICHTEXT_API_LATEST;
		TextOptions.RichText = RichText.Get();
		Result = EOS_PresenceModification_SetRawRichText(Modification, &TextOptions);
	}

	if (Result == EOS_EResult::EOS_Success && Data.Num() > 0)
	{
		TArray<FTCHARToUTF8> Strings;
		Strings.Reserve(Data.Num() * 2);

		TArray<EOS_Presence_DataRecord> Records;
		for (const TPair<FString, FString>& Pair : Data)
		{
			EOS_Presence_DataRecord& Record = Records.AddZeroed_GetRef();
			Record.ApiVersion = EOS_PRESENCE_DATARECORD_API_LATEST;
			Record.Key = Strings.Emplace_GetRef(*Pair.Key).Get();
			Record.Value = Strings.Emplace_GetRef(
				*MSFEOSPresence::ClampToUtf8Length(Pair.Value, EOS_PRESENCE_DATA_MAX_VALUE_LENGTH)).Get();
		}

		EOS_PresenceModification_SetDataOptions DataOptions = {};
		DataOptions.ApiVersion = EOS_PRESENCEMODIFICATION_SETDATA_API_LATEST;
		DataOptions.RecordsCount = Records.Num();
		DataOptions.Records = Records.GetData();
		Result = EOS_PresenceModification_SetData(Modification, &DataOptions);
	}

	TArray<FString> RemovedKeys;
	for (const FString& Key : PublishedDataKeys)
	{
		if (!Data.Contains(Key))
		{
			RemovedKeys.Add(Key);
		}
	}

	if (Result == EOS_EResult::EOS_Success && RemovedKeys.Num() > 0)
	{
		TArray<FTCHARToUTF8> Strings;
		Strings.Reserve(RemovedKeys.Num());

		TArray<EOS_PresenceModification_DataRecordId> RecordIds;
		for (const FString& Key : RemovedKeys)
		{
			EOS_PresenceModification_DataRecordId& RecordId = RecordIds.AddZeroed_GetRef();
			RecordId.ApiVersion = EOS_PRESENCEMODIFICATION_DATARECORDID_API_LATEST;
			RecordId.Key = Strings.Emplace_GetRef(*Key).Get();
		}

		EOS_PresenceModification_DeleteDataOptions DeleteOptions = {};
		DeleteOptions.ApiVersion = EOS_PRESENCEMODIFICATION_DELETEDATA_API_LATEST;
		DeleteOptions.RecordsCount = RecordIds.Num();
		DeleteOptions.Records = RecordIds.GetData();
		Result = EOS_PresenceModification_DeleteData(Modification, &DeleteOptions);
	}

	if (Result == EOS_EResult::EOS_Success)
	{
		PublishedDataKeys.Reset();
		Data.GetKeys(PublishedDataKeys);

		MSFEOSPresence::FRequest* Request = new MSFEOSPresence::FRequest();
		Request->OnComplete = [WeakThis = TWeakObjectPtr<UMSFEOSPresenceService>(this), RemovedKeys, bIsClear](EOS_EResult SetResult)
		{
			UMSFEOSPresenceService* This = WeakThis.Get();
			if (!This)
			{
				return;
			}

			if (SetResult == EOS_EResult::EOS_Success)
			{
				This->FinishRequest(bIsClear, FString());
				return;
			}

			This->PublishedDataKeys.Append(RemovedKeys);
			This->FinishRequest(bIsClear, UTF8_TO_TCHAR(EOS_EResult_ToString(SetResult)));
		};

		EOS_Presence_SetPresenceOptions SetOptions = {};
		SetOptions.ApiVersion = EOS_PRESENCE_SETPRESENCE_API_LATEST;
		SetOptions.LocalUserId = LocalUserId;
		SetOptions.PresenceModificationHandle = Modification;
		EOS_Presence_SetPresence(PresenceHandle, &SetOptions, Request, &MSFEOSPresence::OnSetPresenceComplete);
	}
	else
	{
		FinishRequest(bIsClear, UTF8_TO_TCHAR(EOS_EResult_ToString(Result)));
	}

	if (Modification)
	{
		EOS_PresenceModification_Release(Modification);
	}
}

void UMSFEOSPresenceService::FinishRequest(bool bIsClear, const FString& ErrorMessage)
{
	FMSFPresenceResult Result;
	if (ErrorMessage.IsEmpty())
	{
		UE_LOG(LogMSFEOS, Log, TEXT("MSFEOSPresenceService: Presence %s successfully"),
		       bIsClear ? TEXT("cleared") : TEXT("updated"));
		Result.bWasSuccessful = true;
		Result.ServiceUsed = EMSFServiceType::EOS;
	}
	else
	{
		UE_LOG(LogMSFEOS, Warning, TEXT("MSFEOSPresenceService: Failed to %s presence: %s"),
		       bIsClear ? TEXT("clear") : TEXT("update"), *ErrorMessage);
		Result = FMSFPresenceResult::MakeFail(EMSFServiceType::EOS, ErrorMessage);
	}

	if (bIsClear)
	{
		OnClearPresenceCompleteDelegate.Broadcast(Result);
	}
	else
	{
		OnUpdatePresenceCompleteDelegate.Broadcast(Result);
	}
}
