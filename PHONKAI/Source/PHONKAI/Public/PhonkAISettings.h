// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PhonkAITypes.h"
#include "PhonkAISettings.generated.h"

/**
 * Project-level settings exposed in Editor Preferences.
 * NOTE: API keys are NEVER persisted here — they live in the Vault
 * (EditorPerProjectIni, encrypted-at-rest) via UPhonkAIVault.
 */
UCLASS(Config = PhonkAI, DefaultConfig, meta = (DisplayName = "PHONK AI"))
class PHONKAI_API UPhonkAISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPhonkAISettings();

	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	UPROPERTY(EditAnywhere, Config, Category = "Provider")
	EPhonkAIProvider DefaultProvider = EPhonkAIProvider::Claude;

	UPROPERTY(EditAnywhere, Config, Category = "Provider")
	FString OpenAIModel = TEXT("gpt-4o");

	UPROPERTY(EditAnywhere, Config, Category = "Provider")
	FString ClaudeModel = TEXT("claude-opus-4-6");

	UPROPERTY(EditAnywhere, Config, Category = "Provider")
	FString GeminiModel = TEXT("gemini-1.5-pro");

	UPROPERTY(EditAnywhere, Config, Category = "Provider")
	FString LocalLLMEndpoint = TEXT("http://127.0.0.1:11434/v1/chat/completions");

	UPROPERTY(EditAnywhere, Config, Category = "Provider")
	FString LocalLLMModel = TEXT("llama3.1");

	UPROPERTY(EditAnywhere, Config, Category = "Oracle")
	int32 OutputLogLinesToInject = 20;

	UPROPERTY(EditAnywhere, Config, Category = "Oracle")
	int32 AssetSlidingWindowSize = 5;

	UPROPERTY(EditAnywhere, Config, Category = "Oracle", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float DefaultTemperature = 0.4f;

	UPROPERTY(EditAnywhere, Config, Category = "UI")
	bool bEnableRTL = false;

	UPROPERTY(EditAnywhere, Config, Category = "UI")
	bool bEnableFloatingHUD = true;

	UPROPERTY(EditAnywhere, Config, Category = "Agent")
	bool bEnablePythonSandbox = true;

	UPROPERTY(EditAnywhere, Config, Category = "Agent")
	bool bRequireConfirmationForWorldChanges = true;

	UPROPERTY(EditAnywhere, Config, Category = "Voice")
	bool bEnableTTS = false;

	/** Convenience accessor. */
	static const UPhonkAISettings* GetChecked();
};
