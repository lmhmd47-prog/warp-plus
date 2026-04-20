// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PhonkAIPresets.generated.h"

/**
 * "Phonk Presets" — one-click agentic recipes. Each preset is a well-known
 * prompt + scope that the Bridge will route through the current provider.
 */
UCLASS()
class PHONKAI_API UPhonkAIPresets : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Presets")
	static void OptimizeScene();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Presets")
	static void BlueprintDoctor();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Presets")
	static void AutoCleanContentBrowser();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Presets")
	static void GenerateProjectWiki();

	/** Generate an HLSL fragment or BP node suggestion for the selected asset / node. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Presets")
	static void MaterialOracle();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Presets")
	static void BlueprintOracle();

private:
	static void FireAsk(const FString& Prompt);
};
