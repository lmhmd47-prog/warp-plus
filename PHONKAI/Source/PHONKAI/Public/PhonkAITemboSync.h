// Copyright (c) PHONK AI Collective.
// Tembo MCP Deep Sync — pushes the learned "Project Memory" (evolution log +
// style bias + recent asset window) to a Tembo-hosted MCP endpoint so it
// travels across machines. The endpoint + token live in the vault / settings.
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "PhonkAITemboSync.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPhonkTemboOnSync, bool, bSuccess, const FString&, Message);

UCLASS()
class PHONKAI_API UPhonkAITemboSyncSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "PHONK AI|Tembo")
	FPhonkTemboOnSync OnPushed;

	UPROPERTY(BlueprintAssignable, Category = "PHONK AI|Tembo")
	FPhonkTemboOnSync OnPulled;

	/** Upload the current learned memory to Tembo. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Tembo")
	void Push();

	/** Download memory from Tembo and replace the local Evolution log. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Tembo")
	void Pull();

private:
	FString BuildEndpoint(const TCHAR* Verb) const;
	FString BuildProjectIdentifier() const;
};
