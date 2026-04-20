// Copyright (c) PHONK AI Collective.
#include "PhonkAIProviders.h"
#include "PHONKAI.h"
#include "PhonkAIVault.h"
#include "PhonkAISettings.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Async/Async.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Policies/CondensedJsonPrintPolicy.h"

namespace PhonkProviderPrivate
{
	static FString RoleToString(EPhonkAIRole R)
	{
		switch (R)
		{
		case EPhonkAIRole::System:    return TEXT("system");
		case EPhonkAIRole::User:      return TEXT("user");
		case EPhonkAIRole::Assistant: return TEXT("assistant");
		case EPhonkAIRole::Tool:      return TEXT("tool");
		}
		return TEXT("user");
	}
}

bool UPhonkAIProviderBase::IsReady(FString& OutReason) const
{
	if (!UPhonkAIVault::HasApiKey(GetProviderKind()))
	{
		OutReason = TEXT("API key missing in vault.");
		return false;
	}
	return true;
}

void UPhonkAIProviderBase::SendRequest(
	const FPhonkAIRequest& Request,
	FPhonkAIOnResponse OnResponse,
	FPhonkAIOnStream /*OnStreamDelta*/)
{
	const FString ApiKey = UPhonkAIVault::GetApiKey(GetProviderKind());
	const FString Endpoint = GetEndpoint(Request);
	const FString Payload = BuildPayload(Request);

	TSharedRef<IHttpRequest> Http = FHttpModule::Get().CreateRequest();
	Http->SetURL(Endpoint);
	Http->SetVerb(TEXT("POST"));
	Http->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	ApplyHeaders(Http, ApiKey);
	Http->SetContentAsString(Payload);
	Http->SetTimeout(120.0f);

	// HTTP callback fires on an arbitrary thread. Do JSON parsing there
	// (heavy work), then marshal the final delegate back to the Game Thread.
	TWeakObjectPtr<UPhonkAIProviderBase> WeakThis(this);
	Http->OnProcessRequestComplete().BindLambda(
		[WeakThis, OnResponse]
		(FHttpRequestPtr, FHttpResponsePtr HttpResp, bool bOk) mutable
		{
			FPhonkAIResponse Result;
			if (!bOk || !HttpResp.IsValid())
			{
				Result.bSuccess = false;
				Result.ErrorMessage = TEXT("HTTP request failed (no response).");
			}
			else if (HttpResp->GetResponseCode() < 200 || HttpResp->GetResponseCode() >= 300)
			{
				Result.bSuccess = false;
				Result.ErrorMessage = FString::Printf(TEXT("HTTP %d: %s"),
					HttpResp->GetResponseCode(), *HttpResp->GetContentAsString().Left(512));
			}
			else if (UPhonkAIProviderBase* Self = WeakThis.Get())
			{
				const FString Body = HttpResp->GetContentAsString();
				if (!Self->ParseResponse(Body, Result))
				{
					Result.bSuccess = false;
					Result.ErrorMessage = TEXT("Failed to parse provider response.");
				}
			}

			AsyncTask(ENamedThreads::GameThread, [OnResponse, Result]()
			{
				if (OnResponse.IsBound()) OnResponse.Broadcast(Result);
			});
		});

	Http->ProcessRequest();
}

// ─────────────────────────────────────────────────────────────────────────────
// OpenAI
// ─────────────────────────────────────────────────────────────────────────────
FString UPhonkAIOpenAIProvider::GetEndpoint(const FPhonkAIRequest&) const
{
	return TEXT("https://api.openai.com/v1/chat/completions");
}

void UPhonkAIOpenAIProvider::ApplyHeaders(const TSharedRef<IHttpRequest>& Req, const FString& ApiKey) const
{
	Req->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *ApiKey));
}

FString UPhonkAIOpenAIProvider::BuildPayload(const FPhonkAIRequest& Request) const
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("model"), Request.Model.IsEmpty() ? UPhonkAISettings::GetChecked()->OpenAIModel : Request.Model);
	Root->SetNumberField(TEXT("temperature"), Request.Temperature);
	Root->SetNumberField(TEXT("max_tokens"), Request.MaxTokens);

	TArray<TSharedPtr<FJsonValue>> Msgs;
	if (!Request.OracleContext.IsEmpty())
	{
		TSharedRef<FJsonObject> Sys = MakeShared<FJsonObject>();
		Sys->SetStringField(TEXT("role"), TEXT("system"));
		Sys->SetStringField(TEXT("content"), Request.OracleContext);
		Msgs.Add(MakeShared<FJsonValueObject>(Sys));
	}
	for (const FPhonkAIMessage& M : Request.Messages)
	{
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("role"), PhonkProviderPrivate::RoleToString(M.Role));
		O->SetStringField(TEXT("content"), M.Content);
		Msgs.Add(MakeShared<FJsonValueObject>(O));
	}
	Root->SetArrayField(TEXT("messages"), Msgs);

	FString Out;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> W =
		TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
	FJsonSerializer::Serialize(Root, W);
	return Out;
}

