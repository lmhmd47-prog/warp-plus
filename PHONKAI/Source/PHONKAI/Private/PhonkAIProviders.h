// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PhonkAIProvider.h"
#include "PhonkAIProviders.generated.h"

/** Base class carrying shared HTTP plumbing. */
UCLASS(Abstract)
class UPhonkAIProviderBase : public UObject, public IPhonkAIProvider
{
	GENERATED_BODY()

public:
	virtual EPhonkAIProvider GetProviderKind() const override { return EPhonkAIProvider::OpenAI; }
	virtual bool IsReady(FString& OutReason) const override;
	virtual void SendRequest(
		const FPhonkAIRequest& Request,
		FPhonkAIOnResponse OnResponse,
		FPhonkAIOnStream OnStreamDelta) override;

public:
	virtual FString GetEndpoint(const FPhonkAIRequest& Request) const PURE_VIRTUAL(GetEndpoint, return FString(););
	virtual void ApplyHeaders(const TSharedRef<class IHttpRequest>& Req, const FString& ApiKey) const PURE_VIRTUAL(ApplyHeaders, );
	virtual FString BuildPayload(const FPhonkAIRequest& Request) const PURE_VIRTUAL(BuildPayload, return FString(););
	virtual bool ParseResponse(const FString& ResponseBody, FPhonkAIResponse& OutResponse) const PURE_VIRTUAL(ParseResponse, return false;);
};

UCLASS() class UPhonkAIOpenAIProvider : public UPhonkAIProviderBase
{
	GENERATED_BODY()
public:
	virtual EPhonkAIProvider GetProviderKind() const override { return EPhonkAIProvider::OpenAI; }
public:
	virtual FString GetEndpoint(const FPhonkAIRequest& Request) const override;
	virtual void ApplyHeaders(const TSharedRef<IHttpRequest>& Req, const FString& ApiKey) const override;
	virtual FString BuildPayload(const FPhonkAIRequest& Request) const override;
	virtual bool ParseResponse(const FString& ResponseBody, FPhonkAIResponse& OutResponse) const override;
};

UCLASS() class UPhonkAIClaudeProvider : public UPhonkAIProviderBase
{
	GENERATED_BODY()
public:
	virtual EPhonkAIProvider GetProviderKind() const override { return EPhonkAIProvider::Claude; }
public:
	virtual FString GetEndpoint(const FPhonkAIRequest& Request) const override;
	virtual void ApplyHeaders(const TSharedRef<IHttpRequest>& Req, const FString& ApiKey) const override;
	virtual FString BuildPayload(const FPhonkAIRequest& Request) const override;
	virtual bool ParseResponse(const FString& ResponseBody, FPhonkAIResponse& OutResponse) const override;
};

UCLASS() class UPhonkAIGeminiProvider : public UPhonkAIProviderBase
{
	GENERATED_BODY()
public:
	virtual EPhonkAIProvider GetProviderKind() const override { return EPhonkAIProvider::Gemini; }
public:
	virtual FString GetEndpoint(const FPhonkAIRequest& Request) const override;
	virtual void ApplyHeaders(const TSharedRef<IHttpRequest>& Req, const FString& ApiKey) const override;
	virtual FString BuildPayload(const FPhonkAIRequest& Request) const override;
	virtual bool ParseResponse(const FString& ResponseBody, FPhonkAIResponse& OutResponse) const override;
};

UCLASS() class UPhonkAILocalProvider : public UPhonkAIProviderBase
{
	GENERATED_BODY()
public:
	virtual EPhonkAIProvider GetProviderKind() const override { return EPhonkAIProvider::LocalLLM; }
	virtual bool IsReady(FString& OutReason) const override;
public:
	virtual FString GetEndpoint(const FPhonkAIRequest& Request) const override;
	virtual void ApplyHeaders(const TSharedRef<IHttpRequest>& Req, const FString& ApiKey) const override;
	virtual FString BuildPayload(const FPhonkAIRequest& Request) const override;
	virtual bool ParseResponse(const FString& ResponseBody, FPhonkAIResponse& OutResponse) const override;
};
