// Copyright (c) PHONK AI Collective.
#include "PhonkAIBridge.h"
#include "PHONKAI.h"
#include "PhonkAISettings.h"
#include "PhonkAIOracle.h"
#include "PhonkAIProviders.h"
#include "Editor.h"

void UPhonkAIBridgeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Providers.Add(EPhonkAIProvider::OpenAI,   NewObject<UPhonkAIOpenAIProvider>(this));
	Providers.Add(EPhonkAIProvider::Claude,   NewObject<UPhonkAIClaudeProvider>(this));
	Providers.Add(EPhonkAIProvider::Gemini,   NewObject<UPhonkAIGeminiProvider>(this));
	Providers.Add(EPhonkAIProvider::LocalLLM, NewObject<UPhonkAILocalProvider>(this));

	SetStatus(EPhonkAIStatus::Offline);
	FString Reason;
	const EPhonkAIProvider DefaultKind = UPhonkAISettings::GetChecked()->DefaultProvider;
	if (IsProviderReady(DefaultKind, Reason))
	{
		SetStatus(EPhonkAIStatus::Online);
	}
}

void UPhonkAIBridgeSubsystem::Deinitialize()
{
	Providers.Reset();
	Super::Deinitialize();
}

void UPhonkAIBridgeSubsystem::SetStatus(EPhonkAIStatus NewStatus)
{
	if (Status != NewStatus)
	{
		Status = NewStatus;
		if (OnStatusChanged.IsBound())
		{
			OnStatusChanged.Broadcast(Status);
		}
	}
}

TScriptInterface<IPhonkAIProvider> UPhonkAIBridgeSubsystem::ResolveProvider(EPhonkAIProvider Kind) const
{
	TScriptInterface<IPhonkAIProvider> Result;
	if (const TObjectPtr<UObject>* Found = Providers.Find(Kind))
	{
		Result.SetObject(Found->Get());
		Result.SetInterface(Cast<IPhonkAIProvider>(Found->Get()));
	}
	return Result;
}

bool UPhonkAIBridgeSubsystem::IsProviderReady(EPhonkAIProvider Provider, FString& OutReason) const
{
	const TScriptInterface<IPhonkAIProvider> P = ResolveProvider(Provider);
	if (!P) { OutReason = TEXT("Provider not instantiated."); return false; }
	return P->IsReady(OutReason);
}

void UPhonkAIBridgeSubsystem::Send(const FPhonkAIRequest& Request)
{
	const TScriptInterface<IPhonkAIProvider> P = ResolveProvider(Request.Provider);
	FString Reason;
	if (!P || !P->IsReady(Reason))
	{
		FPhonkAIResponse Err;
		Err.bSuccess = false;
		Err.ErrorMessage = Reason.IsEmpty() ? TEXT("Provider unavailable.") : Reason;
		if (OnResponse.IsBound()) OnResponse.Broadcast(Err);
		SetStatus(EPhonkAIStatus::Error);
		return;
	}

	SetStatus(EPhonkAIStatus::Processing);

	TWeakObjectPtr<UPhonkAIBridgeSubsystem> WeakThis(this);
	FPhonkAIOnResponse Sink;
	Sink.AddLambda([WeakThis](const FPhonkAIResponse& R)
	{
		if (!WeakThis.IsValid()) return;
		UPhonkAIBridgeSubsystem* Self = WeakThis.Get();
		Self->SetStatus(R.bSuccess ? EPhonkAIStatus::Online : EPhonkAIStatus::Error);
		if (Self->OnResponse.IsBound()) Self->OnResponse.Broadcast(R);
	});

	P->SendRequest(Request, Sink, OnStreamDelta);
}

void UPhonkAIBridgeSubsystem::Ask(const FString& UserPrompt)
{
	const UPhonkAISettings* Settings = UPhonkAISettings::GetChecked();

	FPhonkAIRequest Req;
	Req.Provider = Settings->DefaultProvider;
	Req.Temperature = Settings->DefaultTemperature;

	if (UPhonkAIOracleSubsystem* Oracle = GEditor
		? GEditor->GetEditorSubsystem<UPhonkAIOracleSubsystem>() : nullptr)
	{
		Req.OracleContext = Oracle->BuildContext();
	}

	FPhonkAIMessage Msg;
	Msg.Role = EPhonkAIRole::User;
	Msg.Content = UserPrompt;
	Req.Messages.Add(Msg);

	Send(Req);
}