bool UPhonkAIOpenAIProvider::ParseResponse(const FString& Body, FPhonkAIResponse& Out) const
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> R = TJsonReaderFactory<>::Create(Body);
	if (!FJsonSerializer::Deserialize(R, Root) || !Root.IsValid()) return false;

	const TArray<TSharedPtr<FJsonValue>>* Choices = nullptr;
	if (!Root->TryGetArrayField(TEXT("choices"), Choices) || !Choices || Choices->Num() == 0) return false;

	const TSharedPtr<FJsonObject> Msg = (*Choices)[0]->AsObject()->GetObjectField(TEXT("message"));
	Out.Content = Msg->GetStringField(TEXT("content"));
	Out.bSuccess = true;

	const TSharedPtr<FJsonObject>* Usage = nullptr;
	if (Root->TryGetObjectField(TEXT("usage"), Usage) && Usage && Usage->IsValid())
	{
		Out.TokensUsed = (*Usage)->GetIntegerField(TEXT("total_tokens"));
	}
	return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Claude (Anthropic Messages API)
// ─────────────────────────────────────────────────────────────────────────────
FString UPhonkAIClaudeProvider::GetEndpoint(const FPhonkAIRequest&) const
{
	return TEXT("https://api.anthropic.com/v1/messages");
}

void UPhonkAIClaudeProvider::ApplyHeaders(const TSharedRef<IHttpRequest>& Req, const FString& ApiKey) const
{
	Req->SetHeader(TEXT("x-api-key"), ApiKey);
	Req->SetHeader(TEXT("anthropic-version"), TEXT("2023-06-01"));
}

FString UPhonkAIClaudeProvider::BuildPayload(const FPhonkAIRequest& Request) const
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("model"), Request.Model.IsEmpty() ? UPhonkAISettings::GetChecked()->ClaudeModel : Request.Model);
	Root->SetNumberField(TEXT("max_tokens"), Request.MaxTokens);
	Root->SetNumberField(TEXT("temperature"), Request.Temperature);

	if (!Request.OracleContext.IsEmpty())
	{
		Root->SetStringField(TEXT("system"), Request.OracleContext);
	}

	TArray<TSharedPtr<FJsonValue>> Msgs;
	for (const FPhonkAIMessage& M : Request.Messages)
	{
		if (M.Role == EPhonkAIRole::System) continue; // Claude uses top-level system field
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("role"),
			M.Role == EPhonkAIRole::Assistant ? TEXT("assistant") : TEXT("user"));
		O->SetStringField(TEXT("content"), M.Content);
		Msgs.Add(MakeShared<FJsonValueObject>(O));
	}
	Root->SetArrayField(TEXT("messages"), Msgs);

	FString Out;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> W =
		TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
	FJsonSerializer::Serialize(Root, W);
	return Out;
}

bool UPhonkAIClaudeProvider::ParseResponse(const FString& Body, FPhonkAIResponse& Out) const
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> R = TJsonReaderFactory<>::Create(Body);
	if (!FJsonSerializer::Deserialize(R, Root) || !Root.IsValid()) return false;

	const TArray<TSharedPtr<FJsonValue>>* Content = nullptr;
	if (!Root->TryGetArrayField(TEXT("content"), Content) || !Content) return false;

	FString Accum;
	for (const TSharedPtr<FJsonValue>& V : *Content)
	{
		const TSharedPtr<FJsonObject> Obj = V->AsObject();
		if (Obj.IsValid() && Obj->GetStringField(TEXT("type")) == TEXT("text"))
		{
			Accum += Obj->GetStringField(TEXT("text"));
		}
	}
	Out.Content = MoveTemp(Accum);
	Out.bSuccess = !Out.Content.IsEmpty();

	const TSharedPtr<FJsonObject>* Usage = nullptr;
	if (Root->TryGetObjectField(TEXT("usage"), Usage) && Usage && Usage->IsValid())
	{
		Out.TokensUsed = (*Usage)->GetIntegerField(TEXT("input_tokens"))
		              + (*Usage)->GetIntegerField(TEXT("output_tokens"));
	}
	return Out.bSuccess;
}

// ─────────────────────────────────────────────────────────────────────────────
// Gemini (v1beta generateContent)
// ─────────────────────────────────────────────────────────────────────────────
FString UPhonkAIGeminiProvider::GetEndpoint(const FPhonkAIRequest& Request) const
{
	const FString Model = Request.Model.IsEmpty()
		? UPhonkAISettings::GetChecked()->GeminiModel : Request.Model;
	const FString ApiKey = UPhonkAIVault::GetApiKey(EPhonkAIProvider::Gemini);
	return FString::Printf(
		TEXT("https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent?key=%s"),
		*Model, *ApiKey);
}

void UPhonkAIGeminiProvider::ApplyHeaders(const TSharedRef<IHttpRequest>&, const FString&) const
{
	// Gemini uses URL-based auth.
}

