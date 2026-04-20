// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "PhonkAITypes.generated.h"

UENUM(BlueprintType)
enum class EPhonkAIProvider : uint8
{
	OpenAI		UMETA(DisplayName = "OpenAI"),
	Claude		UMETA(DisplayName = "Claude"),
	Gemini		UMETA(DisplayName = "Gemini"),
	LocalLLM	UMETA(DisplayName = "Local LLM"),
};

UENUM(BlueprintType)
enum class EPhonkAIStatus : uint8
{
	Offline		UMETA(DisplayName = "Offline"),
	Online		UMETA(DisplayName = "Online"),
	Processing	UMETA(DisplayName = "Processing"),
	Error		UMETA(DisplayName = "Error"),
};

UENUM(BlueprintType)
enum class EPhonkAIRole : uint8
{
	System,
	User,
	Assistant,
	Tool,
};

USTRUCT(BlueprintType)
struct FPhonkAIMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	EPhonkAIRole Role = EPhonkAIRole::User;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	FString Content;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	FDateTime Timestamp = FDateTime::UtcNow();
};

USTRUCT(BlueprintType)
struct FPhonkAIRequest
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	EPhonkAIProvider Provider = EPhonkAIProvider::Claude;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	FString Model;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	TArray<FPhonkAIMessage> Messages;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	float Temperature = 0.4f;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	int32 MaxTokens = 4096;

	/** Extra system-level context produced by the Oracle (scene, logs, memory). */
	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	FString OracleContext;
};

USTRUCT(BlueprintType)
struct FPhonkAIResponse
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	bool bSuccess = false;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	FString Content;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	FString ErrorMessage;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	int32 TokensUsed = 0;
};

USTRUCT(BlueprintType)
struct FPhonkAssetTouch
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	FString AssetPath;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	FString AssetClass;

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI")
	FDateTime TouchedAt = FDateTime::UtcNow();
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPhonkAIOnResponse, const FPhonkAIResponse&, Response);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPhonkAIOnStatus, EPhonkAIStatus, NewStatus);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPhonkAIOnStream, const FString&, DeltaChunk);
