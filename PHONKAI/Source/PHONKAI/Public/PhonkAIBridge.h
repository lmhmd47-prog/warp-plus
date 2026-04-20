// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "UObject/ObjectPtr.h"
#include "PhonkAITypes.h"
#include "PhonkAIProvider.h"
#include "PhonkAIBridge.generated.h"

/**
 * UPhonkAIBridgeSubsystem
 *
 * Routes requests to the correct provider implementation. Keeps a broadcast
 * status pin so the UI can pulse neon green/red/amber in response to activity.
 * All HTTP + JSON work happens off the game thread; the final UObject-facing
 * callback is marshalled back via AsyncTask(ENamedThreads::GameThread).
 */
UCLASS()
class PHONKAI_API UPhonkAIBridgeSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UPROPERTY(BlueprintAssignable, Category = "PHONK AI|Bridge")
	FPhonkAIOnStatus OnStatusChanged;

	UPROPERTY(BlueprintAssignable, Category = "PHONK AI|Bridge")
	FPhonkAIOnResponse OnResponse;

	UPROPERTY(BlueprintAssignable, Category = "PHONK AI|Bridge")
	FPhonkAIOnStream OnStreamDelta;

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Bridge")
	EPhonkAIStatus GetStatus() const { return Status; }

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Bridge")
	bool IsProviderReady(EPhonkAIProvider Provider, FString& OutReason) const;

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Bridge")
	void Send(const FPhonkAIRequest& Request);

	/** Compose a request using live Oracle context and the user's prompt. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Bridge")
	void Ask(const FString& UserPrompt);

private:
	void SetStatus(EPhonkAIStatus NewStatus);
	TScriptInterface<IPhonkAIProvider> ResolveProvider(EPhonkAIProvider Kind) const;

	UPROPERTY()
	TMap<EPhonkAIProvider, TObjectPtr<UObject>> Providers;

	EPhonkAIStatus Status = EPhonkAIStatus::Offline;
};