FString UPhonkAIGeminiProvider::BuildPayload(const FPhonkAIRequest& Request) const
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();

	if (!Request.OracleContext.IsEmpty())
	{
		TSharedRef<FJsonObject> Sys = MakeShared<FJsonObject>();
		TSharedRef<FJsonObject> SysPart = MakeShared<FJsonObject>();
		SysPart->SetStringField(TEXT("text"), Request.OracleContext);
		TArray<TSharedPtr<FJsonValue>> SysParts{ MakeShared<FJsonValueObject>(SysPart) };
		Sys->SetArrayField(TEXT("parts"), SysParts);
		Root->SetObjectField(TEXT("systemInstruction"), Sys);
	}

	TArray<TSharedPtr<FJsonValue>> Contents;
	for (const FPhonkAIMessage& M : Request.Messages)
	{
		if (M.Role == EPhonkAIRole::System) continue;
		TSharedRef<FJsonObject> C = MakeShared<FJsonObject>();
		C->SetStringField(TEXT("role"),
			M.Role == EPhonkAIRole::Assistant ? TEXT("model") : TEXT("user"));
		TSharedRef<FJsonObject> Part = MakeShared<FJsonObject>();
		Part->SetStringField(TEXT("text"), M.Content);
		TArray<TSharedPtr<FJsonValue>> Parts{ MakeShared<FJsonValueObject>(Part) };
		C->SetArrayField(TEXT("parts"), Parts);
		Contents.Add(MakeShared<FJsonValueObject>(C));
	}
	Root->SetArrayField(TEXT("contents"), Contents);

	TSharedRef<FJsonObject> GenCfg = MakeShared<FJsonObject>();
	GenCfg->SetNumberField(TEXT("temperature"), Request.Temperature);
	GenCfg->SetNumberField(TEXT("maxOutputTokens"), Request.MaxTokens);
	Root->SetObjectField(TEXT("generationConfig"), GenCfg);

	FString Out;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> W =
		TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
	FJsonSerializer::Serialize(Root, W);
	return Out;
}

bool UPhonkAIGeminiProvider::ParseResponse(const FString& Body, FPhonkAIResponse& Out) const
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> R = TJsonReaderFactory<>::Create(Body);
	if (!FJsonSerializer::Deserialize(R, Root) || !Root.IsValid()) return false;

	const TArray<TSharedPtr<FJsonValue>>* Candidates = nullptr;
	if (!Root->TryGetArrayField(TEXT("candidates"), Candidates) || Candidates->Num() == 0) return false;

	const TSharedPtr<FJsonObject> Content = (*Candidates)[0]->AsObject()->GetObjectField(TEXT("content"));
	const TArray<TSharedPtr<FJsonValue>> Parts = Content->GetArrayField(TEXT("parts"));

	FString Accum;
	for (const TSharedPtr<FJsonValue>& V : Parts)
	{
		Accum += V->AsObject()->GetStringField(TEXT("text"));
	}
	Out.Content = MoveTemp(Accum);
	Out.bSuccess = !Out.Content.IsEmpty();
	return Out.bSuccess;
}

// ─────────────────────────────────────────────────────────────────────────────
// Local LLM (OpenAI-compatible — e.g. Ollama, LM Studio, vLLM)
// ─────────────────────────────────────────────────────────────────────────────
bool UPhonkAILocalProvider::IsReady(FString& OutReason) const
{
	const FString Endpoint = UPhonkAISettings::GetChecked()->LocalLLMEndpoint;
	if (Endpoint.IsEmpty())
	{
		OutReason = TEXT("Local LLM endpoint not configured.");
		return false;
	}
	return true;
}

FString UPhonkAILocalProvider::GetEndpoint(const FPhonkAIRequest&) const
{
	return UPhonkAISettings::GetChecked()->LocalLLMEndpoint;
}

void UPhonkAILocalProvider::ApplyHeaders(const TSharedRef<IHttpRequest>& Req, const FString& ApiKey) const
{
	if (!ApiKey.IsEmpty())
	{
		Req->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *ApiKey));
	}
}

FString UPhonkAILocalProvider::BuildPayload(const FPhonkAIRequest& Request) const
{
	FPhonkAIRequest Copy = Request;
	if (Copy.Model.IsEmpty()) Copy.Model = UPhonkAISettings::GetChecked()->LocalLLMModel;

	// Piggyback on the OpenAI schema — that's what most local servers speak.
	const UPhonkAIOpenAIProvider* Compat = GetDefault<UPhonkAIOpenAIProvider>();
	return Compat->BuildPayload(Copy);
}

bool UPhonkAILocalProvider::ParseResponse(const FString& Body, FPhonkAIResponse& Out) const
{
	const UPhonkAIOpenAIProvider* Compat = GetDefault<UPhonkAIOpenAIProvider>();
	return Compat->ParseResponse(Body, Out);
}
