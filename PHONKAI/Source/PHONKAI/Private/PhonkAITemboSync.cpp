// Copyright (c) PHONK AI Collective.
#include "PhonkAITemboSync.h"
#include "PHONKAI.h"
#include "PhonkAISettings.h"
#include "PhonkAIEvolution.h"
#include "Editor.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/App.h"
#include "Misc/Base64.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Async/Async.h"

namespace PhonkTemboPrivate
{
	static FString GetToken()
	{
		FString Token;
		if (GConfig)
		{
			GConfig->GetString(TEXT("/Script/PHONKAI.Vault.Tembo"), TEXT("KeyBlob"),
				Token, GEditorPerProjectIni);
			if (!Token.IsEmpty())
			{
				FString Decoded;
				if (FBase64::Decode(Token, Decoded)) return Decoded;
			}
		}
		return FString();
	}
}

FString UPhonkAITemboSyncSubsystem::BuildProjectIdentifier() const
{
	const FString Slug = UPhonkAISettings::GetChecked()->TemboProjectSlug;
	return Slug.IsEmpty() ? FString(FApp::GetProjectName()) : Slug;
}

FString UPhonkAITemboSyncSubsystem::BuildEndpoint(const TCHAR* Verb) const
{
	const FString Base = UPhonkAISettings::GetChecked()->TemboEndpoint;
	return FString::Printf(TEXT("%s/%s/%s"), *Base, Verb, *BuildProjectIdentifier());
}

void UPhonkAITemboSyncSubsystem::Push()
{
	if (!UPhonkAISettings::GetChecked()->bEnableTemboSync)
	{
		if (OnPushed.IsBound()) OnPushed.Broadcast(false, TEXT("Tembo sync disabled in settings."));
		return;
	}

	UPhonkAIEvolutionSubsystem* Evo = GEditor ? GEditor->GetEditorSubsystem<UPhonkAIEvolutionSubsystem>() : nullptr;
	if (!Evo)
	{
		if (OnPushed.IsBound()) OnPushed.Broadcast(false, TEXT("Evolution subsystem unavailable."));
		return;
	}

	// Serialize the learned memory.
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("project"), BuildProjectIdentifier());
	Root->SetStringField(TEXT("pushedAt"), FDateTime::UtcNow().ToIso8601());

	TArray<TSharedPtr<FJsonValue>> Arr;
	for (const FPhonkEvolutionEntry& E : Evo->GetEntries())
	{
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("label"), E.TransactionLabel);
		O->SetStringField(TEXT("summary"), E.Summary);
		O->SetBoolField(TEXT("reverted"), E.bReverted);
		O->SetStringField(TEXT("at"), E.At.ToIso8601());
		Arr.Add(MakeShared<FJsonValueObject>(O));
	}
	Root->SetArrayField(TEXT("entries"), Arr);
	Root->SetStringField(TEXT("styleBias"), Evo->BuildStyleBias());

	FString Body;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> W =
		TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Body);
	FJsonSerializer::Serialize(Root, W);

	const TSharedRef<IHttpRequest> Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(BuildEndpoint(TEXT("push")));
	Req->SetVerb(TEXT("POST"));
	Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	const FString Tok = PhonkTemboPrivate::GetToken();
	if (!Tok.IsEmpty())
	{
		Req->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *Tok));
	}
	Req->SetContentAsString(Body);
	Req->SetTimeout(60.0f);

	TWeakObjectPtr<UPhonkAITemboSyncSubsystem> Weak(this);
	Req->OnProcessRequestComplete().BindLambda(
		[Weak](FHttpRequestPtr, FHttpResponsePtr Resp, bool bOk)
		{
			const bool bGood = bOk && Resp.IsValid()
				&& Resp->GetResponseCode() >= 200 && Resp->GetResponseCode() < 300;
			const FString Msg = bGood ? TEXT("Pushed.") :
				(Resp.IsValid() ? FString::Printf(TEXT("HTTP %d: %s"), Resp->GetResponseCode(),
					*Resp->GetContentAsString().Left(256)) : TEXT("No response."));

			AsyncTask(ENamedThreads::GameThread, [Weak, bGood, Msg]()
			{
				if (Weak.IsValid() && Weak->OnPushed.IsBound())
					Weak->OnPushed.Broadcast(bGood, Msg);
			});
		});
	Req->ProcessRequest();
}

void UPhonkAITemboSyncSubsystem::Pull()
{
	if (!UPhonkAISettings::GetChecked()->bEnableTemboSync)
	{
		if (OnPulled.IsBound()) OnPulled.Broadcast(false, TEXT("Tembo sync disabled in settings."));
		return;
	}

	const TSharedRef<IHttpRequest> Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(BuildEndpoint(TEXT("pull")));
	Req->SetVerb(TEXT("GET"));
	const FString Tok = PhonkTemboPrivate::GetToken();
	if (!Tok.IsEmpty())
	{
		Req->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *Tok));
	}
	Req->SetTimeout(60.0f);

	TWeakObjectPtr<UPhonkAITemboSyncSubsystem> Weak(this);
	Req->OnProcessRequestComplete().BindLambda(
		[Weak](FHttpRequestPtr, FHttpResponsePtr Resp, bool bOk)
		{
			if (!bOk || !Resp.IsValid() || Resp->GetResponseCode() < 200 || Resp->GetResponseCode() >= 300)
			{
				const FString Msg = Resp.IsValid()
					? FString::Printf(TEXT("HTTP %d"), Resp->GetResponseCode())
					: FString(TEXT("No response."));
				AsyncTask(ENamedThreads::GameThread, [Weak, Msg]()
				{
					if (Weak.IsValid() && Weak->OnPulled.IsBound())
						Weak->OnPulled.Broadcast(false, Msg);
				});
				return;
			}

			const FString Body = Resp->GetContentAsString();
			AsyncTask(ENamedThreads::GameThread, [Weak, Body]()
			{
				if (!Weak.IsValid()) return;
				TSharedPtr<FJsonObject> Root;
				const TSharedRef<TJsonReader<>> R = TJsonReaderFactory<>::Create(Body);
				if (!FJsonSerializer::Deserialize(R, Root) || !Root.IsValid())
				{
					if (Weak->OnPulled.IsBound())
						Weak->OnPulled.Broadcast(false, TEXT("Bad JSON from Tembo."));
					return;
				}

				TArray<FPhonkEvolutionEntry> Pulled;
				const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
				if (Root->TryGetArrayField(TEXT("entries"), Arr) && Arr)
				{
					for (const TSharedPtr<FJsonValue>& V : *Arr)
					{
						const TSharedPtr<FJsonObject> O = V->AsObject();
						if (!O.IsValid()) continue;
						FPhonkEvolutionEntry E;
						E.TransactionLabel = O->GetStringField(TEXT("label"));
						E.Summary = O->GetStringField(TEXT("summary"));
						E.bReverted = O->GetBoolField(TEXT("reverted"));
						FDateTime::ParseIso8601(*O->GetStringField(TEXT("at")), E.At);
						Pulled.Add(MoveTemp(E));
					}
				}

				if (UPhonkAIEvolutionSubsystem* Evo = GEditor
					? GEditor->GetEditorSubsystem<UPhonkAIEvolutionSubsystem>() : nullptr)
				{
					Evo->ReplaceEntries(Pulled);
				}
				if (Weak->OnPulled.IsBound())
					Weak->OnPulled.Broadcast(true, FString::Printf(TEXT("Pulled %d entries."), Pulled.Num()));
			});
		});
	Req->ProcessRequest();
}
