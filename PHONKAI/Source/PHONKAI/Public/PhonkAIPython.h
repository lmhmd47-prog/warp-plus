// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "PhonkAIPython.generated.h"

USTRUCT(BlueprintType)
struct FPhonkPythonResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Python") bool bSuccess = false;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Python") FString Error;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPhonkPythonOnComplete, const FPhonkPythonResult&, Result);

/**
 * UPhonkAIPythonSubsystem
 *
 * Extracts [PYTHON]...[/PYTHON] blocks from AI responses and executes them
 * through IPythonScriptPlugin. The execution always happens on the Game
 * Thread (Python itself is not free-threaded inside UE) — but the dispatch
 * is wrapped in FScopedTransaction so Ctrl+Z rolls back any world mutations.
 */
UCLASS()
class PHONKAI_API UPhonkAIPythonSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Python")
	static TArray<FString> ExtractPythonBlocks(const FString& AIResponse);

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Python")
	FPhonkPythonResult ExecuteScript(const FString& Script, const FString& TransactionLabel);

	UPROPERTY(BlueprintAssignable, Category = "PHONK AI|Python")
	FPhonkPythonOnComplete OnScriptComplete;
};
