// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PhonkAITypes.h"
#include "PhonkAIProvider.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UPhonkAIProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * IPhonkAIProvider — IInterface contract for an LLM backend.
 *
 * Implementations must run the request asynchronously and invoke the
 * OnResponse callback on the Game Thread.
 */
class PHONKAI_API IPhonkAIProvider
{
	GENERATED_BODY()

public:
	virtual EPhonkAIProvider GetProviderKind() const = 0;
	virtual bool IsReady(FString& OutReason) const = 0;

	/**
	 * @param Request         the prompt + oracle context + tuning knobs
	 * @param OnResponse      dispatched on the Game Thread when complete
	 * @param OnStreamDelta   optional streaming delegate (may be unbound)
	 */
	virtual void SendRequest(
		const FPhonkAIRequest& Request,
		FPhonkAIOnResponse OnResponse,
		FPhonkAIOnStream OnStreamDelta) = 0;
};
